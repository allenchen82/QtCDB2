#ifndef HIST2DPLOT_H
#define HIST2DPLOT_H
#include <qwt_plot.h>
#include <qwt_plot_spectrogram.h>
#include <qwt_matrix_raster_data.h>
#include <qwt_plot_zoomer.h>
#include <qwt_plot_picker.h>
#include <qwt_plot_panner.h>
#include <qwt_plot_rescaler.h>
#include <qwt_plot_zoomer.h>
#include <qwt_plot_canvas.h>
#include <qwt_interval.h>
#include <qmath.h>
#include <algorithm>
#include <cmath>
#include <QComboBox>
#include <qwt_color_map.h>
#include <QDebug>
#include <QTimer>
#include <QTime>
#include "histogram2d.h"
class cZoomer: public QwtPlotZoomer
{
public:
    cZoomer(int xAxis, int yAxis, QwtPlotCanvas *canvas):
        QwtPlotZoomer(xAxis, yAxis, canvas)
    {
        setTrackerMode(QwtPicker::AlwaysOff);
        setRubberBand(QwtPicker::NoRubberBand);

        // RightButton: zoom out by 1
        // Ctrl+RightButton: zoom out to full size

        setMousePattern(QwtEventPattern::MouseSelect2,
            Qt::RightButton, Qt::ControlModifier);
        setMousePattern(QwtEventPattern::MouseSelect3,
            Qt::RightButton);
    }
};



class RasterData: public QwtMatrixRasterData
{
public:
    QVector<double> values;
    QString debugName;  // 用于日志标识
    
    void setValues(Histogram2D *hist2d){
        qDebug() << "[RasterData" << debugName << "] ===== setValues() ENTRY =====";
        
        if(!hist2d) {
            qDebug() << "[RasterData" << debugName << "] ERROR: hist2d is null!";
            return;
        }
        
        // ===== 跟踪日志：记录输入参数 =====
        int columns = hist2d->getColumns();
        double shift = hist2d->getShift();
        double resolution = hist2d->getResolution();
        double counts = hist2d->getCounts();
        long inmax = hist2d->getInMax();
        
        qDebug() << "[RasterData" << debugName << "] Input params: columns=" << columns 
                 << " counts=" << counts << " inmax=" << inmax 
                 << " shift=" << shift << " resolution=" << resolution;
        
        // ===== 跟踪日志：检查坐标值有效性 =====
        bool coordError = false;
        if(!std::isfinite(shift)) {
            qDebug() << "[RasterData" << debugName << "] ERROR: shift is not finite! shift=" << shift;
            coordError = true;
        }
        if(!std::isfinite(resolution)) {
            qDebug() << "[RasterData" << debugName << "] ERROR: resolution is not finite! resolution=" << resolution;
            coordError = true;
        }
        if(resolution == 0.0) {
            qDebug() << "[RasterData" << debugName << "] ERROR: resolution is zero!";
            coordError = true;
        }
        if(columns <= 0) {
            qDebug() << "[RasterData" << debugName << "] ERROR: columns is invalid! columns=" << columns;
            coordError = true;
        }
        
        if(coordError) {
            qDebug() << "[RasterData" << debugName << "] ERROR: Invalid coordinates! Aborting setValues() to prevent crash.";
            return;
        }
        
        qDebug() << "[RasterData" << debugName << "] Clearing and reserving values vector...";
        values.clear();
        // 性能优化：预分配空间，减少内存重新分配
        int totalSize = columns * columns;
        values.reserve(totalSize);
        qDebug() << "[RasterData" << debugName << "] Reserved space for" << totalSize << "values";
        
        qDebug() << "[RasterData" << debugName << "] Starting data copy loop...";
        long nonZeroCount = 0;
        for(int i=0;i<columns;i++) {
            for(int j=0;j<columns;j++) {
                double val = *hist2d->getValue(i,j);
                values += val + 1.0;
                if(val > 0) nonZeroCount++;
            }
        }
        qDebug() << "[RasterData" << debugName << "] Data copy loop completed. values.size()=" << values.size() << " nonZeroCount=" << nonZeroCount;
        
        // 检查 values 是否为空
        double maxV = 1.0;
        double minV = 1.0;
        if(values.isEmpty()) {
            qDebug() << "[RasterData" << debugName << "] WARNING: values is empty! Using default values.";
        } else {
            qDebug() << "[RasterData" << debugName << "] Finding max/min elements...";
            maxV = *std::max_element(values.begin(),values.end());
            minV = *std::min_element(values.begin(),values.end());
            qDebug() << "[RasterData" << debugName << "] Found: minV=" << minV << " maxV=" << maxV;
            
            // 检查 maxV 和 minV 是否有效（防止未初始化内存值）
            if(!std::isfinite(maxV) || !std::isfinite(minV) || maxV < minV) {
                qDebug() << "[RasterData" << debugName << "] WARNING: Invalid maxV/minV (maxV=" << maxV << ", minV=" << minV << "), using defaults";
                maxV = 1.0;
                minV = 1.0;
            }
            
            // 确保 maxV >= 1.0（因为所有值都是 val+1.0，最小值应该是1.0）
            if(maxV < 1.0) {
                qDebug() << "[RasterData" << debugName << "] WARNING: maxV < 1.0, clamping to 1.0";
                maxV = 1.0;
            }
        }
        
        qDebug() << "[RasterData" << debugName << "] Setting value matrix...";
        setValueMatrix(values,columns);
        qDebug() << "[RasterData" << debugName << "] Value matrix set";
        
        // ===== 跟踪日志：计算并记录坐标区间 =====
        double xMin = shift;
        double xMax = shift + columns * resolution;
        double yMin = shift;
        double yMax = shift + columns * resolution;
        
        qDebug() << "[RasterData" << debugName << "] Calculated intervals: X=[" << xMin << "," << xMax 
                 << "] Y=[" << yMin << "," << yMax << "] Z=[1.0," << maxV << "]";
        
        // ===== 跟踪日志：检查坐标区间是否异常 =====
        if(!std::isfinite(xMin) || !std::isfinite(xMax) || !std::isfinite(yMin) || !std::isfinite(yMax)) {
            qDebug() << "[RasterData" << debugName << "] ERROR: Calculated intervals contain non-finite values! Aborting setInterval()";
            return;
        }
        if(xMax - xMin > 1e10 || yMax - yMin > 1e10) {
            qDebug() << "[RasterData" << debugName << "] WARNING: Calculated intervals are extremely large! X range=" << (xMax-xMin) << " Y range=" << (yMax-yMin);
        }
        
        qDebug() << "[RasterData" << debugName << "] Setting intervals...";
        setInterval(Qt::XAxis,QwtInterval(xMin, xMax, QwtInterval::ExcludeMaximum));
        qDebug() << "[RasterData" << debugName << "] X-axis interval set";
        setInterval(Qt::YAxis,QwtInterval(yMin, yMax, QwtInterval::ExcludeMaximum));
        qDebug() << "[RasterData" << debugName << "] Y-axis interval set";
        setInterval(Qt::ZAxis,QwtInterval(1.0,maxV));
        qDebug() << "[RasterData" << debugName << "] Z-axis interval set";
        
        qDebug() << "[RasterData" << debugName << "] ===== setValues() EXIT =====";
    }
};


class hist2dplot : public QwtPlot
{
    Q_OBJECT
public:
    explicit hist2dplot(QWidget *parent = 0);
    void setTitle(const QString &title) { m_title = title; }
    QString getTitle() const { return m_title; }
    
signals:
    void logMessage(QString message);
    
public slots:
    void showData(Histogram2D *hist);
    void setCM(int i);
    void saveData();
    void exportPlot();
private slots:
    void doDelayedUpdate();  // 延迟更新槽函数
private:
    void doActualUpdate(Histogram2D *hist);  // 执行实际更新的内部函数
    QwtPlotSpectrogram *d_spectrogram;
    RasterData *mydata;
    QwtPlotZoomer *d_zoomer;
    QwtPlotPicker *d_picker;
    QwtPlotPanner *d_panner;
    QwtInterval zInterval;
    QwtScaleWidget *rightAxis;
    QwtPlotRescaler *d_rescaler;
    bool firstzoom;
    int cm;
    QComboBox *cmcb;
    QString m_title;
    
    // 数据变化检测和更新频率限制相关成员
    long m_lastCounts;        // 上次更新的counts值
    long m_lastInMax;         // 上次更新的inmax值
    QTimer *m_updateTimer;    // 用于更新频率限制的定时器
    Histogram2D *m_pendingHist;  // 待更新的直方图指针
    QTime m_lastUpdateTime;   // 上次更新的时间
    static const int UPDATE_INTERVAL_MS = 250;  // 更新间隔（毫秒），最多每250ms更新一次
};

#endif // HIST2DPLOT_H
