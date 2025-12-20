#ifndef HIST1DPLOT_H
#define HIST1DPLOT_H

#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QMenuBar>
#include <QSpinBox>
#include <qwt_plot.h>
#include <qwt_plot_curve.h>
#include <qwt_plot_grid.h>
#include <qwt_scale_engine.h>
#include <qwt_plot_zoomer.h>
#include <qwt_plot_picker.h>
#include <qwt_plot_zoneitem.h>
#include <qwt_plot_marker.h>
#include <QSettings>
#include <QDateTime>
#include "roieditor.h"

Q_DECLARE_METATYPE(QVector<double>)

// 峰值信息结构体
struct PeakInfo {
    int channel;        // 峰值道数
    double energy;      // 峰值能量（keV，如果已校准）
    double height;      // 峰值高度（计数）
    double fwhm;        // 半高宽（FWHM）
    int leftEdge;       // 左边界道数
    int rightEdge;      // 右边界道数
    bool valid;         // 是否有效
};

// 前向声明
class Hist1dplot;

// 自定义 Picker 类，用于显示峰值信息
class PeakPicker : public QwtPlotPicker
{
    Q_OBJECT
public:
    PeakPicker(int xAxis, int yAxis, QWidget *canvas, Hist1dplot *plot);
    QwtText trackerText(const QPoint &pos) const override;
    
private:
    Hist1dplot *m_plot;  // 指向 Hist1dplot 的指针，用于访问峰值信息
};

class Hist1dplot : public QWidget
{
    Q_OBJECT
public:
    explicit Hist1dplot(QWidget *parent = 0);
    ~Hist1dplot();
signals:
    void doReset(int iD);
    void logMessage(const QString& message);
    void doubleClicked();
    void calibrationChanged(double c_k, double c_q, double v_k, double v_q);  // 发送校准参数变化信号（c_k/c_q用于通道→能量，v_k/v_q用于原始值→能量）
public slots:
    void showData(QVector<double>*data);
    void calibrate();
    void rescalibrate();
    void setScaleType(int value){scaletype=value;}
    void setCalib(double nc_k, double nc_q, double nv_k, double nv_q);
    void setToChannels();
    void setToValues();
    void setTokEv();
    void showZones();
    void showPeak1(double LLD,double ULD);
    void showPeak2(double LLD,double ULD);
    void setFull();
    void setName(QString value);
    void setId(int value);
    void reset();
    void setLLD(int value){m_LLD=value;}
    
    // 用于 PeakPicker 访问峰值信息的函数
    PeakInfo* findPeakAtX(double xValue);  // 根据X坐标查找对应的峰值
    double getC_k() const { return c_k; }
    double getC_q() const { return c_q; }
    int getM_im511() const { return m_im511; }
    int getM_im1274() const { return m_im1274; }
    QVector<QPointF> getPoints() const { return points; }
protected:
    void mouseDoubleClickEvent(QMouseEvent *event) override;  // 双击事件处理
private slots:
    void onPickerMoved(const QPointF& pos);  // 鼠标移动时显示峰值信息
    void save(QString filename);
    void save();
    void sendReset();
    void setBufferTime(double value){buffertime=value;}
    void switchLogLin();
    void setP1max();
    void setTmax();
    void setBoff(bool value);
    void setTm(int value);
    void lcalib();
    void scalib();

private:
    QwtPlot *plot;
    QwtPlotCurve *curve;
    QwtPlotGrid *grid;
    QVector<QPointF> points;
    QVBoxLayout *vlayout;
    QwtPlotZoomer *d_zoomer;
    PeakPicker *d_picker;
    QwtPlotZoneItem *peak1;
    QwtPlotZoneItem *peak2;
    QBrush brush_run;
    QBrush brush_finish;
    QSpinBox *sbTM;
    QLabel *info;
    int tm;
    QMenuBar *menubar;
    QAction *boff;
    QAction *LogLin;
    bool BkgOff;
    bool firstZoom;
    double c_k,c_q; //calibration constants y=kx+q bins to keV
    double v_k,v_q;
    int scaletype;
    QSettings settings;
    bool saving;
    double N;
    double oldN;
    int m_LLD;
    QDateTime starttime;

    QDateTime finishtime;
    int iD;
    double buffertime;
    double livetime;
    double realtime;
    double Nmax;
    ROIeditor *d_editor;
    bool LogOn;
    double peak1LLD;
    double peak1ULD;
    double peak2LLD;
    double peak2ULD;
    double p1counts;
    double p2counts;
    double p1max;
    qint32 tmax; // time in Sec for saving
    bool tsaved;
    QString m_name;
    QVector<double> m_lastData;  // 保存最后一次显示的数据，用于校准后重新处理
    
    // 峰值检测相关成员变量
    QVector<PeakInfo> m_currentPeaks;      // 当前检测到的峰值
    QVector<PeakInfo> m_lastPeaks;         // 上一次的峰值（用于稳定性判断）
    int m_peakDetectionCount;               // 峰值检测计数（用于控制打印频率）
    bool m_peaksStable;                     // 峰值是否稳定
    int m_stableCount;                      // 稳定计数（连续稳定的次数）
    
    // 峰值检测辅助函数
    QVector<PeakInfo> detectPeaks(const QVector<double>& data);
    bool arePeaksStable(const QVector<PeakInfo>& current, const QVector<PeakInfo>& last);
    
    // 峰值信息显示相关
    QwtPlotMarker *d_peakMarker;  // 用于显示峰值信息的标记
    int m_im511;                   // 511keV峰值的道数索引
    int m_im1274;                  // 1274keV峰值的道数索引
    bool m_peakMarkerVisible;      // 标记是否可见
    
    // 峰值信息显示辅助函数
    void showPeakInfo(double xValue);      // 显示峰值信息
    void hidePeakInfo();                   // 隐藏峰值信息
    friend class PeakPicker;               // 允许 PeakPicker 访问私有成员
};

#endif // HIST1DPLOT_H
