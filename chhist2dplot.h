#ifndef CHHIST2DPLOT_H
#define CHHIST2DPLOT_H
#include <qwt_plot.h>
#include <qwt_plot_spectrogram.h>
#include <qwt_matrix_raster_data.h>
#include <qwt_plot_zoomer.h>
#include <qwt_plot_picker.h>
#include <qwt_plot_panner.h>
#include <qwt_plot_zoneitem.h>
#include <qmath.h>
#include <qwt_interval.h>
#include <algorithm>
#include <QSettings>
#include "chhist2d.h"
#include "qwt_interval.h"
class Zoomer: public QwtPlotZoomer
{
public:
    Zoomer(int xAxis, int yAxis, QWidget *canvas):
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

class ChRasterData: public QwtMatrixRasterData
{
public:

    void setValues(chhist2d *hist2d){
        double maxV=1.0;
        vdata.clear();
        for(int i=0;i<hist2d->getYsize();i++)
            for(int j=0;j<hist2d->getXsize();j++)
            {if(*hist2d->getValue(j,i)>maxV)maxV=*hist2d->getValue(j,i);
                vdata+=(*hist2d->getValue(j,i)+1.0);
            }
        setValueMatrix(vdata,hist2d->getXsize());
        setInterval(Qt::XAxis,QwtInterval(0,hist2d->getXsize()*hist2d->getXResolution(),QwtInterval::ExcludeMaximum));
        setInterval(Qt::YAxis,QwtInterval(hist2d->getYOffset(),hist2d->getYOffset()+hist2d->getYsize()*hist2d->getYResolution(),QwtInterval::ExcludeMaximum));
        setInterval(Qt::ZAxis,QwtInterval(1.0,maxV));
    }
private:
    QVector<double>vdata;
};

class chhist2dPlot : public QwtPlot
{
    Q_OBJECT
public:
    explicit chhist2dPlot(QWidget *parent = 0);
    void setId(int value);
signals:
    void dataOK();
public slots:
    void showData(chhist2d *hist);
    void syncScales();
    void moveBaseline(double min,double max);
    // 重置缩放到初始范围，避免切换显示模式后保留旧的缩放状态
    void resetZoom();
private:
    QwtPlotSpectrogram *d_spectrogram;
    ChRasterData *mydata;
    QwtPlotZoomer *d_zoomer;
    QwtPlotPicker *d_picker;
    QwtPlotPanner *d_panner;
    QwtInterval zInterval;
    QwtPlotZoneItem *d_baseline;
    bool firstzoom;
    int iD;
    QSettings settings;
};

#endif // CHHIST2DPLOT_H
