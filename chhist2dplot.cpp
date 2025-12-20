#include "chhist2dplot.h"
#include "qpen.h"
#include <qwt_color_map.h>
#include <qwt_plot_spectrogram.h>
#include <qwt_plot_layout.h>

#include <qwt_scale_widget.h>
#include <qwt_scale_engine.h>
#include <qwt_plot_magnifier.h>
#include <qwt_plot_panner.h>
#include <qwt_plot_renderer.h>
#include <qwt_plot_grid.h>
#include <qwt_plot_canvas.h>
#include <qfiledialog.h>
#include <qimagewriter.h>

class ChColorMap: public QwtLinearColorMap
{
public:
    ChColorMap():
        QwtLinearColorMap(Qt::white, Qt::darkRed)
    {
        addColorStop(0.1, Qt::darkBlue);
        addColorStop(0.2, Qt::darkMagenta);
        addColorStop(0.4, Qt::cyan);
        addColorStop(0.5, Qt::green);
        addColorStop(0.6, Qt::yellow);
        addColorStop(0.8, Qt::red);

    }

    QRgb rgb(const QwtInterval &interval, double value) const
        {
            return QwtLinearColorMap::rgb(QwtInterval(std::log(interval.minValue()),
                                                      std::log(interval.maxValue())),
                                          std::log(value));
        }
};


chhist2dPlot::chhist2dPlot(QWidget *parent) :
    QwtPlot(parent)
{
    setAxisTitle(QwtPlot::xBottom, QStringLiteral("时间 [微秒]"));
    setAxisTitle(QwtPlot::yLeft, QStringLiteral("能量"));
    QwtPlotGrid *grid = new QwtPlotGrid();
    grid->setMajorPen(QPen(Qt::gray));
    grid->setMinorPen(QPen(Qt::gray, 0,Qt::DotLine));
    grid->enableYMin(true);
    grid->enableXMin(true);
    grid->attach(this);
    for ( int axis = 0; axis < QwtPlot::axisCnt; axis++ )
        axisWidget( axis )->setMargin( 0 );
    plotLayout()->setAlignCanvasToScales( true );
    d_spectrogram = new QwtPlotSpectrogram();
    d_spectrogram->setRenderThreadCount(0);
    d_spectrogram->setColorMap(new ChColorMap());
    mydata = new ChRasterData();
    d_spectrogram->setData(mydata);
    d_spectrogram->attach(this);
    setAxisScaleEngine(QwtPlot::yRight, new QwtLogScaleEngine());
    enableAxis(QwtPlot::yRight,false);
    axisScaleEngine(QwtPlot::xBottom)->setAttribute(QwtScaleEngine::Floating,true);
    axisScaleEngine(QwtPlot::yLeft)->setAttribute(QwtScaleEngine::Floating,true);
    zInterval = d_spectrogram->data()->interval( Qt::ZAxis );

    d_zoomer = new Zoomer( QwtPlot::xBottom, QwtPlot::yLeft,this->canvas());
    d_zoomer->setRubberBand(QwtPicker::RectRubberBand);
    d_zoomer->setRubberBandPen(QColor(Qt::darkGreen));
    d_zoomer->setTrackerMode(QwtPicker::ActiveOnly);
    d_zoomer->setTrackerPen(QColor(Qt::darkGreen));
    d_panner = new QwtPlotPanner(this->canvas());
    d_panner->setMouseButton(Qt::MiddleButton);
    QColor s3(Qt::black);
    s3.setAlpha(50);
    d_baseline = new QwtPlotZoneItem();
    d_baseline->setPen(s3);
    d_baseline->setBrush(s3);
    d_baseline->setOrientation(Qt::Horizontal);
    d_baseline->setInterval(0.0,10.0);
    d_baseline->attach(this);
    firstzoom=true;
     plotLayout()->setAlignCanvasToScales(true);
     connect(axisWidget(QwtPlot::yLeft),SIGNAL(scaleDivChanged()), this, SLOT(syncScales()));

}

void chhist2dPlot::setId(int value)
{
    iD=value;
    d_baseline->setInterval(settings.value("Bmin"+QString::number(iD),0).toDouble(),settings.value("Bmax"+QString::number(iD),10).toDouble());
}

void chhist2dPlot::showData(chhist2d *hist)
{
    mydata->setValues(hist);
   // mydata->setResampleMode(QwtMatrixRasterData::BilinearInterpolation);
    zInterval = d_spectrogram->data()->interval( Qt::ZAxis );
    if(firstzoom){d_zoomer->setZoomBase();firstzoom=false;}
    d_spectrogram->plot()->replot();
    emit dataOK();

}

void chhist2dPlot::syncScales()
{
    //setAxisScaleDiv(QwtPlot::yRight, *axisScaleDiv(QwtPlot::yLeft) );
}

void chhist2dPlot::moveBaseline(double min, double max)
{
    d_baseline->setInterval(min,max);
}

void chhist2dPlot::resetZoom()
{
    setAxisAutoScale(QwtPlot::xBottom);
    setAxisAutoScale(QwtPlot::yLeft);
    replot();

    if (d_zoomer) {
        d_zoomer->zoom(0);
    }

    firstzoom = true;
}
