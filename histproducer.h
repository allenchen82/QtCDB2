#ifndef HISTPRODUCER_H
#define HISTPRODUCER_H

#include <QObject>
#include <QDebug>
#include <QVector>
#include "histogram2d.h"
#include "cdbhistogram2d.h"
#include "cbuffer.h"



class histproducer : public QObject
{
    Q_OBJECT
public:
    explicit histproducer(QObject *parent = 0);
    ~histproducer();
    void stopthread(){clear_op=true;}
    void initAll();
signals:
    void sendhist2d511(Histogram2D *m_hist2d511);
    void sendhist2dAll(Histogram2D *m_hist2dAll);
    void workFinished();
    void sendstatus(QString text);
    void sendFWHM(double fwhm);
    void sendInMax(long N);
    void send511counts(double C);

public slots:
    void processdata(QVector <Energy> data, Energy min, Energy max);
    void dohistogram();
    void setClearOp(bool op){clear_op=op;}
    void setCalib1(double L_k,double L_q,double R_k, double R_q);
    void setFilterNegativeEnergy(bool enabled);  // 设置是否过滤负能量值
    bool isFilterNegativeEnergyEnabled() const { return m_filterNegativeEnergy; }
private:
    CDBhistogram2D *m_hist2d511;
    Histogram2D *m_hist2dAll;
    QVector <Energy> hdata;
    bool doit;
    bool clear_op;
    QSettings settings;
    double okar,okal,obl,obr;
    double c1_k_L;
    double c1_k_R;
    double c1_q_L;
    double c1_q_R;
    bool m_filterNegativeEnergy;  // 是否过滤负能量值
    bool m_emptyHistogramSent;    // 是否已发送过空直方图（用于避免频繁发送导致UI卡顿）
};

#endif // HISTPRODUCER_H
