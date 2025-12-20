#include "histogram1d.h"
#include <QDebug>
Histogram1d::Histogram1d(QObject *parent) :
    QObject(parent)
{
    InitOk=false;
    iD=0;
}

Histogram1d::~Histogram1d()
{
}

QVector<double> *Histogram1d::getData()
{
    // 检查合并前的状态（检查整个缓冲区，不仅仅是前1000个元素）
    double buf0Sum = 0, buf1Sum = 0, dataSumBefore = 0;
    int buf0NonZero = 0, buf1NonZero = 0, dataNonZeroBefore = 0;
    int buf0MaxIndex = -1, buf1MaxIndex = -1;
    double buf0MaxVal = 0, buf1MaxVal = 0;
    for(int i = 0; i < size; ++i) {
        if (i < buf0.size()) {
            double v = buf0.at(i);
            buf0Sum += v;
            if (v > 0) buf0NonZero++;
            if (v > buf0MaxVal) {
                buf0MaxVal = v;
                buf0MaxIndex = i;
            }
        }
        if (i < buf1.size()) {
            double v = buf1.at(i);
            buf1Sum += v;
            if (v > 0) buf1NonZero++;
            if (v > buf1MaxVal) {
                buf1MaxVal = v;
                buf1MaxIndex = i;
            }
        }
        if (i < data.size()) {
            double v = data.at(i);
            dataSumBefore += v;
            if (v > 0) dataNonZeroBefore++;
        }
    }
    
    emit logMessage(QString("[Histogram1d-%1] getData() called: N=%2, actBuf=%3")
        .arg(iD)
        .arg(N, 0, 'f', 0)
        .arg(actBuf == &buf0 ? "buf0" : "buf1"));
    emit logMessage(QString("[Histogram1d-%1] Before merge: buf0Sum=%2 (nonZero=%3, maxIndex=%4, maxVal=%5), buf1Sum=%6 (nonZero=%7, maxIndex=%8, maxVal=%9), dataSum=%10 (nonZero=%11)")
        .arg(iD)
        .arg(buf0Sum, 0, 'f', 0)
        .arg(buf0NonZero)
        .arg(buf0MaxIndex)
        .arg(buf0MaxVal, 0, 'f', 0)
        .arg(buf1Sum, 0, 'f', 0)
        .arg(buf1NonZero)
        .arg(buf1MaxIndex)
        .arg(buf1MaxVal, 0, 'f', 0)
        .arg(dataSumBefore, 0, 'f', 0)
        .arg(dataNonZeroBefore));
    
    if(actBuf==&buf0){
        actBuf=&buf1;
        for(int i=0;i<size;i++)
        {
            data.replace(i,data.at(i)+buf0.at(i));
        }
        buf0.fill(0,size);

    }else{
        actBuf=&buf0;
        for(int i=0;i<data.size();i++)
        {
            data.replace(i,data.at(i)+buf1.at(i));
        }
        buf1.fill(0,size);
    }
    
    // 检查合并后的状态（检查整个data数组）
    double dataSumAfter = 0;
    int dataNonZeroAfter = 0;
    double dataMax = 0;
    int dataMaxIndex = -1;
    for(int i = 0; i < data.size(); ++i) {
        double v = data.at(i);
        dataSumAfter += v;
        if (v > 0) dataNonZeroAfter++;
        if (v > dataMax) {
            dataMax = v;
            dataMaxIndex = i;
        }
    }
    
    emit logMessage(QString("[Histogram1d-%1] After merge: dataSum=%2 (nonZero=%3), dataMax=%4 at index=%5")
        .arg(iD)
        .arg(dataSumAfter, 0, 'f', 0)
        .arg(dataNonZeroAfter)
        .arg(dataMax, 0, 'f', 2)
        .arg(dataMaxIndex));
    
    return &data;
}

int Histogram1d::addValue(double value)
{
    if(!InitOk) {
        static int notInitCount = 0;
        if (++notInitCount % 1000 == 0) {
            emit logMessage(QString("[Histogram1d-%1] ERROR: Not initialized!").arg(iD));
        }
        return -1;
    }
    
    int index=(value-min)/width;
    if((index<0)||(index>=size)) {
        static int outOfRangeCount[4] = {0, 0, 0, 0};
        static double lastValue[4] = {0, 0, 0, 0};
        if (++outOfRangeCount[iD] % 100 == 0 || qAbs(value - lastValue[iD]) > (max-min)*0.1) {
            lastValue[iD] = value;
            emit logMessage(QString("[Histogram1d-%1] Value out of range: value=%2, index=%3, min=%4, max=%5, size=%6, width=%7")
                .arg(iD)
                .arg(value, 0, 'f', 2)
                .arg(index)
                .arg(min, 0, 'f', 2)
                .arg(max, 0, 'f', 2)
                .arg(size)
                .arg(width, 0, 'f', 6));
            emit logMessage(QString("[Histogram1d-%1] Calculation: index = (value-min)/width = (%2-%3)/%4 = %5")
                .arg(iD)
                .arg(value, 0, 'f', 2)
                .arg(min, 0, 'f', 2)
                .arg(width, 0, 'f', 6)
                .arg((value-min)/width, 0, 'f', 2));
        }
        return 0;
    }

  //  if(N>Nmax){data.fill(0,size);N=0;return 2;}
    if(N<=Nmax)
     {
      double m=actBuf->at(index);
      m++;
      actBuf->replace(index,m);
      N++;
      static int successCount[4] = {0, 0, 0, 0};
      if (++successCount[iD] % 1000 == 0) {
          emit logMessage(QString("[Histogram1d-%1] Successfully added value: value=%2, index=%3, N=%4/%5, bufValue=%6, actBuf=%7")
              .arg(iD)
              .arg(value, 0, 'f', 2)
              .arg(index)
              .arg(N, 0, 'f', 0)
              .arg(Nmax, 0, 'f', 0)
              .arg(m, 0, 'f', 0)
              .arg(actBuf == &buf0 ? "buf0" : "buf1"));
      }
     }
    
    static int lastProgress[4] = {0, 0, 0, 0};
    int currentProgress = (int)((N / Nmax) * 10);
    if (currentProgress > lastProgress[iD] && currentProgress <= 10) {
        lastProgress[iD] = currentProgress;
        emit logMessage(QString("[Histogram1d-%1] Progress: N=%2/%3 (%4%)")
            .arg(iD)
            .arg(N, 0, 'f', 0)
            .arg(Nmax, 0, 'f', 0)
            .arg((N/Nmax)*100, 0, 'f', 1));
    }
    
    if(N==Nmax){
        for(int i=0;i<size;i++)
            data.replace(i,data.at(i)+actBuf->at(i));
        emit isFull();
        emit logMessage(QString("[Histogram1d-%1] Histogram full! N=%2, starting calibration...").arg(iD).arg(N, 0, 'f', 0));
        qDebug()<<"hist is full";
/*        for(int i=0;i<size;i++)
        {
            <<data.at(i);
        }
*/
        calibrate();
    }
    return 1;
}


bool Histogram1d::init(int vsize, double vmin, double vmax, double vNmax, int viD)
{
    if(vsize>1)size=vsize;
    else return false;
    min=vmin;
    max=vmax;
    Nmax=vNmax;
    iD=viD;
    if(min>=max)return false;
    width=(max-min)/size;
    data.clear();
    reset();
    InitOk=true;
    actBufiD=0;
    actBuf=&buf0;    
    loadSettings();
    b_k=1/width;
    b_q=-min/width;
    
    emit logMessage(QString("[Histogram1d-%1] Initialized: size=%2, min=%3, max=%4, width=%5, Nmax=%6")
        .arg(iD)
        .arg(size)
        .arg(min, 0, 'f', 2)
        .arg(max, 0, 'f', 2)
        .arg(width, 0, 'f', 6)
        .arg(Nmax, 0, 'f', 0));
    
    return true;
}

void Histogram1d::loadSettings()
{
    Peak1E=settings.value("Peak1E"+QString::number(iD),511.0).toDouble();
    Peak1LLD=settings.value("Peak1LLD"+QString::number(iD),10).toInt();
    Peak1ULD=settings.value("Peak1ULD"+QString::number(iD),4000).toInt();
    Peak2E=settings.value("Peak2E"+QString::number(iD),1274.537).toDouble();
    Peak2LLD=settings.value("Peak2LLD"+QString::number(iD),5000).toInt();
    Peak2ULD=settings.value("Peak2ULD"+QString::number(iD),9999).toInt();
}

void Histogram1d::calibrate()
{
    loadSettings();
    double lmax=0;
    int imax=0;
    //Peak1
    for(int i=Peak1LLD;i<Peak1ULD;i++)
    {        
        if(data.at(i)>lmax){
            lmax=data.at(i);
            imax=i;
        }
    }
    int l=0;
    for(int i=imax;i>Peak1LLD;i--)
    {
        if(data.at(i)<(lmax/4)){l=imax-i;break;}
    }
    int r=0;
    for(int i=imax;i<Peak1ULD;i++)
    {
        if(data.at(i)<(lmax/4)){r=i-imax;break;}
    }

    double A,B,C;
    parabola(imax-l,imax+r,A,B,C);
    Peak1Ch=(-B/(2*A));
    Peak1FWHM=sqrt(-4.0*log(2.0)/A);
    qDebug()<<iD<<"P1:stred"<<Peak1Ch;
    lmax=0;
    imax=0;

    for(int i=Peak2LLD;i<Peak2ULD;i++)
    {
        if(data.at(i)>lmax){
            lmax=data.at(i);
            imax=i;
        }
    }

    parabola(imax-8,imax+9,A,B,C);
    Peak2Ch=(-B/(2*A));
    Peak2FWHM=sqrt(-4.0*log(2.0)/A);
    qDebug()<<iD<<"P2:stred"<<Peak2Ch;
    c_k=(Peak1E-Peak2E)/(Peak1Ch-Peak2Ch);
    c_q=Peak1E-c_k*Peak1Ch;

    v_k=(c_k*size)/(max-min);
    v_q=c_k*size+c_q-v_k*max;
  //  qDebug()<<"c_k"<<c_k<<"c_q"<<c_q;
  //  qDebug()<<"v_k"<<v_k<<"v_q"<<v_q;
    Peak1FWHM=c_k*Peak1FWHM;
    Peak2FWHM=c_k*Peak2FWHM;
    qDebug()<<iD<<"P1FWHM"<<Peak1FWHM<<"P2FWHM"<<Peak2FWHM;
    emit calib1(v_k,v_q);

}

void Histogram1d::reset()
{
    emit logMessage(QString("[Histogram1d-%1] reset() called: N was %2, clearing all buffers")
        .arg(iD)
        .arg(N, 0, 'f', 0));
    buf0.fill(0,size);
    buf1.fill(0,size);
    data.fill(0,size);N=0;
}



void Histogram1d::parabola(int from, int to, double &a, double &b, double &c)
{
    long double sum1X2=0, sum2X2=0,sumX1X2=0,sumX1Y=0,sumX2Y=0,prX1=0,prX2=0,prY=0;
    double iN=to-from;
    if((iN>2)&&(to>=0)&&(to<size)&&(from>=0)&&(to<size))
    {
    for(int iX=from;iX<to;iX++)
    {prX1+=iX;
        prX2+=(1.0*iX*iX);
        prY+=log(data.at(iX));
    }
    prX1=prX1/(iN);
    prX2=prX2/(iN);
    prY=prY/(iN);
    for(int iX=from;iX<to;iX++)
    {
        sum1X2+=((1.0*iX-prX1)*(1.0*iX-prX1));
        sum2X2+=((1.0*iX*iX-prX2)*(1.0*iX*iX-prX2));
        sumX1X2+=((1.0*iX-prX1)*(1.0*iX*iX-prX2));
        sumX1Y+=((1.0*iX-prX1)*(log(data.at(iX))-prY));
        sumX2Y+=((1.0*iX*iX-prX2)*(log(data.at(iX))-prY));
    }
    b=((sumX1Y*sum2X2-(sumX2Y*sumX1X2))/(sum1X2*sum2X2-(sumX1X2*sumX1X2)));
    a=(sumX2Y*sum1X2-(sumX1Y*sumX1X2))/(sum1X2*sum2X2-(sumX1X2*sumX1X2));
    c=prY-b*prX1-a*prX2;
    }
    else
    {a=0;b=0;c=0;}
}
