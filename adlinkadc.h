#ifndef ADLINKADC_H
#define ADLINKADC_H

#include <QObject>
#include <QMutex>
//WD-dask hack
#ifdef _WIN32
#define BOOLEAN char
#include <BaseTsd.h>
#elif __linux__
#define BOOLEAN int
#else
#error: unknown OS
#endif
#define BOOL int
#undef TRUE
#undef FALSE
// end of wd-dask hack
#define USHORT U16
#ifdef X64
#include <wd-Dask64.h>
#else
#include <wd-Dask.h>
#endif
#ifdef NoError
#undef NoError
#endif
#include <QTimer>
#include <QSettings>
#include <QVector>
#include "chhist2d.h"
#include "histogram1d.h"
#include <QMetaType>

// 形态类型（预留扩展）
enum ShapeType { ShapeUnknown=0, ShapeTrapezoid=1, ShapeOther=100 };

// 波形形态关键指标
struct ShapeMetrics {
    int startIdx=0, endIdx=0;
    double riseSlope=0, fallSlope=0;
    int riseLen=0, flatLen=0, fallLen=0;
    double flatMean=0, flatStd=0;
    double peak=0, baseline=0, snr=0;
};
Q_DECLARE_METATYPE(ShapeMetrics)

class AdlinkADC : public QObject
{
    Q_OBJECT
public:
    AdlinkADC(QObject *parent = 0);
    ~AdlinkADC();
    /**
     * @brief stopthread set clearop to correctly stop thread
     */

    void stopthread(){clear_op=true;}
    int getL(){return (L/2.0)*sampintrv;}
    int getM(){return (M/2.0)*sampintrv;}
    int getK(){return (K/2.0)*sampintrv;}
    int getK2(){return K2/2;}
    int getFilt(){return filt;}
    void setStop(bool ok){stop=ok;}
    bool getStop(){return stop;}

signals:
    void energyLR(double L, double R);
    void histLeft(double y, double x);
    void histRight(double y, double x);
    void counts(int n);
    void sopimp(int n);
    void allcounts(double n);
    void filtered(int n);
    void sendstatus(QString text);
    void workFinished();
    void sendHistL(chhist2d *hLeft);
    void sendHistR(chhist2d *hRight);
    void leftCount(int LC);
    void rightCount(int RC);
    void coincCount(int CC);
    void energyLeft(double maxL);
    void energyRight(double maxR);
    void leftHist(QVector<double>*);
    void rightHist(QVector<double>*);
    void leftBHist(QVector<double>*);
    void rightBHist(QVector<double>*);
    void DTHist(QVector<double>*);
    void setPeakZonesL(double P1LLD,double P1ULD,double P2LLD, double P2ULD);
    void setPeakZonesR(double P1LLD,double P1ULD,double P2LLD, double P2ULD);
    void resetH1LR();
    void resetScopeZoom(); // 重置示波器左右图的缩放
    void sendCalib1(double k_L,double q_L,double k_R,double q_R);
    void sendBufferTime(double value);
    void logMessage(QString msg);
    void shapeDetected(int channel, int shapeType, ShapeMetrics m); // 波形形态判定结果
    //  void coinctime(int n);
public slots:
    void doFilter();
    void setK(U16 nK);
    void setL(U16 nL);
    void setM(U16 nM);
    void setEML(double em);
    void setEMR(double em);
    void setGainL(double g);
    void setGainR(double g);
    void setLLD(int nLLD){LLD=nLLD;}  // pulse energy discriminator Low limit, and Upper Limit
    void setLLDpur(int nLLD){LLDpur=nLLD;}  // pulse energy discriminator Low limit, and Upper Limit
    void setLLDright(int nLLDright){LLDright=nLLDright;}
    void setLLDleft(int nLLDleft){LLDleft=nLLDleft;}
    void setULD(int nULD){ULD=nULD;}
    void setFilt(int nfilt){filt=nfilt;}
    void settULD(int ntULD){tULD=ntULD;} // timing triger discrimination Upper limit and Low limit
    void settLLD(int ntLLD){tLLD=ntLLD;}
    void setR_BLR(double value){rBLR=value;}
    void setL_BLR(double value){lBLR=value;}
    void setClearOp(BOOLEAN status);
    void restetCount();
    void clearhistL();
    void clearhistR();
    void correctT(int value);
    void hgain(int value);
    void hoffset(int value);
    void setCoincTime(int value){coincTime=value;}
    void setInputDisplay(int value);
    void ScopeOn(bool value);
    void setOptimizeMode(bool enabled);  // 设置优化模式
    void setUseFixedFlatWidth(bool useFixed);  // 设置是否使用固定平顶宽度
    int initADC(); // init ADC and return 0 if ok or errorcode
    void setcalib1L(double k,double q);
    void setcalib1R(double k,double q);
    void switchbuffers();
    void myReset(int id);

private:
    void trapfilter(U16 *);
    void baseline(U16 *);
    int card;
    double lBLR;
    double rBLR;
    U32 readcount;
    U32 sampintrv; // samplingrate = 60M/sampintrv
    U16 *buffer1;
    U16 *buffer2;
    I16 V(U16 *data, int index);
    I16 iV(U16 *data, int index);
    U16 Id;
    bool isconfigured;
    U16 *ActBuffer;
    int CurrIndx;
    int saveIndex;
    BOOLEAN clear_op;
    U32 count, startPos;
    U32 cpimp;
    int corr;
    int InputDisplay;
    int ADCMODE;
    F64 baselineL;
    F64 baselineR;
    // trapesoidal filter parameters L -left, R - right channels, K,L,M are same for both
    U16 K;
    U16 L;
    U16 M;
    U16 K2;
    F64 EM_L;
    F64 EM_R;
    F64 gainL;
    F64 gainR;
    F64 agL; // auto gain correction
    F64 agR;
    F64 asL;
    F64 asR;
    I32 oldACC1;
    F64 oldACC2;
    double pimp; // impulse counter after filter
    double opimp; // impulse counter before filter
    int LLD;  // pulse energy discriminator Low limit, and Upper Limit
    int LLDpur;  // pile up rejector discriminator Low limit
    int LLDright; // pulse energy discriminator Low limit, and Upper Limit for left detektor
    int LLDleft; // pulse energy discriminator Low limit, and Upper Limit for left detektor
    int ULD;
    int tULD; // timing triger discrimination Upper limit and Low limit
    int tLLD;
    int filt;
    double buffertime;
    QMutex histmutex;
    chhist2d *hLeft;
    chhist2d *hRight;
    int PW; //pulse width
    int BW; //buffer width > PW
    qint64 *hR;  // trapesoid arrays
    qint64 *hL;
    double *thL; // timing arrays
    double *thR;
    double dtime;
    int cnt;
    int hg;
    int ho;
    int coincTime;
    int cbuffsize;
    QSettings settings;
    double TempAL; // Temperature correction coeficients from parabolic approximation
    double TempBL;
    double TempAR; // Temperature correction coeficients from parabolic approximation
    double TempBR;

    double Bmin0; //baseline intervals
    double Bmin1;
    double Bmax0;
    double Bmax1;

    bool TempCorr;
    bool bScopeOn;
    int maxPulsesInBuffer;
    bool stop;
    Histogram1d H1L;
    Histogram1d H1R;
    Histogram1d B1L; // baseline histograms to correct shape filter time constant
    Histogram1d B1R;
    Histogram1d DT;
    bool fLok;
    bool fRok;
    bool LcalibOK;
    bool RcalibOK;
    double L_v_k;
    double L_v_q;
    double R_v_k;
    double R_v_q;
    int Bcounts;

    // 存储原始输入脉冲数据用于参数估算
    QVector<double> lastInputPulseL;  // 左通道最近一次原始脉冲
    QVector<double> lastInputPulseR;  // 右通道最近一次原始脉冲
    bool hasInputPulseData;  // 是否有可用的原始脉冲数据
    bool optimizeModeEnabled;  // 优化模式是否启用
    bool useFixedFlatWidth;  // 是否使用固定平顶宽度（1.1μs），默认true

    // 从原始脉冲估算梯形滤波参数
    struct EstimatedParams {
        int K;
        int M;
        double TauL;
        double TauR;
        double GainL;
        double GainR;
    };
    EstimatedParams estimateTrapezoidParams(const QVector<double>& inputPulse, int channel);

    // 使用估算参数计算梯形波形
    QVector<double> calculateTrapezoid(const QVector<double>& inputPulse,
                                       const EstimatedParams& params, int channel);

    // 优化模式：是否已有可用的估算参数
    bool optimizedParamsValid{false};
    EstimatedParams optimizedParams;
    // 备份 UI 原始参数，便于停止优化后恢复
    struct UiParamsBackup {
        bool valid{false};
        int K{0};
        int M{0};
        int L{0};
        int PW{0};
        int BW{0};
        double EM_L{0};
        double EM_R{0};
        double gainL{0};
        double gainR{0};
    } uiBackup;

    // 应用/恢复参数
    void applyOptimizedParams(const EstimatedParams& params, int channel = -1);  // channel: 0=左通道, 1=右通道, -1=同时应用左右通道
    void restoreUiParams();
};

#endif // ADLINKADC_H
