#include "histproducer.h"
#include "sotosleep.h"
#include "cdbhistogram2d.h"
#include "temperature.h"
#include <QDebug>
#include <cmath>
histproducer::histproducer(QObject *parent) :
    QObject(parent)
{
    doit=false;
    clear_op=false;

    m_hist2d511 = new CDBhistogram2D(1025*1025);
    m_hist2d511->setName("s511");
    m_hist2dAll = new Histogram2D(2000*2000);
    m_hist2dAll->setName("sAll");
    okal=0;okar=0;obl=0;obr=0;
    
    // 初始化校准参数为0（未设置状态）
    c1_k_L=0.0;
    c1_k_R=0.0;
    c1_q_L=0.0;
    c1_q_R=0.0;
    
    // 从设置中读取负能量过滤开关（默认启用以提高性能）
    m_filterNegativeEnergy = settings.value("filterNegativeEnergy", true).toBool();
    
    // 初始化空直方图发送标志
    m_emptyHistogramSent = false;
    
    emit sendstatus(QString("[histproducer] Constructor: initialized with calibration params all zeros (will be set when calibration received), filterNegativeEnergy=%1")
        .arg(m_filterNegativeEnergy ? "enabled" : "disabled"));
}

histproducer::~histproducer()
{
    delete m_hist2d511;
    delete m_hist2dAll;
}

void histproducer::initAll()
{
    doit=false;
    
    m_hist2d511->reset();
    m_hist2dAll->reset();
    
    double kAll = m_hist2dAll->getColumns()/2000.0;
    double k511 = 1.0/settings.value("resolution", 0.066).toDouble();
    m_hist2d511->setResolution(1.0/k511);
    m_hist2d511->setShift(511.0 - (1.0/k511) * m_hist2d511->getColumns()/2.0);
    m_hist2dAll->setResolution(1.0/kAll);
    m_hist2dAll->setShift(0);
    
    // 发送直方图
    emit sendhist2d511(m_hist2d511);
    emit sendhist2dAll(m_hist2dAll);
    emit sendstatus("[histproducer] initAll: Reset histograms and sent empty data to plots");
}


void histproducer::processdata(QVector<Energy> data, Energy min,Energy max)
{
    qDebug()<<"process data :Max L R ="<<max.L<<","<<max.R;
    qDebug()<<"process data :Min L R ="<<min.L<<","<<min.R;
    hdata=data;
    doit=true;
    emit sendstatus(QString("[histproducer] processdata: Received %1 energy pairs, Min(L=%2, R=%3), Max(L=%4, R=%5)")
        .arg(data.size())
        .arg(min.L)
        .arg(min.R)
        .arg(max.L)
        .arg(max.R));
    //dohistogram();
}

void histproducer::dohistogram()
{
    emit sendstatus("[histproducer] dohistogram: Thread started, waiting for data...");
    while(!clear_op){
     if(doit){
      emit sendstatus(QString("[histproducer] dohistogram: Processing data batch, size=%1").arg(hdata.size()));
      
      bool calibrationNotSet = (std::fabs(c1_k_L) < 1e-10 || std::fabs(c1_k_R) < 1e-10);
      if(calibrationNotSet) {
          emit sendstatus(QString("[histproducer] WARNING: Calibration params not set! c1_k_L=%1, c1_k_R=%2, c1_q_L=%3, c1_q_R=%4 - Will send empty histogram to display 2D plot")
              .arg(c1_k_L)
              .arg(c1_k_R)
              .arg(c1_q_L)
              .arg(c1_q_R));
      } else {
          emit sendstatus(QString("[histproducer] Calibration params: c1_k_L=%1, c1_k_R=%2, c1_q_L=%3, c1_q_R=%4")
              .arg(c1_k_L, 0, 'f', 6)
              .arg(c1_k_R, 0, 'f', 6)
              .arg(c1_q_L, 0, 'f', 2)
              .arg(c1_q_R, 0, 'f', 2));
      }

      // 设置直方图参数（即使校准参数未设置，也要设置以便显示界面）
      double kAll=m_hist2dAll->getColumns()/2000.0;
      double k511=1.0/settings.value("resolution",0.066).toDouble();
      m_hist2d511->setResolution(1.0/k511);
      m_hist2d511->setShift(511.0-(1.0/k511)*m_hist2d511->getColumns()/2.0);
      m_hist2dAll->setResolution(1.0/kAll);
      m_hist2dAll->setShift(0);
      double kal=c1_k_L;//m_hist->al*m_hist->getBinWidth().L;
      double kar=c1_k_R;//m_hist->ar*m_hist->getBinWidth().R;
      
      emit sendstatus(QString("[histproducer] Histogram params: kAll=%1, k511=%2, kal=%3, kar=%4")
          .arg(kAll, 0, 'f', 6)
          .arg(k511, 0, 'f', 6)
          .arg(kal, 0, 'f', 6)
          .arg(kar, 0, 'f', 6));

      if(calibrationNotSet) {
          if(!m_emptyHistogramSent) {
              emit sendstatus("[histproducer] Calibration not set, sending empty histograms to display 2D plot interface (first time only)");
              emit sendstatus(QString("[histproducer] Hist2d511 before send: columns=%1, counts=%2, inmax=%3, shift=%4, resolution=%5")
                  .arg(m_hist2d511->getColumns())
                  .arg(m_hist2d511->getCounts(), 0, 'f', 0)
                  .arg(m_hist2d511->getInMax())
                  .arg(m_hist2d511->getShift(), 0, 'f', 6)
                  .arg(m_hist2d511->getResolution(), 0, 'f', 6));
              emit sendstatus(QString("[histproducer] Hist2dAll before send: columns=%1, counts=%2, inmax=%3, shift=%4, resolution=%5")
                  .arg(m_hist2dAll->getColumns())
                  .arg(m_hist2dAll->getCounts(), 0, 'f', 0)
                  .arg(m_hist2dAll->getInMax())
                  .arg(m_hist2dAll->getShift(), 0, 'f', 6)
                  .arg(m_hist2dAll->getResolution(), 0, 'f', 6));
              
              emit sendstatus("[histproducer] Emitting sendhist2d511 signal...");
              emit sendhist2d511(m_hist2d511);
              emit sendstatus("[histproducer] sendhist2d511 signal emitted");
              
              emit sendstatus("[histproducer] Emitting sendhist2dAll signal...");
              emit sendhist2dAll(m_hist2dAll);
              emit sendstatus("[histproducer] sendhist2dAll signal emitted");
              
              emit sendInMax(0);
              emit send511counts(0);
              emit sendstatus("[histproducer] Empty histograms sent, waiting for calibration...");
              m_emptyHistogramSent = true;
          } else {
              // 后续跳过，避免频繁更新UI
              emit sendstatus("[histproducer] Calibration not set, skipping data processing (empty histogram already sent, waiting for calibration)");
          }
          doit=false;
          continue;  // 继续等待下一批数据
      }
      
      if(m_emptyHistogramSent) {
          m_emptyHistogramSent = false;
          emit sendstatus("[histproducer] Calibration set, will send real data now");
      }

      QVector<Energy> localHdata = hdata;  // 值拷贝，创建本地副本
      int dataSize = localHdata.size();     // 保存本地副本的大小
      
      emit sendstatus(QString("[histproducer] Created local copy of hdata: size=%1 (original size=%2)")
          .arg(dataSize)
          .arg(hdata.size()));

      double EVL,EVR;
      double siz=1.0*dataSize;
      double kl=kal/siz;
      double okl=okal/siz;
      double kr=kar/siz;
      double okr=okar/siz;

      long addCount511 = 0;
      long addFail511 = 0;
      long addCountAll = 0;
      long addFailAll = 0;
      long negativeEnergyCount = 0;
      double minEVL = 1e10, maxEVL = -1e10;
      double minEVR = 1e10, maxEVR = -1e10;
      int minL = 999999, maxL = -999999;
      int minR = 999999, maxR = -999999;

      for(int i=0; i < dataSize; i++)
      {

        if(okal==0) // first calibration
        {
         EVL=(localHdata.at(i).L*kal+c1_q_L);
         EVR=(localHdata.at(i).R*kar+c1_q_R);
        }else{      // next calibration as linear change from previous calibration
         EVL=(localHdata.at(i).L*(i*kl+(siz-i-1.0)*okl)+((i*c1_q_L+(siz-i-1.0)*obl))/siz);
         EVR=(localHdata.at(i).R*(i*kr+(siz-i-1.0)*okr)+((i*c1_q_R+(siz-i-1.0)*obr))/siz);
        }

        if(m_filterNegativeEnergy && (EVL < 0.0 || EVR < 0.0)) {
            negativeEnergyCount++;
            continue;  // 跳过负能量值，避免无效计算
        }

        if(i == 0 || EVL < minEVL) minEVL = EVL;
        if(i == 0 || EVL > maxEVL) maxEVL = EVL;
        if(i == 0 || EVR < minEVR) minEVR = EVR;
        if(i == 0 || EVR > maxEVR) maxEVR = EVR;

        int L= (EVL-511.0)*k511+m_hist2d511->getColumns()/2.0;
        int R= (EVR-511.0)*k511+m_hist2d511->getColumns()/2.0;
        
        if(i == 0 || L < minL) minL = L;
        if(i == 0 || L > maxL) maxL = L;
        if(i == 0 || R < minR) minR = R;
        if(i == 0 || R > maxR) maxR = R;
        
        if(m_hist2d511->add(L,R)) {
            addCount511++;
        } else {
            addFail511++;
        }
        
        L=EVL*kAll;
        R=EVR*kAll;
        if(m_hist2dAll->add(L,R)) {
            addCountAll++;
        } else {
            addFailAll++;
        }
      }
      
      emit sendstatus(QString("[histproducer] Energy range: EVL=[%1, %2] keV, EVR=[%3, %4] keV")
          .arg(minEVL, 0, 'f', 2)
          .arg(maxEVL, 0, 'f', 2)
          .arg(minEVR, 0, 'f', 2)
          .arg(maxEVR, 0, 'f', 2));
      if(m_filterNegativeEnergy && negativeEnergyCount > 0) {
          double negativePercent = 100.0 * negativeEnergyCount / hdata.size();
          emit sendstatus(QString("[histproducer] Filtered %1 negative energy events (%.2f%% of total)")
              .arg(negativeEnergyCount)
              .arg(negativePercent, 0, 'f', 2));
      }
      emit sendstatus(QString("[histproducer] Hist2d511 bin range: L=[%1, %2], R=[%3, %4], added=%5, failed=%6")
          .arg(minL).arg(maxL).arg(minR).arg(maxR).arg(addCount511).arg(addFail511));
      emit sendstatus(QString("[histproducer] Hist2dAll: added=%1, failed=%2")
          .arg(addCountAll).arg(addFailAll));
      double fwhm=m_hist2d511->FWHM()*m_hist2d511->getResolution();
      emit sendFWHM(fwhm);
      
      emit sendstatus(QString("[histproducer] Hist2d511 final: counts=%1, inmax=%2, FWHM=%3 keV")
          .arg(m_hist2d511->getCounts(), 0, 'f', 0)
          .arg(m_hist2d511->getInMax())
          .arg(fwhm, 0, 'f', 2));
      emit sendstatus(QString("[histproducer] Hist2dAll final: counts=%1, inmax=%2, columns=%3")
          .arg(m_hist2dAll->getCounts(), 0, 'f', 0)
          .arg(m_hist2dAll->getInMax())
          .arg(m_hist2dAll->getColumns()));
      
      QString status;
      temperature t;
     // status.sprintf("%lf %.2lf %.2lf %.2lf %.2lf %.2lf %.2lf %.2lf %lf %lf %i %.2E",fwhm,t.getTemp(0),t.getTemp(1),t.getTemp(2),t.getTemp(3),t.getTemp(4),t.getTemp(5),t.getTemp(6),m_hist2d511->getInMax(),m_hist2d511->getCounts());
      status=QString::number(fwhm)+" ";
      for(int j=0;j<7;j++)
          status+=(QString::number(t.getTemp(j))+" ");
      status+=(QString::number(m_hist2d511->getInMax())+" ");
      status+=QString::number(m_hist2d511->getCounts());
      emit sendstatus(status);
      
      emit sendstatus("[histproducer] Emitting sendhist2d511 and sendhist2dAll signals...");
      emit sendhist2d511(m_hist2d511);
      emit sendhist2dAll(m_hist2dAll);
      emit sendInMax(m_hist2d511->getInMax());
      emit send511counts(m_hist2d511->getCounts());
      emit sendstatus("[histproducer] Data processing completed, waiting for next batch...");
      doit=false;
     }else sotoSleep::msleep(100);
    }
    emit sendstatus("[histproducer] dohistogram: Thread exiting");
    emit workFinished();
}

void histproducer::setCalib1(double L_k, double L_q, double R_k, double R_q)
{

    bool isFirstCalibration = (std::fabs(c1_k_L) < 1e-10 && std::fabs(c1_k_R) < 1e-10);
    
    if(isFirstCalibration) {
        m_emptyHistogramSent = false;
    }
    
    if (!isFirstCalibration) {
        okal = c1_k_L;
        okar = c1_k_R;
        obl = c1_q_L;
        obr = c1_q_R;
        
        emit sendstatus(QString("[histproducer] setCalib1: Updating calibration (not first) - saving old params: okal=%1, okar=%2, obl=%3, obr=%4")
            .arg(okal, 0, 'f', 6)
            .arg(okar, 0, 'f', 6)
            .arg(obl, 0, 'f', 2)
            .arg(obr, 0, 'f', 2));
    } else {
        emit sendstatus("[histproducer] setCalib1: First calibration - using simple formula (okal=0)");
    }
    
    // 更新新校准参数
    c1_k_L = L_k;
    c1_k_R = R_k;
    c1_q_L = L_q;
    c1_q_R = R_q;
    
    qDebug()<<"hisproducer Calib1 L,R"<<L_k<<L_q<<R_k<<R_q;
    
    emit sendstatus(QString("[histproducer] setCalib1: Set new calibration params - L_k=%1, L_q=%2, R_k=%3, R_q=%4")
        .arg(L_k, 0, 'f', 6)
        .arg(L_q, 0, 'f', 2)
        .arg(R_k, 0, 'f', 6)
        .arg(R_q, 0, 'f', 2));
}

void histproducer::setFilterNegativeEnergy(bool enabled)
{
    m_filterNegativeEnergy = enabled;
    settings.setValue("filterNegativeEnergy", enabled);
    emit sendstatus(QString("[histproducer] setFilterNegativeEnergy: %1")
        .arg(enabled ? "enabled (negative energy values will be filtered)" : "disabled (all energy values will be processed)"));
}

