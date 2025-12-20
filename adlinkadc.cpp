#include "adlinkadc.h"
#include <QDebug>
#include <QMessageBox>
#include <QThread>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include "sotosleep.h"
#include "temperature.h"
Q_DECLARE_METATYPE(QVector<double>)

// 形态判定：梯形波分析
static ShapeType analyzeTrapezoid(const QVector<double>& y, ShapeMetrics& m,
                                  int baseWin = 16,
                                  double flatStdTol = 0.05,
                                  int minRise = 4, int maxRise = 512,
                                  int minFlat = 4, int maxFlat = 1024,
                                  int minFall = 4, int maxFall = 512)
{
    if (y.isEmpty()) return ShapeUnknown;
    const int n = y.size();
    const int baseN = std::min(baseWin, std::max(1, n/20));
    double base = 0.0;
    for (int i=0;i<baseN;i++) base += y[i];
    base /= baseN;
    m.baseline = base;

    // 峰值
    double peak = y[0]; int peakIdx = 0;
    for (int i=1;i<n;i++){ if (y[i] > peak) { peak = y[i]; peakIdx = i; } }
    m.peak = peak;
    const double amp = peak - base;
    if (amp <= 0) return ShapeUnknown;

    const double thRise = base + 0.9 * amp;
    int riseEnd = peakIdx;
    for (int i=0;i<=peakIdx;i++){ if (y[i] >= thRise){ riseEnd = i; break; } }
    m.riseLen = riseEnd;
    m.riseSlope = (y[riseEnd] - base) / std::max(1, riseEnd);
    if (m.riseLen < minRise || m.riseLen > maxRise) return ShapeUnknown;

    int flatStart = riseEnd;
    int flatEnd = peakIdx;
    m.flatLen = flatEnd - flatStart + 1;
    double sum=0, sum2=0;
    for (int i=flatStart;i<=flatEnd;i++){ sum += y[i]; sum2 += y[i]*y[i]; }
    m.flatMean = sum / std::max(1, m.flatLen);
    double var = sum2 / std::max(1, m.flatLen) - m.flatMean*m.flatMean;
    m.flatStd = var>0 ? std::sqrt(var) : 0.0;
    if (m.flatLen < minFlat || m.flatLen > maxFlat) return ShapeUnknown;
    if (m.flatStd > flatStdTol * amp) return ShapeUnknown;

    const double thFall = base + 0.1 * amp;
    int fallStart = peakIdx;
    int fallEnd = n-1;
    for (int i=peakIdx;i<n;i++){ if (y[i] <= thFall){ fallEnd = i; break; } }
    m.fallLen = fallEnd - fallStart;
    m.fallSlope = (y[fallEnd] - y[fallStart]) / std::max(1, m.fallLen);
    if (m.fallLen < minFall || m.fallLen > maxFall) return ShapeUnknown;

    m.startIdx = 0; m.endIdx = n-1;
    m.snr = amp / std::max(1e-9, m.flatStd);
    return ShapeTrapezoid;
}

AdlinkADC::AdlinkADC(QObject *parent):QObject(parent)
{   isconfigured=false;
    sampintrv=settings.value("sampintrv",3).toInt(); // Sample rate 20MBps
    qDebug()<<"sampintrv"<<sampintrv;
    cbuffsize=settings.value("BuffSize",200000).toInt();
    corr=settings.value("corr",1).toInt();
    hg=settings.value("hgain",50).toInt();
    ho=settings.value("hoffset",40).toInt();
    coincTime=settings.value("coincTime",3).toInt();
    TempAL=settings.value("TempAL",0.0145).toDouble();
    TempAR=settings.value("TempAL",0.0134).toDouble();
    TempBL=settings.value("TempAL",0.7667).toDouble();
    TempBR=settings.value("TempAL",0.7212).toDouble();
    TempCorr=settings.value("TempCorr",false).toBool();
    ADCMODE=settings.value("ADCMODE",0).toInt();
    clear_op=false;
    saveIndex=0;
    card=-1;
    buffer1=NULL;
    buffer2=NULL;
    cpimp=0;
    pimp=0;
    opimp=0;
    CurrIndx=0;
    K=settings.value("K",240).toInt(); // 200 samples for 60 Mbps = 200*16.6ns= 3.3 us
    M=settings.value("M",66).toInt(); // 60 samples for 60 Mbps = 60*16.6ns= 1 us
    K=2*(K/sampintrv); // 2x becouse of two pulses processing in one step in, and to have it same for diferent sample ratings => /sampinterval
    M=2*(M/sampintrv); // make it not dependend on sampling rate
    gainL=settings.value("GainL",0.0003).toDouble()/sampintrv;
    gainR=settings.value("GainR",0.0003).toDouble()/sampintrv;
    L=M+K;
    EM_L=(60.0*settings.value("TauL",45.0).toDouble())/sampintrv-0.5; // 2700/60 is timing constant from input HpGe pulses M=Tau/Tclk-0.5
    EM_R=(60.0*settings.value("TauR",45.0).toDouble())/sampintrv-0.5;
    lBLR=settings.value("lBLR",1.0).toDouble();
    rBLR=settings.value("rBLR",1.0).toDouble();
    agR=10.0;
    agL=10.0;
    asR=0.0;
    asL=0.0;
    PW=(L>>1)+(K>>1)+(M);
    BW=PW+M;
    hLeft = new chhist2d(BW,1000);
    hRight = new chhist2d(BW,1000);
    hLeft->setXResolution(sampintrv/60.0);
    hRight->setXResolution(sampintrv/60.0);
    hLeft->setYResolution(1e8);
    hRight->setYResolution(1e8);
    hL = new qint64[BW];
    hR = new qint64[BW];
    thL = new double[BW];
    thR = new double[BW];
    isconfigured=true;
    cnt=1;
    LLD=settings.value("LLD",1000).toInt();   
    filt=settings.value("filt",3).toInt();
    InputDisplay=settings.value("InputDisplay",1).toInt();
    setInputDisplay(InputDisplay);
    bScopeOn=true;
    stop=true;
    RcalibOK=false;
    LcalibOK=false;
    hasInputPulseData=false;  // 初始化原始脉冲数据标志
    optimizeModeEnabled=false;  // 初始化优化模式标志
    useFixedFlatWidth=settings.value("useFixedFlatWidth", true).toBool();  // 默认使用固定平顶宽度
    optimizedParamsValid=false;
    uiBackup=UiParamsBackup();
    connect(&H1L,SIGNAL(calib1(double,double)),this,SLOT(setcalib1L(double,double)));
    connect(&H1R,SIGNAL(calib1(double,double)),this,SLOT(setcalib1R(double,double)));
    connect(this,SIGNAL(resetH1LR()),&H1L,SLOT(reset()));
    connect(this,SIGNAL(resetH1LR()),&H1R,SLOT(reset()));
    connect(this,SIGNAL(resetH1LR()),&DT,SLOT(reset()));
    
    // 连接 Histogram1d 的 logMessage 信号到 AdlinkADC 的 logMessage 信号，以便查看详细日志
    connect(&H1L, SIGNAL(logMessage(QString)), this, SIGNAL(logMessage(QString)));
    connect(&H1R, SIGNAL(logMessage(QString)), this, SIGNAL(logMessage(QString)));
    connect(&B1L, SIGNAL(logMessage(QString)), this, SIGNAL(logMessage(QString)));
    connect(&B1R, SIGNAL(logMessage(QString)), this, SIGNAL(logMessage(QString)));
}

int AdlinkADC::initADC()
{
    baselineL=0;
    baselineR=0;
    qDebug()<<"gainL"<<gainL;
    qDebug()<<"gainR"<<gainR;
    
    // 计算并记录初始化参数
    double h1lMax = gainL*K*3E6;
    double h1rMax = gainR*K*3E6;
    emit logMessage(QString("[initADC] Initializing histograms with parameters:"));
    emit logMessage(QString("[initADC]   K=%1, sampintrv=%2").arg(K).arg(sampintrv));
    emit logMessage(QString("[initADC]   gainL=%1, gainR=%2").arg(gainL, 0, 'f', 8).arg(gainR, 0, 'f', 8));
    emit logMessage(QString("[initADC]   H1L: size=16384, min=0, max=%1, width=%2")
        .arg(h1lMax, 0, 'f', 2)
        .arg(h1lMax/16384, 0, 'f', 6));
    emit logMessage(QString("[initADC]   H1R: size=16384, min=0, max=%1, width=%2")
        .arg(h1rMax, 0, 'f', 2)
        .arg(h1rMax/16384, 0, 'f', 6));
    
    H1L.init(16384,0,h1lMax,1e6,0);
    H1R.init(16384,0,h1rMax,1e6,1);
    B1L.init(16384,0,h1lMax,1e6,2);
    B1R.init(16384,0,h1rMax,1e6,3);
    DT.init(128,-2*coincTime,2*coincTime,1e6,4);

    Bcounts=0;
    int err;
  // test ci karta uz nie je inicializovana, pripadne ci nebezi, ak bezi tak ju zastavi a potom nanovo zinicalizuje
    // ToDo: move ADC init from constructor to method initADC, make overloaded initADC with parameters, Mode, SR,
    //     aby bolo mozne pridat tlacitko start a stop merania, podobne ako ma auto klucik v mode zapalovanie a  start.
    // t.j. pri spusteni sa nacitaju vsetky premenne zobrazia sa v GUI ale meranie sa spusti az po kliknuti na start.
    // vykreslovanie trapezoidov je ako ked bezi motor na volnobeh, ale este nie je zaradena rychlost - posielanie E do buffra
    // pridat ledku cervena cierna ked ADC nebezi
    if (card != -1) return card;
       QMessageBox mError;
       mError.setWindowTitle("Error");
       mError.addButton(tr("Ok"),QMessageBox::ActionRole);

       if ((card=WD_Register_Card (PCI_9820, 0))<0)
         {
         qDebug()<<"Register_Card error="<<card;
         mError.setText("Register_Card"+QString::number(card)+"Error");
         mError.exec();
         return -1;
         }
      /*
       QMessageBox mbox;
       mbox.setText("QtCDB2");
       mbox.setInformativeText("Do You want autocalibrate card ?");
       mbox.setStandardButtons(QMessageBox::Ok|QMessageBox::Cancel);
       mbox.setDefaultButton(QMessageBox::Cancel);
       int ret=mbox.exec();


       if (ret==QMessageBox::Ok){
       err = WD_AD_Auto_Calibration_ALL(card);
       if (err != 0){qDebug()<<"Autocallibration Error";return err;}
       err = WD_EEPROM_CAL_Constant_Update(card,0);
       if (err != 0){qDebug()<<"EEPROM_CAL_Constant_Update Error"<<err;return err;}
       }else{
       err = WD_Load_CAL_Data(card,0);
       }
       */

       U32 ramsize;
       U32 iramsize;
       err=WD_AI_InitialMemoryAllocated(card,&iramsize);
       qDebug()<<"Initial Memory allocated size"<<iramsize;
       err=WD_Get_SDRAMSize(card,&ramsize);
       if(err!=0){qDebug()<<"WD_Get_SDRAMSize error "<<err;return err;}
       qDebug()<<"SDRAM size"<<ramsize;



       readcount=256*iramsize;

       qDebug()<<"readcount"<<readcount;
       maxPulsesInBuffer=readcount/PW;
       qDebug()<<"maxPulsesInBuffer"<<maxPulsesInBuffer;
       buffertime=(readcount*sampintrv)/120000000.0;// /2 (14bit=2bytes)
       emit sendBufferTime(buffertime);
       qDebug()<<"Buffer Time"<<buffertime<<"s";
       WD_AI_ContBufferReset(card);
       if(buffer1!=NULL)delete buffer1;
       buffer1=new U16[readcount];
       if(buffer1==NULL)qDebug()<<"not enought memmory for buffer 1";
       if(buffer2!=NULL)delete buffer2;
       buffer2=new U16[readcount];
       if(buffer2==NULL)qDebug()<<"not enought memmory for buffer 2";

       if(settings.value("InputRange",0).toInt()==0) err=WD_AI_CH_Config (card, -1, AD_B_5_V);
       else err=WD_AI_CH_Config (card, -1, AD_B_1_V);
       if(err!=0){qDebug()<<"WD_AI_CH_Config"<<err;return err;}
       err = WD_AI_Trig_Config (card,WD_AI_TRGMOD_POST, WD_AI_TRGSRC_SOFT, WD_AI_TrgNegative, 0, 0.0, 0, 0, 0, 1);
       if(err!=0){qDebug()<<"WD_AI_Trig_Config"<<err;return err;}

       if(ADCMODE==0) // DAQSTEPPED mode - high sampling rate, low countrate
       {
        err = WD_AI_AsyncDblBufferMode (card, 0);
        if(err!=0){qDebug()<<"WD_AI_AsyncDblBufferMode"<<err;return err;}
        err = WD_AI_Set_Mode(card, DAQSTEPPED, 1);
        if(err!=0){qDebug()<<"WD_AI_Set_Mode"<<err;return err;}
        err = WD_AI_ContBufferSetup (card, buffer1, readcount, &Id);
        if(err!=0){qDebug()<<"WD_AI_ContBufferSetup"<<err;return err;}
       }
       else  // double buffer mode SR=<20MBps, high countrate
       {
        err = WD_AI_AsyncDblBufferMode (card, 1);
        if(err!=0){qDebug()<<"WD_AI_AsyncDblBufferMode"<<err;return err;}
        err = WD_AI_ContBufferSetup (card, buffer1, readcount, &Id);
        if(err!=0){qDebug()<<"WD_AI_ContBufferSetup 1"<<err;return err;}
        err = WD_AI_ContBufferSetup (card, buffer2, readcount, &Id);
        if(err!=0){qDebug()<<"WD_AI_ContBufferSetup 2"<<err;return err;}
       }
       return card;
}

void AdlinkADC::setcalib1L(double k, double q)
{
    L_v_k=k;
    L_v_q=q;
    LcalibOK=true;
    emit logMessage(QString("[AdlinkADC] setcalib1L called: L_k=%1, L_q=%2, LcalibOK=true, RcalibOK=%3")
        .arg(k, 0, 'f', 6)
        .arg(q, 0, 'f', 2)
        .arg(RcalibOK ? "true" : "false"));
    if(RcalibOK) {
        emit logMessage(QString("[AdlinkADC] Both calibrations OK, emitting sendCalib1: L_k=%1, L_q=%2, R_k=%3, R_q=%4")
            .arg(L_v_k, 0, 'f', 6)
            .arg(L_v_q, 0, 'f', 2)
            .arg(R_v_k, 0, 'f', 6)
            .arg(R_v_q, 0, 'f', 2));
        emit sendCalib1(L_v_k,L_v_q,R_v_k,R_v_q);
    } else {
        emit logMessage(QString("[AdlinkADC] sendCalib1 NOT emitted: waiting for R calibration (RcalibOK=false)"));
    }

}

void AdlinkADC::setcalib1R(double k, double q)
{
    R_v_k=k;
    R_v_q=q;
    RcalibOK=true;
    emit logMessage(QString("[AdlinkADC] setcalib1R called: R_k=%1, R_q=%2, RcalibOK=true, LcalibOK=%3")
        .arg(k, 0, 'f', 6)
        .arg(q, 0, 'f', 2)
        .arg(LcalibOK ? "true" : "false"));
    if(LcalibOK) {
        emit logMessage(QString("[AdlinkADC] Both calibrations OK, emitting sendCalib1: L_k=%1, L_q=%2, R_k=%3, R_q=%4")
            .arg(L_v_k, 0, 'f', 6)
            .arg(L_v_q, 0, 'f', 2)
            .arg(R_v_k, 0, 'f', 6)
            .arg(R_v_q, 0, 'f', 2));
        emit sendCalib1(L_v_k,L_v_q,R_v_k,R_v_q);
    } else {
        emit logMessage(QString("[AdlinkADC] sendCalib1 NOT emitted: waiting for L calibration (LcalibOK=false)"));
    }

}

void AdlinkADC::switchbuffers()
{
    if(LcalibOK&&RcalibOK){emit resetH1LR();LcalibOK=false;RcalibOK=false;}
}

void AdlinkADC::myReset(int id)
{
    switch(id){
     case 0:H1L.reset();break;
     case 1:H1R.reset();break;
     case 2:B1L.reset();break;
     case 3:B1R.reset();break;
     case 4:DT.reset();break;
    }
}

AdlinkADC::~AdlinkADC()
{
    settings.setValue("coincTime",coincTime);
    clear_op=true;
    WD_Release_Card(card);
    delete buffer1;
    delete buffer2;
    delete hLeft;
    delete hRight;
    delete hL;
    delete hR;
    delete thL;
    delete thR;
}
/*
  *****************  ADC thread 2 modes ***********
 /* DAQStepped - higher sampling rates, but higher dead time
  * DOUBLE buffer max 20MSps for higher sampling rates some errrors are in signal
 */

void AdlinkADC::doFilter()
{
    emit logMessage("start doFilter ....");

    if(card!=-1)
    {
    qDebug()<<"Starting doFilter";
    int err;
    CurrIndx=0;
    err = WD_AI_ContScanChannels (card, 1, Id, readcount / 2, sampintrv, sampintrv, ASYNCH_OP);
    if(err!=0){qDebug()<<"WD_AI_ContScanChannels"<<err;return;}
    while(isconfigured!=true);
    BOOLEAN fstop;


    if(ADCMODE==0) //DAQSTEPPED DMA transfer based
    {
    do{
    if(!stop){
    ActBuffer= (CurrIndx%2)? buffer1:buffer2;
    U16* ActBuffer2= (CurrIndx%2)? buffer2:buffer1;
    do {
        WD_AI_ConvertCheck(card, &fstop);
       } while (!fstop && !clear_op);
      WD_AI_DMA_Transfer (card, Id);

      U32 cn;

      do
       {
         // QThread::currentThread()->m
          sotoSleep::usleep(1);
          WD_AI_AsyncCheck(card, &fstop, &cn);
        //
       }while (!fstop);

      WD_AI_ContBufferSetup (card, ActBuffer, readcount, &Id);// dont know why is this needed again ?
      WD_AI_ContScanChannels (card, 1, Id, readcount/2, sampintrv, sampintrv, ASYNCH_OP);


       trapfilter(ActBuffer2);
       if(bScopeOn)
       {
       emit sendHistL(hLeft);
       emit sendHistR(hRight);
       }
       cnt++;
       CurrIndx=(CurrIndx+1)%2;
     }else sotoSleep::usleep(100);
    }while(!clear_op);
    }else{
  //************* DoubleBuffer mode
    BOOLEAN HalfReady;
    do{      
      if(!stop){
      do {
        WD_AI_AsyncDblBufferHalfReady(card, &HalfReady, &fstop);
       // sotoSleep::usleep(1);
        }while (!HalfReady &&!fstop&&!clear_op);
        ActBuffer= (CurrIndx%2)? buffer2:buffer1;
        trapfilter(ActBuffer);
        WD_AI_AsyncDblBufferHandled(card);
        if(bScopeOn)
        {
          emit sendHistL(hLeft);
          emit sendHistR(hRight);
        }
        cnt++;
        CurrIndx=(CurrIndx+1)%2;
        }else sotoSleep::usleep(100); // do nothing when measurement is paused
       }while(!clear_op);
      };
    WD_AI_AsyncClear(card, &startPos, &count);
    emit workFinished();
    }
}

void AdlinkADC::setK(U16 nK)
{
    K=2*nK;
    PW=(L>>1)+(K>>1)+(M>>1);
}

void AdlinkADC::setL(U16 nL)
{
    L=2*nL;
    PW=(L>>1)+(K>>1)+(M>>1);
}

void AdlinkADC::setM(U16 nM)
{
    M=2*nM;
    PW=(L>>1)+(K>>1)+(M>>1);
}

// Trapesoidal filter on sampled data, return number of coincided 511keV pulses in buffer

void AdlinkADC::baseline(U16 *adcdata)
{
    I32 DL,DR;
    baselineR=10000;
    baselineL=10000;
    for (unsigned int i=0;i<readcount;i++)
    {
        DL=(adcdata[i]&0x3fff)-0x1fff;
        if(DL<baselineL)baselineL=DL;
        i++;
        DR=(adcdata[i]&0x3fff)-0x1fff;
        if(DR<baselineR)baselineR=DR;
    }
}

inline I16 AdlinkADC::iV(U16 *data, int index)
{
    if((index<0)||(index>(int)readcount))return 0;
    else return ((U16(data[index]&0x3fff)-0x1FFF));
}

inline I16 AdlinkADC::V(U16 *data, int index) //inverted V
{
    if((index<0)||(index>(int)readcount))return 0;
    else return (0x1FFF-(U16(data[index]&0x3fff)));
}


#define BLR 1
#define BR 1
#define CUSP 0

void AdlinkADC::trapfilter(U16 *adcdata)
{
  //emit logMessage("start trapfilter ....");
  qint64 ACC1L=0;
  qint64 ACC2L=0;

  qint64 ACC3L=0;
  qint64 ACC3R=0;

#if CUSP
   register qint64 pnL=0;
   register qint64 pnR=0;
#endif
  qint64 ACC1R=0;
  qint64 ACC2R=0;

  I32 D_L, D_R;
  I32 D_Lb,D_Rb;
  I32 D_Le,D_Re;
  I32 D_Ln,D_Rn;
  F64 M2_L=EM_L;
  F64 M2_R=EM_R;
  F64 maxR=0;
  F64 maxL=0;
  int pulse=0;
  int pulseL=0;
  int pulseR=0;
  int bcnt=0;
  int LC=0;
  int RC=0;
  int CC=0;
  bool pLon=false;
  bool pRon=false;
  qint64 D_Lc=0;
  qint64 D_Rc=0;
  D_L=D_R=D_Lb=D_Rb=D_Le=D_Re=0;
  Bmin0=settings.value("Bmin0").toDouble();
  Bmin1=settings.value("Bmin1").toDouble();
  Bmax0=settings.value("Bmax0").toDouble();
  Bmax1=settings.value("Bmax1").toDouble();
 /*
  double Lvmin=(settings.value("Peak1LLD0",0).toInt()-H1L.getB_q())/H1L.getB_k();
  double Lvmax=(settings.value("Peak1ULD0",100).toInt()-H1L.getB_q())/H1L.getB_k();
  double Rvmin=(settings.value("Peak1LLD1",0).toInt()-H1R.getB_q())/H1R.getB_k();
  double Rvmax=(settings.value("Peak1ULD1",100).toInt()-H1R.getB_q())/H1R.getB_k();
 */
 double Rv=0;//hR[(bcnt+(BW>>1)+shR)%BW]-br;
  double Lv=0;//hL[(bcnt+(BW>>1)+shL)%BW]-bl;

 // qDebug()<<"Bmin0"<<Bmin0<<"Bmax0"<<Bmax0<<"Bmin1"<<Bmin1<<"Bmax1"<<Bmax1;
 // qDebug()<<"K"<<K<<"L"<<L<<"M"<<M<<"M2L"<<EM_L;

K2=2*settings.value("K2",32).toInt(); // for PileUp rejector and LLD, fast pulse part
const unsigned int K3=40000; //baseline restorer filter - triangular //should be cca 160us

int shPL=0;
int shPR=0;
int ppL=0;
int ppR=0;

int K2pol=K2;
#if CUSP
int Kpol=K>>1;
int K3pol=K3>>1;
int Mpol=M>>1;
#endif
double bl=0;
double br=0;
//qDebug()<<"K"<<K;
for(unsigned int i=0;i<readcount;i++)
{
 // three trapesoids neg pos neg
 /*
    D_Lb=V(adcdata,i)-V(adcdata,i-K2)-V(adcdata,i-L2)+V(adcdata,i-K2-L2);
    shift=K2+L2+2;
    D_L=V(adcdata,i)-V(adcdata,i-K)-V(adcdata,i-L)+V(adcdata,i-K-L);
    shift+=(2+K+L);
    D_Le=V(adcdata,i)-V(adcdata,i-K2)-V(adcdata,i-L2)+V(adcdata,i-K2-L2);

    i++;

    D_Rb=V(adcdata,i)-V(adcdata,i-K2)-V(adcdata,i-L2)+V(adcdata,i-K2-L2);
    shift=K2+L2+2;
    D_R=V(adcdata,i)-V(adcdata,i-K)-V(adcdata,i-L)+V(adcdata,i-K-L);
    shift+=(2+K+L);
    D_Re=V(adcdata,i)-V(adcdata,i-K2)-V(adcdata,i-L2)+V(adcdata,i-K2-L2);
*/
// cusp
// iV is inverted V for negative pulses


    D_Ln=V(adcdata,i)-(V(adcdata,i-K2)<<1)+V(adcdata,i-(K2<<1)); //M2=0 => K2=L2
#if BLR
    D_Lb=V(adcdata,i)-(V(adcdata,i-K3)<<1)+V(adcdata,i-(K3<<1));
#endif

#if CUSP
    D_L=V(adcdata,i)-V(adcdata,i-K)+V(adcdata,i-L)-V(adcdata,i-L-K); //cusp

    pnL+=D_L;

    D_Lc=pnL-(V(adcdata,i-K)+V(adcdata,i-L))*(Kpol)-V(adcdata,i-L)+V(adcdata,i-L-K);// ?????
#else
 //trapesoid
    D_Lc=V(adcdata,i)-V(adcdata,i-K)-V(adcdata,i-L)+V(adcdata,i-K-L);
#endif

    i++;
    D_Rn=V(adcdata,i)-(V(adcdata,i-K2)<<1)+V(adcdata,i-(K2<<1));
#if BLR
    D_Rb=V(adcdata,i)-(V(adcdata,i-K3)<<1)+V(adcdata,i-(K3<<1));
#endif
#if CUSP
    D_R=V(adcdata,i)-V(adcdata,i-K)+V(adcdata,i-L)-V(adcdata,i-L-K);
    pnR+=D_R;
    D_Rc=pnR-(V(adcdata,i-K)+V(adcdata,i-L))*(Kpol)-V(adcdata,i-L)+V(adcdata,i-L-K);
#else
 //trapesoid
    D_Rc=V(adcdata,i)-V(adcdata,i-K)-V(adcdata,i-L)+V(adcdata,i-K-L);
#endif



    ACC1L+=D_Lc;
    ACC2L+=(ACC1L+M2_L*D_Lc);
#if BLR
    ACC3L+=D_Lb;
#endif
    ACC1R+=D_Rc;
    ACC2R+=(ACC1R+M2_R*D_Rc);
#if BLR
    ACC3R+=D_Rb;
#endif
    // hL circullar buffer to store trapesoid (PW) and neighbourhood with lenght BW


#if BLR
   hL[bcnt]=ACC2L-ACC3L;
   hR[bcnt]=ACC2R-ACC3R;
#else
    hL[bcnt]=ACC2L;
    hR[bcnt]=ACC2R;
#endif
#if CUSP
   hL[bcnt]=ACC2L*0.023;
   hR[bcnt]=ACC2R*0.023;
#endif



   if((bScopeOn)&&((InputDisplay==5)||(InputDisplay==1)||(InputDisplay==2)||(InputDisplay==6)))
   {
    thL[bcnt]=D_Ln;//(ACC1L+M2_L*D_Lc);  // storing data into circular buffer, trap and time
    thR[bcnt]=D_Rn;//(ACC1R+M2_R*D_Rc);
   }

 /*
  * pulseL,R or shPL,R is 0 when there is no pulse processing
 */
   if((pulseL==0)&&(D_Ln>LLD)){pulseL=PW;maxL=0;ppL=0;} //
   if((pulseR==0)&&(D_Rn>LLD)){pulseR=PW;maxR=0;ppR=0;} // PW trapesoid pulse width in samples,
   if((shPL==0)&&(D_Ln>LLD)){shPL=(K2pol);ppL++;}// short trapesoid for pulse counting - pile up rejector
/* ToDo LLD2 for pile up rejector */
   if((shPR==0)&&(D_Rn>LLD)){shPR=(K2pol);ppR++;}

   if(pulseL>0)pulseL--; // two counters for both pulses long version
   if(pulseR>0)pulseR--;

   if(shPL>0)shPL--; // short pulse counter
   if(shPR>0)shPR--;

/*
   if((ACC2L)>maxL){maxL=ACC2L;}
   if((ACC2R)>maxR){maxR=ACC2R;}
*/
/*
   if(pulseR==1){RC++;pRon=true;H1R.addValue(hR[(bcnt+(BW>>1)+5)%BW]-hR[(bcnt+(BW>>1)-5)%BW]);}//emit energyRight(maxR);}
   if(pulseL==1){LC++;pLon=true;H1L.addValue(hL[(bcnt+(BW>>1)+5)%BW]-hL[(bcnt+(BW>>1)-5)%BW]);}//emit energyLeft(maxL);}
*/

  // if(pulseL==1){LC+=ppL;if((ppL==1)&&(hL[(bcnt+BW-(M))%BW]<Bmax0)&&(hL[(bcnt+(M))%BW]<Bmax0)){H1L.addValue(hL[(bcnt+(BW>>1)+1)%BW]-hL[(bcnt+L-K)%BW]);fLok=true;pLon=true;}else fLok=false;}//emit energyLeft(maxL);}
  // if(pulseR==1){RC+=ppR;if((ppR==1)&&(hR[(bcnt+BW-(M))%BW]<Bmax1)&&(hR[(bcnt+(M))%BW]<Bmax1)){H1R.addValue(hR[(bcnt+(BW>>1)+1)%BW]-hR[(bcnt+L-K)%BW]);fRok=true;pRon=true;}else fRok=false;}//emit energyRight(maxR);}
  // if(pulseL==1){LC+=ppL;if((ppL==1)&&(hL[(bcnt+BW-(M))%BW]<Bmax0)&&(hL[(bcnt+(M))%BW]<Bmax0)&&(i>K3)){H1L.addValue(hL[(bcnt+(BW>>1)+1)%BW]-ACC3L);fLok=true;pLon=true;}else fLok=false;}//emit energyLeft(maxL);}
  // if(pulseR==1){RC+=ppR;if((ppR==1)&&(hR[(bcnt+BW-(M))%BW]<Bmax1)&&(hR[(bcnt+(M))%BW]<Bmax1)&&(i>K3)){H1R.addValue(hR[(bcnt+(BW>>1)+1)%BW]-ACC3R);fRok=true;pRon=true;}else fRok=false;}//emit energyRight(maxR);}
   const int pre=M-8;
    if(pulseL==1){LC+=ppL;
        //qDebug()<<"Bmin0"<<Bmin0;
        fLok=true;
        if((ppL==1)&&(i>K3))  // pileUP rejector
         {
            bl=0;
#if BR

            for(int m=0;m<24;m++)
            {
                bl+=(hL[(bcnt+m+1)%BW]);
                bl+=(hL[(bcnt-m)%BW]);
            }
            bl/=48.0;
#endif
        }else fLok=false;

        if (fLok &&
            ((hL[(bcnt + pre) % BW] - bl) > Bmin0) &&
            ((hL[(bcnt + pre) % BW] - bl) < Bmax0) &&
            ((hL[(bcnt + BW - pre) % BW] - bl) > Bmin0) &&
            ((hL[(bcnt + BW - pre) % BW] - bl) < Bmax0))
        {
            // Calculate index for Lv
            int bwHalf = BW >> 1;  // Equivalent to BW/2
            int index = (bcnt + bwHalf + 1) % BW;

            // Calculate Lv value
            Lv = hL[index] - bl;
            int ret = H1L.addValue(Lv);
            
            // 记录返回值不是1的情况（值超出范围或未初始化）
            static int h1lRet0Count = 0, h1lRet1Count = 0;
            if (ret == 0) {
                h1lRet0Count++;
                if (h1lRet0Count % 100 == 0) {
                    double h1lMax = gainL*K*3E6;
                    emit logMessage(QString("[H1L] WARNING: addValue returned 0 (out of range): Lv=%1, max=%2, ratio=%3, count=%4")
                        .arg(Lv, 0, 'f', 2)
                        .arg(h1lMax, 0, 'f', 2)
                        .arg(Lv/h1lMax, 0, 'f', 4)
                        .arg(h1lRet0Count));
                }
            } else if (ret == 1) {
                h1lRet1Count++;
            }
            
            static int h1lCallCount = 0;
            static bool firstCall = true;
            if (++h1lCallCount % 1000 == 0 || firstCall) {
                firstCall = false;
                double h1lMax = gainL*K*3E6;
                emit logMessage(QString("[H1L] addValue: hL[%1]=%2, bl=%3, Lv=%4, ret=%5, N=%6/%7, ret0Count=%8, ret1Count=%9")
                .arg(index)
                    .arg(hL[index], 0, 'f', 2)
                    .arg(bl, 0, 'f', 2)
                    .arg(Lv, 0, 'f', 2)
                    .arg(ret)
                    .arg(H1L.getN(), 0, 'f', 0)
                    .arg(1000000, 0, 'f', 0)
                    .arg(h1lRet0Count)
                    .arg(h1lRet1Count));
                emit logMessage(QString("[H1L] Range check: Lv=%1, max=%2, ratio=%3")
                    .arg(Lv, 0, 'f', 2)
                    .arg(h1lMax, 0, 'f', 2)
                    .arg(Lv/h1lMax, 0, 'f', 4));
            }

            pLon = true;
        }
        else
        {
            fLok = false;
        } //emit energyLeft(maxL);
    }
    fRok=true;
    if(pulseR==1){RC+=ppR;
        if((ppR==1)&&(i>K3)){
            br=0;
 #if BR

             for(int m=0;m<24;m++)
             {
                 br+=(hR[(bcnt+m+1)%BW]);
                 br+=(hR[(bcnt-m)%BW]);
             }
             br/=48.0;
 #endif
        }else fRok=false;
       if(fRok&&((hR[(pre+bcnt)%BW]-br)>Bmin1)&&((hR[(bcnt+pre)%BW]-br)<Bmax1)&&((hR[(bcnt+BW-pre)%BW]-br)>Bmin1)&&((hR[(bcnt+BW-pre)%BW]-br)<Bmax1)
                ){


          // emit logMessage("H1R.addValue ....");
            //H1R.addValue(hR[(bcnt+(BW>>1)+1)%BW]-ho*ACC3R);
            int rIndex = (bcnt+(BW>>1)+1)%BW;
            Rv=hR[rIndex]-br;
            //Rv=hR[(bcnt+(BW>>1)+(M>>1))%BW]-br;
            int retR = H1R.addValue(Rv);//-hR[(bcnt+1)%BW]
            
            // 记录返回值不是1的情况（值超出范围或未初始化）
            static int h1rRet0Count = 0, h1rRet1Count = 0;
            if (retR == 0) {
                h1rRet0Count++;
                if (h1rRet0Count % 100 == 0) {
                    double h1rMax = gainR*K*3E6;
                    emit logMessage(QString("[H1R] WARNING: addValue returned 0 (out of range): Rv=%1, max=%2, ratio=%3, count=%4")
                        .arg(Rv, 0, 'f', 2)
                        .arg(h1rMax, 0, 'f', 2)
                        .arg(Rv/h1rMax, 0, 'f', 4)
                        .arg(h1rRet0Count));
                }
            } else if (retR == 1) {
                h1rRet1Count++;
            }

            static int h1rCallCount = 0;
            static bool firstCallR = true;
            if (++h1rCallCount % 1000 == 0 || firstCallR) {
                firstCallR = false;
                double h1rMax = gainR*K*3E6;
                emit logMessage(QString("[H1R] addValue: hR[%1]=%2, br=%3, Rv=%4, ret=%5, N=%6/%7, ret0Count=%8, ret1Count=%9")
                    .arg(rIndex)
                    .arg(hR[rIndex], 0, 'f', 2)
                    .arg(br, 0, 'f', 2)
                    .arg(Rv, 0, 'f', 2)
                    .arg(retR)
                    .arg(H1R.getN(), 0, 'f', 0)
                    .arg(1000000, 0, 'f', 0)
                    .arg(h1rRet0Count)
                    .arg(h1rRet1Count));
                emit logMessage(QString("[H1R] Range check: Rv=%1, max=%2, ratio=%3")
                    .arg(Rv, 0, 'f', 2)
                    .arg(h1rMax, 0, 'f', 2)
                    .arg(Rv/h1rMax, 0, 'f', 4));
            }
            
            pRon=true;}
        else fRok=false;}//emit energyRight(maxR);}

#if 1

          if(bScopeOn)
          {
           i--;

           switch(InputDisplay){
           // Trapesoid
           case 0:
                 if((pLon&&fLok)){
                  QVector<double> waveL;
                  waveL.reserve(BW);
                  
                  // 根据优化模式标志决定使用哪种逻辑
                  if(optimizeModeEnabled) {
                      if(hasInputPulseData && !lastInputPulseL.isEmpty()) {
                          // 优化模式：使用原始脉冲数据自动估算参数，并应用于实时滤波
                          static int optimizeRealtimeCountL = 0;
                          static EstimatedParams lastAppliedParamsL;
                          static bool paramsAppliedL = false;
                          
                          // 1. 估算参数
                          EstimatedParams paramsL = estimateTrapezoidParams(lastInputPulseL, 0);
                          
                          // 2. 检查参数是否变化，如果变化则应用新参数
                          bool paramsChanged = !paramsAppliedL || 
                              (paramsL.K != lastAppliedParamsL.K) || 
                              (paramsL.M != lastAppliedParamsL.M) ||
                              (qAbs(paramsL.TauL - lastAppliedParamsL.TauL) > 0.1) ||
                              (qAbs(paramsL.GainL - lastAppliedParamsL.GainL) > 1e-6);
                          
                          if(paramsChanged) {
                              // 应用估算参数到实时滤波器（左通道）
                              // 注意：K 和 M 是共享的，使用左通道的值；TauL 和 GainL 是左通道专用的
                              applyOptimizedParams(paramsL, 0);  // 0 表示左通道
                              lastAppliedParamsL = paramsL;
                              paramsAppliedL = true;
                              
                              emit logMessage(QString("[Trapezoid-L] Optimize mode: Applied estimated parameters to realtime filter (K=%1, M=%2, TauL=%3, GainL=%4)")
                                  .arg(paramsL.K).arg(paramsL.M)
                                  .arg(paramsL.TauL, 0, 'f', 3)
                                  .arg(paramsL.GainL, 0, 'f', 7));
                          }
                          
                          // 3. 使用当前（已更新的）参数进行实时滤波和叠加显示
                          if(++optimizeRealtimeCountL % 1000 == 0) {
                              emit logMessage(QString("[Trapezoid-L] Optimize mode: Using applied estimated parameters for realtime filtering (K=%1, M=%2, TauL=%3, GainL=%4)")
                                  .arg(K/2).arg(M/2)
                                  .arg(EM_L, 0, 'f', 3) // EM_L 已经包含了 TauL
                                  .arg(gainL*sampintrv, 0, 'f', 7));
                          }
                          
                          // 使用实时滤波逻辑（类似正常模式，但使用优化后的参数）
                          for(int j=0;j<BW;j++){
                              double val = (hL[(j+bcnt)%BW]-bl);
                              waveL.append(val);
                              hLeft->add(j,val*1.0*hg);
                          }
                          
                          // 4. 对实际滤波后的波形进行形状判定
                          ShapeMetrics sm;
                          ShapeType st = analyzeTrapezoid(waveL, sm);
                          static int logCounterL = 0;
                          if (st == ShapeTrapezoid || (++logCounterL % 200 == 0)) {
                              emit logMessage(QString("[ShapeDetect-L] type=%1 riseLen=%2 flatLen=%3 fallLen=%4 "
                                                   "riseSlope=%5 fallSlope=%6 flatStd=%7 peak=%8 base=%9 snr=%10")
                                  .arg(st)
                                  .arg(sm.riseLen).arg(sm.flatLen).arg(sm.fallLen)
                                  .arg(sm.riseSlope,0,'f',3).arg(sm.fallSlope,0,'f',3)
                                  .arg(sm.flatStd,0,'f',3).arg(sm.peak,0,'f',1).arg(sm.baseline,0,'f',1)
                                  .arg(sm.snr,0,'f',2));
                              emit shapeDetected(0, st, sm);
                          }
                      } else {
                          // 优化模式已启用，但没有原始脉冲数据
                          static int noDataCountL = 0;
                          if(++noDataCountL % 100 == 0) {
                              emit logMessage(QString("[Trapezoid-L] Optimize mode enabled but no input pulse data available. Please switch to 'Input pulse' mode first to capture data."));
                          }
                          // 回退到原逻辑（使用UI参数进行实时滤波）
                          for(int j=0;j<BW;j++){
                              double val = (hL[(j+bcnt)%BW]-bl);
                              waveL.append(val);
                              hLeft->add(j,val*1.0*hg);
                          }
                      }
                  } else {
                      static int normalModeCountL = 0;
                      if(++normalModeCountL % 1000 == 0) {
                          emit logMessage(QString("[Trapezoid-L] Normal mode: Using UI parameters (K=%1, M=%2, TauL=%3, GainL=%4)")
                              .arg(K/2).arg(M/2)
                              .arg(settings.value("TauL", 45.0).toDouble(), 0, 'f', 3)
                              .arg(gainL*sampintrv, 0, 'f', 7));
                      }
                      
                      for(int j=0;j<BW;j++){
                          double val = (hL[(j+bcnt)%BW]-bl);
                          waveL.append(val);
                          hLeft->add(j,val*1.0*hg);
                      }
                      ShapeMetrics sm;
                      ShapeType st = analyzeTrapezoid(waveL, sm);
                      static int logCounterL = 0;
                      if (st == ShapeTrapezoid || (++logCounterL % 200 == 0)) {
                          emit logMessage(QString("[ShapeDetect-L] type=%1 riseLen=%2 flatLen=%3 fallLen=%4 "
                                                   "riseSlope=%5 fallSlope=%6 flatStd=%7 peak=%8 base=%9 snr=%10")
                              .arg(st)
                              .arg(sm.riseLen).arg(sm.flatLen).arg(sm.fallLen)
                              .arg(sm.riseSlope,0,'f',3).arg(sm.fallSlope,0,'f',3)
                              .arg(sm.flatStd,0,'f',3).arg(sm.peak,0,'f',1).arg(sm.baseline,0,'f',1)
                              .arg(sm.snr,0,'f',2));
                          emit shapeDetected(0, st, sm);
                      }
                  }
                 pLon=false;
                 }
                 if((pRon&&fRok)){
                  QVector<double> waveR;
                  waveR.reserve(BW);
                  
                  if(optimizeModeEnabled) {
                      if(hasInputPulseData && !lastInputPulseR.isEmpty()) {
                          // 优化模式：使用原始脉冲数据自动估算参数，并应用于实时滤波
                          static int optimizeRealtimeCountR = 0;
                          static EstimatedParams lastAppliedParamsR;
                          static bool paramsAppliedR = false;
                          
                          // 1. 估算参数
                          EstimatedParams paramsR = estimateTrapezoidParams(lastInputPulseR, 1);
                          
                          // 2. 检查参数是否变化，如果变化则应用新参数
                          bool paramsChanged = !paramsAppliedR || 
                              (paramsR.K != lastAppliedParamsR.K) || 
                              (paramsR.M != lastAppliedParamsR.M) ||
                              (qAbs(paramsR.TauR - lastAppliedParamsR.TauR) > 0.1) ||
                              (qAbs(paramsR.GainR - lastAppliedParamsR.GainR) > 1e-6);
                          
                          if(paramsChanged) {
                              // 应用估算参数到实时滤波器（右通道）
                              applyOptimizedParams(paramsR, 1);  // 1 表示右通道
                              lastAppliedParamsR = paramsR;
                              paramsAppliedR = true;
                              
                              emit logMessage(QString("[Trapezoid-R] Optimize mode: Applied estimated parameters to realtime filter (K=%1, M=%2, TauR=%3, GainR=%4)")
                                  .arg(paramsR.K).arg(paramsR.M)
                                  .arg(paramsR.TauR, 0, 'f', 3)
                                  .arg(paramsR.GainR, 0, 'f', 7));
                          }
                          
                          // 3. 使用当前（已更新的）参数进行实时滤波和叠加显示
                          if(++optimizeRealtimeCountR % 1000 == 0) {
                              emit logMessage(QString("[Trapezoid-R] Optimize mode: Using applied estimated parameters for realtime filtering (K=%1, M=%2, TauR=%3, GainR=%4)")
                                  .arg(K/2).arg(M/2)
                                  .arg(EM_R, 0, 'f', 3) // EM_R 已经包含了 TauR
                                  .arg(gainR*sampintrv, 0, 'f', 7));
                          }
                          
                          // 使用实时滤波逻辑（类似正常模式，但使用优化后的参数）
                          for(int j=0;j<BW;j++){
                              double val = (hR[(j+bcnt)%BW]-br);
                              waveR.append(val);
                              hRight->add(j,val*1.0*hg);
                          }
                          
                          // 4. 对实际滤波后的波形进行形状判定
                          ShapeMetrics sm;
                          ShapeType st = analyzeTrapezoid(waveR, sm);
                          static int logCounterR = 0;
                          if (st == ShapeTrapezoid || (++logCounterR % 200 == 0)) {
                              emit logMessage(QString("[ShapeDetect-R] type=%1 riseLen=%2 flatLen=%3 fallLen=%4 "
                                                   "riseSlope=%5 fallSlope=%6 flatStd=%7 peak=%8 base=%9 snr=%10")
                                  .arg(st)
                                  .arg(sm.riseLen).arg(sm.flatLen).arg(sm.fallLen)
                                  .arg(sm.riseSlope,0,'f',3).arg(sm.fallSlope,0,'f',3)
                                  .arg(sm.flatStd,0,'f',3).arg(sm.peak,0,'f',1).arg(sm.baseline,0,'f',1)
                                  .arg(sm.snr,0,'f',2));
                              emit shapeDetected(1, st, sm);
                          }
                      } else {
                          // 优化模式已启用，但没有原始脉冲数据
                          static int noDataCountR = 0;
                          if(++noDataCountR % 100 == 0) {
                              emit logMessage(QString("[Trapezoid-R] Optimize mode enabled but no input pulse data available. Please switch to 'Input pulse' mode first to capture data."));
                          }
                          // 回退到原逻辑（使用UI参数进行实时滤波）
                          for(int j=0;j<BW;j++){
                              double val = (hR[(j+bcnt)%BW]-br);
                              waveR.append(val);
                              hRight->add(j,val*1.0*hg);
                          }
                      }
                  } else {
                      static int normalModeCountR = 0;
                      if(++normalModeCountR % 1000 == 0) {
                          emit logMessage(QString("[Trapezoid-R] Normal mode: Using UI parameters (K=%1, M=%2, TauR=%3, GainR=%4)")
                              .arg(K/2).arg(M/2)
                              .arg(settings.value("TauR", 45.0).toDouble(), 0, 'f', 3)
                              .arg(gainR*sampintrv, 0, 'f', 7));
                      }
                      
                      for(int j=0;j<BW;j++){
                          double val = (hR[(j+bcnt)%BW]-br);
                          waveR.append(val);
                          hRight->add(j,val*1.0*hg);
                      }
                      
                      ShapeMetrics sm;
                      ShapeType st = analyzeTrapezoid(waveR, sm);
                      static int logCounterR = 0;
                      if (st == ShapeTrapezoid || (++logCounterR % 200 == 0)) {
                          emit logMessage(QString("[ShapeDetect-R] type=%1 riseLen=%2 flatLen=%3 fallLen=%4 "
                                                   "riseSlope=%5 fallSlope=%6 flatStd=%7 peak=%8 base=%9 snr=%10")
                              .arg(st)
                              .arg(sm.riseLen).arg(sm.flatLen).arg(sm.fallLen)
                              .arg(sm.riseSlope,0,'f',3).arg(sm.fallSlope,0,'f',3)
                              .arg(sm.flatStd,0,'f',3).arg(sm.peak,0,'f',1).arg(sm.baseline,0,'f',1)
                              .arg(sm.snr,0,'f',2));
                          emit shapeDetected(1, st, sm);
                      }
                  }
                 pRon=false;
                 }

                 ;break;
           case 1:
            // Timing
               if(pLon){for(int j=0;j<BW;j++)
                   hLeft->add(j,(thL[(j+bcnt)%BW])*hg);
                  pLon=false;
               }
               if(pRon){for(int j=0;j<BW;j++)
                   hRight->add(j,(thR[(j+bcnt)%BW])*hg);
                  pRon=false;
                 }
               ;break;
            // Input
           case 2:
               if(pLon){
                   // 保存原始脉冲数据用于参数估算
                   lastInputPulseL.clear();
                   lastInputPulseL.reserve(BW);
                   for(int j=0;j<BW;j++) {
                       if((i+1+2*j-K-L-PW)<readcount) {
                           double val = V(adcdata,i+2*j-3*PW);
                           lastInputPulseL.append(val);
                           hLeft->add(j, val*hg+ho);
                       }
                   }
                   hasInputPulseData = true;
                  pLon=false;
                 }
               if(pRon){
                   // 保存原始脉冲数据用于参数估算
                   lastInputPulseR.clear();
                   lastInputPulseR.reserve(BW);
                   for(int j=0;j<BW;j++) {
                       if((i+1+2*j-K-L-PW)<readcount) {
                           double val = V(adcdata,i+1+2*j-3*PW);
                           lastInputPulseR.append(val);
                           hRight->add(j, val*hg+ho);
                       }
                   }
                   hasInputPulseData = true;
                  pRon=false;
               };break;
               // Normalized Trapes
           case 3:
                 if(pLon){for(int j=0;j<BW;j++)
                  hLeft->add(j,(V(adcdata,i+2*j-3*PW)-V(adcdata,i-3*PW))*hg);
                  pLon=false;
                 }
                 if(pRon){for(int j=0;j<BW;j++)
                  hRight->add(j,(V(adcdata,i+1+2*j-3*PW)-V(adcdata,i+1-3*PW))*hg);
                  pRon=false;
                 };break;
           case 9:
                 if(pLon){for(int j=0;j<BW;j++){
                  hLeft->add(j,(V(adcdata,i+2*j-K-L-PW)-V(adcdata,i-K-L-PW))/500.0*hg+200+ho);
                  hLeft->add(j,hL[(j+bcnt)%BW]/100.0*hg+600+ho);
                     }
                  pLon=false;
                 }
                 if(pRon){for(int j=0;j<BW;j++){
                  hRight->add(j,((adcdata[i+1+2*j-K-L-PW]&0x3fff)-(adcdata[i+1-K-L-PW]&0x3fff))/500.0*hg+200+ho);
                  hRight->add(j,hR[(j+bcnt)%BW]/100.0*hg+600+ho);
                     }
                  pRon=false;
                 };break;
           case 5:
                if(pLon){for(int j=0;j<BW;j++){
                  hLeft->add(j,(V(adcdata,i+2*j-K-L-PW)-V(adcdata,i-K-L-PW))/500.0*hg+200+ho);
                  hLeft->add(j,thL[(j+bcnt)%BW]/100.0*hg+600+ho);
                    }
                  pLon=false;
                 }
                if(pRon){for(int j=0;j<BW;j++){
                  hRight->add(j,(V(adcdata,i+1+2*j-K-L-PW)-V(adcdata,i+1-K-L-PW))/500.0*hg+200+ho);
                  hRight->add(j,thR[(j+bcnt)%BW]/100.0*hg+600+ho);
                    }
                  pRon=false;
                 };
                 break;
           case 6:
                 if(pLon){for(int j=0;j<BW;j++){
                  hLeft->add(j,hL[(j+bcnt)%BW]/100.0*hg+100+ho);
                  hLeft->add(j,thL[(j+bcnt)%BW]/100.0*hg+600+ho);
                     }
                  pLon=false;
                 }
                 if(pRon){for(int j=0;j<BW;j++){
                  hRight->add(j,hR[(j+bcnt)%BW]/100.0*hg+100+ho);
                  hRight->add(j,thR[(j+bcnt)%BW]/100.0*hg+600+ho);
                     }
                  pRon=false;
                 };
                 break;
           case 7: //10xtime
                  if(pLon){for(int j=0;j<BW;j++)
                   if((i+1+20*j-K-L-PW)<readcount)
                     hLeft->add(j,V(adcdata,i+20*j-10*PW)*hg+ho);
                     pLon=false;
                    }
                  if(pRon){for(int j=0;j<BW;j++)
                    if((i+1+20*j-K-L-PW)<readcount)
                     hRight->add(j,V(adcdata,i+1+20*j-10*PW)*hg+ho);
                     pRon=false;
                  };break;
                  // Normalized Trapesoid
           case 4:
                        if((pLon&&fLok)){

                         //bl=0;
                         for(int j=0;j<BW;j++)
                          hLeft->add(j,(10000*(hL[(j+bcnt)%BW]-bl)/(hL[(BW/2+bcnt)%BW]-bl))*1.0*hg-5000);//-hL[(bcnt+1)%BW]
                        pLon=false;
                        }
                        if((pRon&&fRok)){
                         //br=0;
                         for(int j=0;j<BW;j++)
                         //hRight->add(j,(hR[(j+bcnt)%BW]-hR[(bcnt+5)%BW])*1.0*hg+ho);
                         hRight->add(j,(10000*(hR[(j+bcnt)%BW]-br)/(hR[(BW/2+bcnt)%BW]-br))*1.0*hg-5000);
                        pRon=false;
                        }

                        ;break;
             } // if end of trapesoid is lower than
             i++;
            }
#endif


// pulse!=0 means coincidence is already processing

   if((pulse==0)&&(pulseR>0)&&(pulseL>0)&&(abs(pulseL-pulseR)<=coincTime)) // do pulse processing if there are two pulses and time delay between pulses is lower as coincTime
   {dtime=pulseL-pulseR;pulse=PW;DT.addValue(dtime);}

   if(pulse==1)CC++;
   // find maximums inside trapesoid pulses
    if(pulse>0){
     pulse--;

     if(pulse==0){

         int shL;int shR;
         if(dtime<0){shL=dtime;shR=0;}
         else if(dtime>0){shL=0;shR=-1*dtime;}
           else{shL=0;shR=0;}

        // qDebug()<<"hL1"<<hL[((L>>1)+(K>>1)+bcnt+shL+(M>>2))%BW]<<"HL2"<<hL[(bcnt+shL+(M>>4))%BW]<<"hR1"<<hR[((L>>1)+(K>>1)+bcnt+shR+(M>>2))%BW]<<"hR2"<<hR[(bcnt+shR+(M>>4))%BW];
         //L/2+K/2


#if 1

                  //    ((hL[(bcnt+BW-(M>>1)+shL)%BW])>Bmin0)&&((hL[(bcnt+BW-(M>>1)+shL)%BW])<Bmax0)&&((hR[(bcnt+BW-(M>>1)+shL)%BW])>Bmin1)&&((hR[(bcnt+BW-(M>>1)+shL)%BW])<Bmax1)
                  //     &&(rzL<(filt*1e10))&&(rzR<(filt*1e10)))



      if((fLok)&&(fRok))
        {opimp++;

/*
         double sumL=0;
         double sumR=0;
         int N=0;
         for(int m=(BW>>1)-(M>>3);m<((BW>>1)+(M>>3));m++)
         {
             N++;
             sumL+=hL[(m+bcnt+shL)%BW];
             sumR+=hR[(m+bcnt+shR)%BW];
         }
         sumL/=N;
         sumR/=N;
         double rzL=0;
         double rzR=0;
         for(int m=(BW>>1)-(M>>4);m<((BW>>1)+(M>>4));m++)
         {
             rzL+=(hL[(m+bcnt+shL)%BW]-sumL)*(hL[(m+bcnt+shL)%BW]-sumL);
             rzR+=(hR[(m+bcnt+shR)%BW]-sumR)*(hR[(m+bcnt+shR)%BW]-sumR);
         }
         rzL/=N;
         rzR/=N;
//         qDebug()<<"rzL"<<rzL;
// temperature correction
         if(TempCorr){
           maxL+=(TempAL*Temper*Temper+TempBL*Temper);
           maxR+=(TempAR*Temper*Temper+TempBR*Temper);
         }


         // if(((hL[(bcnt+(M>>1)+shL)%BW])>Bmin0)&&((hL[(bcnt+(M>>1)+shL)%BW])<Bmax0)&&((hR[(bcnt+(M>>1)+shL)%BW])>Bmin1)&&((hR[(bcnt+(M>>1)+shL)%BW])<Bmax1)&&
         //    ((hL[(bcnt+BW-(M>>1)+shL)%BW])>Bmin0)&&((hL[(bcnt+BW-(M>>1)+shL)%BW])<Bmax0)&&((hR[(bcnt+BW-(M>>1)+shL)%BW])>Bmin1)&&((hR[(bcnt+BW-(M>>1)+shL)%BW])<Bmax1)
         //     &&(rzL<(filt*1e10))&&(rzR<(filt*1e10)))
         //double Rv=hR[(bcnt+(BW>>1)+shR)%BW]-hR[(bcnt+5)%BW];
         //double Lv=hL[(bcnt+(BW>>1)+shL)%BW]-hL[(bcnt+5)%BW];
 */
       //  Rv=hR[(bcnt+(BW>>1)+shR)%BW]-br;
       //  Lv=hL[(bcnt+(BW>>1)+shL)%BW]-bl;

/*
        if((Lv>Lvmin)&&(Lv<Lvmax))B1R.addValue(Rv);
        if((Rv>Rvmin)&&(Rv<Rvmax))B1L.addValue(Lv);
*/
      //emit logMessage("B1L B1R.addValue ....");
         int retB1L = B1L.addValue(Lv);
         int retB1R = B1R.addValue(Rv);
         
         // 记录返回值
         static int b1lRet0Count = 0, b1lRet1Count = 0;
         static int b1rRet0Count = 0, b1rRet1Count = 0;
         if (retB1L == 0) b1lRet0Count++;
         else if (retB1L == 1) b1lRet1Count++;
         if (retB1R == 0) b1rRet0Count++;
         else if (retB1R == 1) b1rRet1Count++;
         
         static int b1CallCount = 0;
         if (++b1CallCount % 1000 == 0) {
             emit logMessage(QString("[B1L/B1R] addValue: Lv=%1, Rv=%2, B1L.N=%3, B1R.N=%4, B1L.ret=%5, B1R.ret=%6")
                 .arg(Lv, 0, 'f', 2)
                 .arg(Rv, 0, 'f', 2)
                 .arg(B1L.getN(), 0, 'f', 0)
                 .arg(B1R.getN(), 0, 'f', 0)
                 .arg(retB1L)
                 .arg(retB1R));
             emit logMessage(QString("[B1L/B1R] Statistics: B1L ret0=%1, ret1=%2; B1R ret0=%3, ret1=%4")
                 .arg(b1lRet0Count)
                 .arg(b1lRet1Count)
                 .arg(b1rRet0Count)
                 .arg(b1rRet1Count));
         }
         
         emit logMessage(QString("[AdlinkADC] Emitting energyLR signal: Lv=%1, Rv=%2")
             .arg(Lv, 0, 'f', 2)
             .arg(Rv, 0, 'f', 2));
         emit energyLR(Lv,Rv);// middle of the pulse (FWHM 3keV)
             //emit energyLR(hL[(bcnt+shL+(K>>1)+(M>>1))%BW]-hL[(bcnt+shL+(M>>3))%BW],hR[(bcnt+shR+(K>>1)+(M>>1))%BW]-hR[(bcnt+shR+(M>>3))%BW]);// middle of the pulse (FWHM 3keV)
            //emit energyLR(maxL,maxR); // max Value FWHM 3.2keV
            //emit energyLR(sumL,sumR); // Flat Top average
           cpimp++;
           pimp++;

           //} //swith
         }//filter
#else
         //qDebug()<<"hL"<<hL[(bcnt+(BW>>1)+shL)%BW]<<"hR"<<hR[(bcnt+(BW>>1)+shR)%BW];
        if((fLok)&&(fRok)) {
            double Lv = hL[(bcnt+(BW>>1)+shL)%BW];
            double Rv = hR[(bcnt+(BW>>1)+shR)%BW];
            emit logMessage(QString("[AdlinkADC] Emitting energyLR signal: Lv=%1, Rv=%2")
                .arg(Lv, 0, 'f', 2)
                .arg(Rv, 0, 'f', 2));
            emit energyLR(Lv, Rv);// middle of the pulse (FWHM 3keV)
        }
#endif
    }//pulse=0
  }//pulse>0
  bcnt++;
  if(bcnt==BW)bcnt=0;

  }//for
#if 1

  int currentCase = Bcounts % 5;
  static int lastCase = -1;
  if (currentCase != lastCase) {
      emit logMessage(QString("[Hist1D] Bcounts=%1, case=%2, preparing to send: %3")
          .arg(Bcounts)
          .arg(currentCase)
          .arg(currentCase == 0 ? "H1L (Left energy)" : 
               currentCase == 1 ? "H1R (Right energy)" : 
               currentCase == 2 ? "B1L (Left baseline)" : 
               currentCase == 3 ? "B1R (Right baseline)" : "DT (Dead time)"));
      lastCase = currentCase;
  }
  
  switch (currentCase) {
  case 0: 
  {
      QVector<double>* h1lData = H1L.getData();
      if (!h1lData)
      { 
          emit logMessage("[Hist1D] ERROR: H1L data pointer is null - skipping transmission");
          break; 
      }
      
      int dataSize = h1lData->size();
      double sum = 0;
      double maxVal = 0;
      int nonZeroCount = 0;
      int maxIndex = -1;
      // 检查整个数组以找到实际数据位置
      for (int i = 0; i < dataSize; ++i) {
          double val = h1lData->at(i);
          sum += val;
          if (val > maxVal) {
              maxVal = val;
              maxIndex = i;
          }
          if (val > 0) nonZeroCount++;
      }
      
      emit logMessage(QString("[Hist1D] Emitting leftHist: size=%1, totalSum=%2, maxVal=%3 at index=%4, nonZeroCount=%5")
          .arg(dataSize)
          .arg(sum, 0, 'f', 0)
          .arg(maxVal, 0, 'f', 2)
          .arg(maxIndex)
          .arg(nonZeroCount));
      
      emit leftHist(h1lData);
      break;
  }
  case 1: 
  {
      QVector<double>* h1rData = H1R.getData();
      if (!h1rData) 
      {
          emit logMessage("[Hist1D] ERROR: H1R data pointer is null - skipping transmission");
          break;
      }
      
      int dataSize = h1rData->size();
      double sum = 0;
      double maxVal = 0;
      int nonZeroCount = 0;
      int maxIndex = -1;
      // 检查整个数组以找到实际数据位置
      for (int i = 0; i < dataSize; ++i) {
          double val = h1rData->at(i);
          sum += val;
          if (val > maxVal) {
              maxVal = val;
              maxIndex = i;
          }
          if (val > 0) nonZeroCount++;
      }
      
      emit logMessage(QString("[Hist1D] Emitting rightHist: size=%1, totalSum=%2, maxVal=%3 at index=%4, nonZeroCount=%5")
          .arg(dataSize)
          .arg(sum, 0, 'f', 0)
          .arg(maxVal, 0, 'f', 2)
          .arg(maxIndex)
          .arg(nonZeroCount));
      
      emit rightHist(h1rData);
      break;
  }
  case 2: 
  {
      QVector<double>* b1lData = B1L.getData();
      if (!b1lData) 
      { 
          emit logMessage("[Hist1D] ERROR: B1L data pointer is null - skipping transmission");
          break; 
      }
      
      int dataSize = b1lData->size();
      double sum = 0;
      double maxVal = 0;
      int nonZeroCount = 0;
      int maxIndex = -1;
      // 检查整个数组以找到实际数据位置
      for (int i = 0; i < dataSize; ++i) {
          double val = b1lData->at(i);
          sum += val;
          if (val > maxVal) {
              maxVal = val;
              maxIndex = i;
          }
          if (val > 0) nonZeroCount++;
      }
      
      emit logMessage(QString("[Hist1D] Emitting leftBHist: size=%1, totalSum=%2, maxVal=%3 at index=%4, nonZeroCount=%5")
          .arg(dataSize)
          .arg(sum, 0, 'f', 0)
          .arg(maxVal, 0, 'f', 2)
          .arg(maxIndex)
          .arg(nonZeroCount));
      
      emit leftBHist(b1lData);
      break;
  }
  case 3: 
  {
      QVector<double>* b1rData = B1R.getData();
      if (!b1rData) 
      { 
          emit logMessage("[Hist1D] ERROR: B1R data pointer is null - skipping transmission");
          break;
      }
      
      int dataSize = b1rData->size();
      double sum = 0;
      double maxVal = 0;
      int nonZeroCount = 0;
      int maxIndex = -1;
      // 检查整个数组以找到实际数据位置
      for (int i = 0; i < dataSize; ++i) {
          double val = b1rData->at(i);
          sum += val;
          if (val > maxVal) {
              maxVal = val;
              maxIndex = i;
          }
          if (val > 0) nonZeroCount++;
      }
      
      emit logMessage(QString("[Hist1D] Emitting rightBHist: size=%1, totalSum=%2, maxVal=%3 at index=%4, nonZeroCount=%5")
          .arg(dataSize)
          .arg(sum, 0, 'f', 0)
          .arg(maxVal, 0, 'f', 2)
          .arg(maxIndex)
          .arg(nonZeroCount));
      
      emit rightBHist(b1rData);
      break;
  }
  case 4: 
  {
      QVector<double>* dtData = DT.getData();
      if (!dtData) 
      { 
          emit logMessage("DT data pointer is null - skipping transmission");
          break;
      }
      emit DTHist(dtData);
      QString dtStr;
      if (dtData->isEmpty()) 
      { 
          dtStr = "empty"; 
      }
      else 
      { 
          for (int i = 0; i < dtData->size(); ++i)
          {
              dtStr += QString::number((*dtData)[i], 'f', 3);
              if (i < dtData->size() - 1) dtStr += ", ";
          } 
      }
      //emit logMessage(QString("DT data content: [%1]").arg(dtStr));
      break;
  }
  }
Bcounts++;
#else
emit leftHist(H1L.getData());
emit rightHist(H1R.getData());
emit leftBHist(B1L.getData());
emit rightBHist(B1R.getData());
#endif
  if(bScopeOn)
  {
    emit leftCount(LC);
    emit rightCount(RC);
    emit coincCount(CC);
  }


}




void AdlinkADC::setEML(double em)
{
    EM_L=60.0*em/sampintrv-0.5;
}

void AdlinkADC::setEMR(double em)
{
    EM_R=60.0*em/sampintrv-0.5;
}

void AdlinkADC::setGainL(double g)
{
    gainL = g* gainL;
}

void AdlinkADC::setGainR(double g)
{
    gainR=g*gainR;
}
void AdlinkADC::setClearOp(BOOLEAN status)
{
    clear_op=status;
}

void AdlinkADC::restetCount()
{
    emit counts(cpimp);
    emit allcounts(pimp);
    emit sopimp(opimp);
    if(opimp!=0)emit filtered((100*cpimp)/opimp);
    cpimp=0;
    opimp=0;
    pimp=0; // ?
}

void AdlinkADC::clearhistL()
{

   if(bScopeOn&&(cnt%corr==0))hLeft->reset();
}

void AdlinkADC::clearhistR()
{
    if(bScopeOn&&(cnt%corr==0))hRight->reset();
}

void AdlinkADC::correctT(int value)
{
    corr=value;

}

void AdlinkADC::hgain(int value)
{
    hg=value;
    cnt=corr-1;
}

void AdlinkADC::hoffset(int value)
{
    ho=value;
    cnt=corr-1;
}

void AdlinkADC::setInputDisplay(int value)
{
    InputDisplay=value;
    switch (InputDisplay) {

        case 0: { //Trapesoid
            double useK;
            if (optimizeModeEnabled && optimizedParamsValid) {
                useK = optimizedParams.K;      // 已有估算参数时，使用估算的 K
            } else {
                useK = K / 2.0;                // 内部 K 已乘 2，恢复到 UI 等效值
            }
            double yRes = useK * 4000.0;
            double yOff = -6.0E5 * useK;
            hLeft->setYResolution(yRes);
            hRight->setYResolution(yRes);
            hLeft->setYoffset(yOff);
            hRight->setYoffset(yOff);
            break;
        }
        case 1: //Timing Pulse
        hLeft->setYResolution(1e2);
        hRight->setYResolution(1e2);
        hLeft->setYoffset(-5e4);
        hRight->setYoffset(-5e4);
             break;
    case 2: // Input Pulse
        hLeft->setYResolution(0x3fff/1000.0);
        hRight->setYResolution(0x3fff/1000.0);
        hLeft->setYoffset(-0x1fff);
        hRight->setYoffset(-0x1fff);
         break;
    case 3:
         hLeft->setYResolution(0x3fff/1000.0);
         hRight->setYResolution(0x3fff/1000.0);
         hLeft->setYoffset(-0x1fff);
         hRight->setYoffset(-0x1fff);
         break;
    default:
         hLeft->setYResolution(0x3fff/1000.0);
         hRight->setYResolution(0x3fff/1000.0);
         hLeft->setYoffset(-0x1fff);
         hRight->setYoffset(-0x1fff);


    }

}

void AdlinkADC::ScopeOn(bool value)
{
    bScopeOn=value;
}

void AdlinkADC::applyOptimizedParams(const EstimatedParams& params, int channel)
{
    optimizedParams = params;
    optimizedParamsValid = true;

    if(!uiBackup.valid) {
        uiBackup.valid = true;
        uiBackup.K = K;
        uiBackup.M = M;
        uiBackup.L = L;
        uiBackup.PW = PW;
        uiBackup.BW = BW;
        uiBackup.EM_L = EM_L;
        uiBackup.EM_R = EM_R;
        uiBackup.gainL = gainL;
        uiBackup.gainR = gainR;
    }

    // 根据通道参数应用估算参数
    if(channel == 0) {
        // 左通道：更新 K, M（共享），TauL, GainL（左通道专用）
        int newK = qMax(2, 2 * (params.K / static_cast<int>(sampintrv)));
        int newM = qMax(2, 2 * (params.M / static_cast<int>(sampintrv)));
        K = newK;
        M = newM;
        L = M + K;
        PW = (L >> 1) + (K >> 1) + M;
        BW = PW + M;
        EM_L = (60.0 * params.TauL) / sampintrv - 0.5;
        gainL = params.GainL / sampintrv;
        
        // 更新显示尺度（基于估算的 K）
        double yRes = params.K * 4000.0;
        double yOff = -6.0E5 * params.K;
        hLeft->setYResolution(yRes);
        hLeft->setYoffset(yOff);
        
        emit logMessage(QString("[OptimizeMode] Applied optimized params (Left channel) to realtime: K=%1, M=%2, TauL=%3, GainL=%4, YRes=%5, YOff=%6")
            .arg(params.K).arg(params.M)
            .arg(params.TauL, 0, 'f', 3)
            .arg(params.GainL, 0, 'f', 7)
            .arg(yRes, 0, 'f', 2).arg(yOff, 0, 'f', 2));
    } else if(channel == 1) {
        // 右通道：更新 K, M（共享，可能覆盖左通道的值），TauR, GainR（右通道专用）
        int newK = qMax(2, 2 * (params.K / static_cast<int>(sampintrv)));
        int newM = qMax(2, 2 * (params.M / static_cast<int>(sampintrv)));
        K = newK;
        M = newM;
        L = M + K;
        PW = (L >> 1) + (K >> 1) + M;
        BW = PW + M;
        EM_R = (60.0 * params.TauR) / sampintrv - 0.5;
        gainR = params.GainR / sampintrv;
        
        // 更新显示尺度（基于估算的 K）
        double yRes = params.K * 4000.0;
        double yOff = -6.0E5 * params.K;
        hRight->setYResolution(yRes);
        hRight->setYoffset(yOff);
        
        emit logMessage(QString("[OptimizeMode] Applied optimized params (Right channel) to realtime: K=%1, M=%2, TauR=%3, GainR=%4, YRes=%5, YOff=%6")
            .arg(params.K).arg(params.M)
            .arg(params.TauR, 0, 'f', 3)
            .arg(params.GainR, 0, 'f', 7)
            .arg(yRes, 0, 'f', 2).arg(yOff, 0, 'f', 2));
    } else {
        // channel == -1: 同时应用左右通道（兼容旧接口）
        int newK = qMax(2, 2 * (params.K / static_cast<int>(sampintrv)));
        int newM = qMax(2, 2 * (params.M / static_cast<int>(sampintrv)));
        K = newK;
        M = newM;
        L = M + K;
        PW = (L >> 1) + (K >> 1) + M;
        BW = PW + M;
        EM_L = (60.0 * params.TauL) / sampintrv - 0.5;
        EM_R = (60.0 * params.TauR) / sampintrv - 0.5;
        gainL = params.GainL / sampintrv;
        gainR = params.GainR / sampintrv;

        double yRes = params.K * 4000.0;
        double yOff = -6.0E5 * params.K;
        hLeft->setYResolution(yRes);
        hRight->setYResolution(yRes);
        hLeft->setYoffset(yOff);
        hRight->setYoffset(yOff);

        emit logMessage(QString("[OptimizeMode] Applied optimized params (Both channels) to realtime: K=%1, M=%2, TauL=%3, TauR=%4, GainL=%5, GainR=%6, YRes=%7, YOff=%8")
            .arg(params.K).arg(params.M)
            .arg(params.TauL, 0, 'f', 3).arg(params.TauR, 0, 'f', 3)
            .arg(params.GainL, 0, 'f', 7).arg(params.GainR, 0, 'f', 7)
            .arg(yRes, 0, 'f', 2).arg(yOff, 0, 'f', 2));
    }
}

void AdlinkADC::restoreUiParams()
{
    if(!uiBackup.valid) {
        optimizedParamsValid = false;
        return;
    }

    K = uiBackup.K;
    M = uiBackup.M;
    L = uiBackup.L;
    PW = uiBackup.PW;
    BW = uiBackup.BW;
    EM_L = uiBackup.EM_L;
    EM_R = uiBackup.EM_R;
    gainL = uiBackup.gainL;
    gainR = uiBackup.gainR;

    optimizedParamsValid = false;

    // 恢复显示尺度（使用当前 UI 的 K 值）
    hLeft->setYResolution((K/2) * 4000.0);
    hRight->setYResolution((K/2) * 4000.0);
    hLeft->setYoffset(-6.0E5 * (K/2));
    hRight->setYoffset(-6.0E5 * (K/2));

    emit logMessage(QString("[OptimizeMode] Restored UI params: K=%1, M=%2, TauL=%3, TauR=%4, GainL=%5, GainR=%6")
        .arg(K/2).arg(M/2)
        .arg(settings.value("TauL",45.0).toDouble(),0,'f',3)
        .arg(settings.value("TauR",45.0).toDouble(),0,'f',3)
        .arg(gainL*sampintrv,0,'f',7)
        .arg(gainR*sampintrv,0,'f',7));
}

void AdlinkADC::setUseFixedFlatWidth(bool useFixed)
{
    useFixedFlatWidth = useFixed;
    emit logMessage(QString("[AdlinkADC] Flat width calculation mode set to: %1")
        .arg(useFixed ? "Fixed (1.1μs, conforms to documentation)" : "Dynamic estimation (from input pulse)"));
}

void AdlinkADC::setOptimizeMode(bool enabled)
{
    bool wasEnabled = optimizeModeEnabled;
    optimizeModeEnabled=enabled;
    
    if(enabled) {
        emit logMessage(QString("[OptimizeMode] Enabled - Switching to auto-estimated parameters from input pulse"));
        emit logMessage(QString("[OptimizeMode] Flat width calculation: %1")
            .arg(useFixedFlatWidth ? "Fixed (1.1μs)" : "Dynamic estimation"));
        emit logMessage(QString("[OptimizeMode] Clearing previous display (hLeft and hRight)"));
        // 清除之前的显示
        if(bScopeOn) {
            hLeft->reset();
            hRight->reset();
            emit logMessage(QString("[OptimizeMode] Display cleared, waiting for input pulse data"));
        }
    } else {
        emit logMessage(QString("[OptimizeMode] Disabled - Switching back to UI parameters"));
        // 退出优化模式时，恢复 UI 参数
        restoreUiParams();
        if(wasEnabled) {
            // 从优化模式切换回原模式，清除优化模式的显示
            emit logMessage(QString("[OptimizeMode] Clearing optimize mode display"));
            if(bScopeOn) {
                hLeft->reset();
                hRight->reset();
                emit logMessage(QString("[OptimizeMode] Display cleared, switching to normal mode"));
            }
        }
    }
}

AdlinkADC::EstimatedParams AdlinkADC::estimateTrapezoidParams(
    const QVector<double>& inputPulse, int channel)
{
    EstimatedParams params;
    
    emit logMessage(QString("[EstimateParams-%1] Starting parameter estimation: inputPulse.size()=%2")
        .arg(channel)
        .arg(inputPulse.size()));
    
    if(inputPulse.isEmpty()) {
        // 使用默认值
        params.K = K / 2;  // 转换回原始单位
        params.M = M / 2;
        params.TauL = settings.value("TauL", 45.0).toDouble();
        params.TauR = settings.value("TauR", 45.0).toDouble();
        params.GainL = gainL * sampintrv;  // 转换回原始单位
        params.GainR = gainR * sampintrv;
        emit logMessage(QString("[EstimateParams-%1] Input pulse is empty, using default values: K=%2, M=%3")
            .arg(channel)
            .arg(params.K).arg(params.M));
        return params;
    }
    
    double baseline = 0;
    int baseWin = qMin(16, inputPulse.size() / 20);
    if(baseWin < 1) baseWin = 1;
    for(int i = 0; i < baseWin; i++) {
        baseline += inputPulse[i];
    }
    baseline /= baseWin;
    
    double peak = baseline;
    int peakIdx = 0;
    for(int i = 0; i < inputPulse.size(); i++) {
        if(inputPulse[i] > peak) {
            peak = inputPulse[i];
            peakIdx = i;
        }
    }
    double amplitude = peak - baseline;
    
    if(amplitude <= 0) {
        // 无效脉冲，使用默认值
        params.K = K / 2;
        params.M = M / 2;
        params.TauL = settings.value("TauL", 45.0).toDouble();
        params.TauR = settings.value("TauR", 45.0).toDouble();
        params.GainL = gainL * sampintrv;
        params.GainR = gainR * sampintrv;
        return params;
    }
    
    double rise10 = baseline + 0.1 * amplitude;
    double rise90 = baseline + 0.9 * amplitude;
    int riseStart = 0, riseEnd = peakIdx;
    for(int i = 0; i < peakIdx; i++) {
        if(inputPulse[i] >= rise10 && riseStart == 0) riseStart = i;
        if(inputPulse[i] >= rise90 && riseEnd == peakIdx) riseEnd = i;
    }
    int riseTime = qMax(4, riseEnd - riseStart);
    if(riseTime == 0) riseTime = 4;

    riseTime = qBound(10, riseTime, 200);
    double fall10 = baseline + 0.1 * amplitude;
    int fallEnd = inputPulse.size() - 1;
    for(int i = peakIdx; i < inputPulse.size(); i++) {
        if(inputPulse[i] <= fall10) {
            fallEnd = i;
            break;
        }
    }
    int fallTime = qMax(4, fallEnd - peakIdx);
    if(fallTime == 0) fallTime = 4;
    
    fallTime = qBound(10, fallTime, 200);
    
    int flatTime;
    if(useFixedFlatWidth) {
        // 平顶采样点数量 = 1.1μs / (sampintrv/60.0) = 1.1 * 60 / sampintrv = 66 / sampintrv
        double flatWidth_us = 1.1;
        flatTime = static_cast<int>(flatWidth_us * 60.0 / sampintrv);
        flatTime = qBound(10, flatTime, 200);
        
        emit logMessage(QString("[EstimateParams-%1] Using fixed flat width: %2μs = %3 samples (sampintrv=%4)")
            .arg(channel)
            .arg(flatWidth_us, 0, 'f', 1)
            .arg(flatTime)
            .arg(sampintrv));
    } else {
        int flatStart = peakIdx;
        int flatEnd = peakIdx;
        double flatThreshold = 0.95 * amplitude;  // 95%峰值高度
        for(int i = peakIdx; i >= 0; i--) {
            if(inputPulse[i] >= baseline + flatThreshold) {
                flatStart = i;
            } else break;
        }
        for(int i = peakIdx; i < inputPulse.size(); i++) {
            if(inputPulse[i] >= baseline + flatThreshold) {
                flatEnd = i;
            } else break;
        }
        flatTime = qMax(4, flatEnd - flatStart);
        if(flatTime == 0) flatTime = 4;
        
        // 限制 flatTime 在合理范围内（M 通常在 10-100 之间）
        flatTime = qBound(10, flatTime, 200);
        
        emit logMessage(QString("[EstimateParams-%1] Using dynamic flat width estimation: %2 samples (from input pulse shape)")
            .arg(channel)
            .arg(flatTime));
    }
    
    int kValue = static_cast<int>((riseTime * static_cast<int>(sampintrv)) / 2);
    int mValue = static_cast<int>((flatTime * static_cast<int>(sampintrv)) / 2);
    params.K = qBound(10, kValue, 200);  // 限制 K 在 10-200 之间（更合理的范围）
    params.M = qBound(10, mValue, 100);  // 限制 M 在 10-100 之间

    double estimatedTau = (fallTime * static_cast<double>(sampintrv)) / 60.0;
    // 限制 Tau 在合理范围内（通常在 10-100 之间）
    estimatedTau = qBound(10.0, estimatedTau, 100.0);
    if(channel == 0) {
        params.TauL = estimatedTau;
        params.TauR = settings.value("TauR", 45.0).toDouble();
    } else {
        params.TauR = estimatedTau;
        params.TauL = settings.value("TauL", 45.0).toDouble();
    }

    double targetOutputAmplitude = amplitude * 1000;  // 目标输出幅度（可以根据需要调整）
    if(amplitude > 0 && params.K > 0) {
        // 根据公式：outputAmplitude = gain * K * 3E6
        // 所以：gain = targetOutputAmplitude / (K * 3E6)
        double estimatedGain = targetOutputAmplitude / (params.K * 3E6);
        // 限制在合理范围内（参考原逻辑：gainL = 0.0003）
        estimatedGain = qBound(1e-7, estimatedGain, 0.001);  // 限制在 1e-7 到 0.001 之间
        if(channel == 0) {
            params.GainL = estimatedGain * sampintrv;  // 转换回原始单位
            params.GainR = gainR * sampintrv;
        } else {
            params.GainR = estimatedGain * sampintrv;
            params.GainL = gainL * sampintrv;
        }
    } else {
        params.GainL = gainL * sampintrv;
        params.GainR = gainR * sampintrv;
    }
    
    // 输出估算结果
    emit logMessage(QString("[EstimateParams-%1] Estimated parameters: "
        "baseline=%2, peak=%3 (at idx=%4), amplitude=%5, "
        "riseTime=%6, fallTime=%7, flatTime=%8, "
        "K=%9, M=%10, Tau=%11, Gain=%12")
        .arg(channel)
        .arg(baseline, 0, 'f', 2)
        .arg(peak, 0, 'f', 2).arg(peakIdx)
        .arg(amplitude, 0, 'f', 2)
        .arg(riseTime).arg(fallTime).arg(flatTime)
        .arg(params.K).arg(params.M)
        .arg(channel == 0 ? params.TauL : params.TauR, 0, 'f', 3)
        .arg(channel == 0 ? params.GainL : params.GainR, 0, 'f', 7));
    
    return params;
}

// 使用估算参数计算梯形波形
QVector<double> AdlinkADC::calculateTrapezoid(
    const QVector<double>& inputPulse, 
    const EstimatedParams& params, 
    int channel)
{
    QVector<double> trapezoid;
    if(inputPulse.isEmpty()) return trapezoid;
    
    // 转换参数到内部单位
    int nK = static_cast<int>(params.K * 2 / static_cast<int>(sampintrv));  // 反向转换：K = (nK * sampintrv) / 2
    int nM = static_cast<int>(params.M * 2 / static_cast<int>(sampintrv));
    int nL = nK + nM;
    double nTau = (channel == 0) ? params.TauL : params.TauR;
    double nGain = (channel == 0) ? params.GainL : params.GainR;
    nGain = nGain / static_cast<double>(sampintrv);  // 转换到内部单位
    
    // 计算EM（根据Tau）
    double nEM = (60.0 * nTau) / static_cast<double>(sampintrv) - 0.5;
    
    // 模拟梯形滤波算法
    qint64 ACC1 = 0;
    qint64 ACC2 = 0;
    
    trapezoid.reserve(inputPulse.size());
    
    // 计算基线
    double baseline = 0;
    int baseWin = qMin(16, inputPulse.size() / 20);
    if(baseWin < 1) baseWin = 1;
    for(int j = 0; j < baseWin; j++) {
        baseline += inputPulse[j];
    }
    baseline /= baseWin;

    static int calcCount = 0;
    bool logDetails = (++calcCount <= 3);  // 前3次计算记录详细信息
    
    if(logDetails) {
        emit logMessage(QString("[CalculateTrapezoid-%1] Starting calculation: inputPulse.size()=%2, baseline=%3, nK=%4, nM=%5, nL=%6, nTau=%7, nGain=%8, nEM=%9")
            .arg(channel)
            .arg(inputPulse.size())
            .arg(baseline, 0, 'f', 2)
            .arg(nK).arg(nM).arg(nL)
            .arg(nTau, 0, 'f', 3)
            .arg(nGain, 0, 'f', 7)
            .arg(nEM, 0, 'f', 3));
    }
    
    double maxACC2 = 0, minACC2 = 0;
    int maxACC2Idx = -1, minACC2Idx = -1;
    
    for(int i = 0; i < inputPulse.size(); i++) {
        // 计算D_c（需要访问历史数据）
        // 原逻辑：D_Lc = V(adcdata,i) - V(adcdata,i-K) - V(adcdata,i-L) + V(adcdata,i-K-L)
        double D_c = 0;
        
        // 确保索引在有效范围内
        if(i >= nK && i >= nL && i >= (nK + nL) && 
           (i - nK) >= 0 && (i - nL) >= 0 && (i - nK - nL) >= 0 &&
           (i - nK) < inputPulse.size() && (i - nL) < inputPulse.size() && (i - nK - nL) < inputPulse.size()) {
            D_c = inputPulse[i] 
                - inputPulse[i - nK] 
                - inputPulse[i - nL] 
                + inputPulse[i - nK - nL];
        } else if(i >= nK && i >= nL && 
                  (i - nK) >= 0 && (i - nL) >= 0 &&
                  (i - nK) < inputPulse.size() && (i - nL) < inputPulse.size()) {
            D_c = inputPulse[i] - inputPulse[i - nK] - inputPulse[i - nL];
        } else if(i >= nK && (i - nK) >= 0 && (i - nK) < inputPulse.size()) {
            D_c = inputPulse[i] - inputPulse[i - nK];
        } else {
            // 初始阶段：使用原始值减去基线
            D_c = inputPulse[i] - baseline;
        }
        
        ACC1 += D_c;
        ACC2 += (ACC1 + nEM * D_c);
        
        // 防止ACC2累积成过大的负数（在下降阶段）
        // 如果ACC2变成很大的负数，可能是计算有问题，需要调整
        // 原逻辑中，ACC2应该是累积值，在脉冲结束后应该回到接近0或正值
        if(ACC2 < -1e6) {
            // 如果ACC2变成很大的负数，记录警告
            static int negativeCount[2] = {0, 0};
            if(++negativeCount[channel] <= 5) {
                emit logMessage(QString("[CalculateTrapezoid-%1] WARNING: ACC2 became very negative at i=%2: ACC2=%3, D_c=%4, ACC1=%5, nK=%6, nL=%7")
                    .arg(channel)
                    .arg(i)
                    .arg(ACC2, 0, 'f', 2)
                    .arg(D_c, 0, 'f', 2)
                    .arg(ACC1, 0, 'f', 2)
                    .arg(nK)
                    .arg(nL));
            }
            // 可以选择：限制ACC2的最小值，或者重置
            // ACC2 = qMax(ACC2, -1e6);  // 限制最小值
        }
        
        // 跟踪ACC2的最大最小值
        if(i == 0 || ACC2 > maxACC2) {
            maxACC2 = ACC2;
            maxACC2Idx = i;
        }
        if(i == 0 || ACC2 < minACC2) {
            minACC2 = ACC2;
            minACC2Idx = i;
        }

        if(logDetails && (i < 10 || i % 50 == 0)) {
            emit logMessage(QString("[CalculateTrapezoid-%1] i=%2: inputPulse[%2]=%3, D_c=%4, ACC1=%5, ACC2=%6")
                .arg(channel)
                .arg(i)
                .arg(inputPulse[i], 0, 'f', 2)
                .arg(D_c, 0, 'f', 2)
                .arg(ACC1, 0, 'f', 2)
                .arg(ACC2, 0, 'f', 2));
        }
        
        double trapValue = ACC2 * nGain;
        trapezoid.append(trapValue);
    }
    
    // 输出统计信息
    if(logDetails) {
        emit logMessage(QString("[CalculateTrapezoid-%1] Calculation complete: trapezoid.size()=%2, ACC2 range=[%3 (at %4), %5 (at %6)], nGain=%7")
            .arg(channel)
            .arg(trapezoid.size())
            .arg(minACC2, 0, 'f', 2).arg(minACC2Idx)
            .arg(maxACC2, 0, 'f', 2).arg(maxACC2Idx)
            .arg(nGain, 0, 'f', 7));
        
        if(!trapezoid.isEmpty()) {
            double trapMin = trapezoid[0], trapMax = trapezoid[0];
            for(int i = 0; i < trapezoid.size(); i++) {
                if(trapezoid[i] < trapMin) trapMin = trapezoid[i];
                if(trapezoid[i] > trapMax) trapMax = trapezoid[i];
            }
            emit logMessage(QString("[CalculateTrapezoid-%1] Trapezoid value range: min=%2, max=%3")
                .arg(channel)
                .arg(trapMin, 0, 'f', 2)
                .arg(trapMax, 0, 'f', 2));
        }
    }
    
    return trapezoid;
}

