#include "hist2dplot.h"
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
#include <qwt_scale_engine.h>
#include <QPen>

class ColorMap_MultiColor: public QwtLinearColorMap
{
public:
  ColorMap_MultiColor():
  QwtLinearColorMap(Qt::darkCyan, Qt::white)
  {
    addColorStop(0.25, Qt::cyan);
    addColorStop(0.5, Qt::yellow);
    addColorStop(0.75, Qt::red);
  }
  QRgb rgb(const QwtInterval &interval, double value) const
      {
          return QwtLinearColorMap::rgb(QwtInterval(std::log(interval.minValue()),
                                                    std::log(interval.maxValue())),
                                        std::log(value));
      }

};

class ColorMap_WhiteHot: public QwtLinearColorMap
{
public:
  ColorMap_WhiteHot():
  QwtLinearColorMap(Qt::black, Qt::white)
  {
  }
  QRgb rgb(const QwtInterval &interval, double value) const
      {
          return QwtLinearColorMap::rgb(QwtInterval(std::log(interval.minValue()),
                                                    std::log(interval.maxValue())),
                                        std::log(value));
      }

};
class ColorMap_BlackHot: public QwtLinearColorMap
{
public:
  ColorMap_BlackHot():
  QwtLinearColorMap(Qt::white, Qt::black)
  {
  }
  QRgb rgb(const QwtInterval &interval, double value) const
      {
          return QwtLinearColorMap::rgb(QwtInterval(std::log(interval.minValue()),
                                                    std::log(interval.maxValue())),
                                        std::log(value));
      }

};
class ColorMap_Incandescent: public QwtLinearColorMap
{
public:
  ColorMap_Incandescent():
    QwtLinearColorMap(Qt::black, Qt::white)
  {
    addColorStop(0.5, Qt::darkRed);
  }
  QRgb rgb(const QwtInterval &interval, double value) const
      {
          return QwtLinearColorMap::rgb(QwtInterval(std::log(interval.minValue()),
                                                    std::log(interval.maxValue())),
                                        std::log(value));
      }

};

class ColorMap_Green: public QwtLinearColorMap
{
public:
  ColorMap_Green():
      QwtLinearColorMap(QColor(5,30,5), Qt::white)
  {
    addColorStop(0.5, Qt::darkGreen);
  }
  QRgb rgb(const QwtInterval &interval, double value) const
      {
          return QwtLinearColorMap::rgb(QwtInterval(std::log(interval.minValue()),
                                                    std::log(interval.maxValue())),
                                        std::log(value));
      }

};

class ColorMap: public QwtLinearColorMap
{
public:
    ColorMap():
        QwtLinearColorMap(Qt::white, Qt::darkRed)
    {
        addColorStop(0.001, Qt::darkMagenta);
        addColorStop(0.2, Qt::darkBlue);
        addColorStop(0.4, Qt::blue);
        addColorStop(0.6, Qt::green);
        addColorStop(0.8, Qt::yellow);
        addColorStop(0.9, Qt::red);

    }

    QRgb rgb(const QwtInterval &interval, double value) const
        {
            return QwtLinearColorMap::rgb(QwtInterval(std::log(interval.minValue()),
                                                      std::log(interval.maxValue())),
                                          std::log(value));
        }

};


hist2dplot::hist2dplot(QWidget *parent) :
    QwtPlot(parent)
{
    m_title = "";
    QwtPlotCanvas *canvas = new QwtPlotCanvas();
    setCanvas(canvas);
    QwtPlotGrid *grid = new QwtPlotGrid();
    grid->setPen(QPen(Qt::DotLine));
    grid->attach(this);
    QwtText R("Right E[keV]");
    R.setColor(Qt::blue);
    setAxisTitle(QwtPlot::xBottom,R);
    QwtText L("Left E[keV]");
    L.setColor(Qt::red);
    setAxisTitle(QwtPlot::yLeft,L);
    setAxisTitle(QwtPlot::yRight,"Counts");
    d_spectrogram = new QwtPlotSpectrogram();
    d_spectrogram->setRenderThreadCount(0);
    d_spectrogram->setColorMap(new ColorMap());
    mydata = new RasterData();
    mydata->debugName = m_title.isEmpty() ? "Unknown" : m_title;
    d_spectrogram->setData(mydata);
    d_spectrogram->attach(this);
    zInterval = d_spectrogram->data()->interval( Qt::ZAxis );
    rightAxis = axisWidget(QwtPlot::yRight);
    rightAxis->setColorBarEnabled(true);
    rightAxis->setColorBarWidth(20);
    rightAxis->setColorMap(zInterval, new ColorMap() );
    setAxisScaleEngine(QwtPlot::yRight, new QwtLogScaleEngine());
    setAxisScale(QwtPlot::yRight, zInterval.minValue(), zInterval.maxValue() );
    enableAxis(QwtPlot::yRight);
    d_zoomer = new cZoomer( QwtPlot::xBottom, QwtPlot::yLeft,canvas);
    d_zoomer->setRubberBand(QwtPicker::RectRubberBand);
    d_zoomer->setRubberBandPen(QColor(Qt::red));
    d_zoomer->setTrackerMode(QwtPicker::ActiveOnly);
    d_zoomer->setTrackerPen(QColor(Qt::red));
    d_panner = new QwtPlotPanner(this->canvas());
    d_panner->setMouseButton(Qt::MiddleButton);
    cmcb=new QComboBox(this);
    cmcb->addItem("Jet");
    cmcb->addItem("MultiColor");
    cmcb->addItem("WhiteHot");
    cmcb->addItem("BlackHot");
    cmcb->addItem("Incandescent");
    cmcb->addItem("Green");

    firstzoom=true;
    plotLayout()->setAlignCanvasToScales(true);

#if 0
    d_rescaler= new QwtPlotRescaler(canvas());
    d_rescaler->setExpandingDirection(QwtPlotRescaler::ExpandBoth);
    d_rescaler->aspectRatio(1);
    d_rescaler->setRescalePolicy(QwtPlotRescaler::Expanding);
    d_rescaler->setEnabled(true);
#endif
 connect(cmcb,SIGNAL(activated(int)),this,SLOT(setCM(int)));
 
    // 初始化数据变化检测和更新频率限制相关成员
    m_lastCounts = -1;
    m_lastInMax = -1;
    m_pendingHist = nullptr;
    m_updateTimer = new QTimer(this);
    m_updateTimer->setSingleShot(true);  // 单次触发
    m_updateTimer->setInterval(hist2dplot::UPDATE_INTERVAL_MS);
    connect(m_updateTimer, SIGNAL(timeout()), this, SLOT(doDelayedUpdate()));
    m_lastUpdateTime = QTime::currentTime();

}

void hist2dplot::showData(Histogram2D *hist)
{
    emit logMessage(QString("[hist2dplot-%1] ===== showData() ENTRY ===== hist=%2")
        .arg(m_title.isEmpty() ? "Unknown" : m_title)
        .arg((quintptr)hist, 0, 16));
    
    if(!hist) {
        emit logMessage(QString("[hist2dplot-%1] ERROR: hist is null!").arg(m_title.isEmpty() ? "Unknown" : m_title));
        return;
    }
    
    // ===== 跟踪日志：记录直方图基本信息 =====
    double shift = hist->getShift();
    double resolution = hist->getResolution();
    int columns = hist->getColumns();
    long currentCounts = (long)hist->getCounts();
    long currentInMax = hist->getInMax();
    
    emit logMessage(QString("[hist2dplot-%1] Histogram info: columns=%2, counts=%3, inmax=%4, shift=%5, resolution=%6")
        .arg(m_title.isEmpty() ? "Unknown" : m_title)
        .arg(columns)
        .arg(currentCounts)
        .arg(currentInMax)
        .arg(shift, 0, 'f', 6)
        .arg(resolution, 0, 'f', 6));
    
    bool hasInvalidCoords = false;
    if(!std::isfinite(shift)) {
        emit logMessage(QString("[hist2dplot-%1] ERROR: shift is not finite! shift=%2").arg(m_title.isEmpty() ? "Unknown" : m_title).arg(shift));
        hasInvalidCoords = true;
    }
    if(!std::isfinite(resolution)) {
        emit logMessage(QString("[hist2dplot-%1] ERROR: resolution is not finite! resolution=%2").arg(m_title.isEmpty() ? "Unknown" : m_title).arg(resolution));
        hasInvalidCoords = true;
    }
    if(resolution == 0.0) {
        emit logMessage(QString("[hist2dplot-%1] ERROR: resolution is zero!").arg(m_title.isEmpty() ? "Unknown" : m_title));
        hasInvalidCoords = true;
    }
    if(columns <= 0) {
        emit logMessage(QString("[hist2dplot-%1] ERROR: columns is invalid! columns=%2").arg(m_title.isEmpty() ? "Unknown" : m_title).arg(columns));
        hasInvalidCoords = true;
    }
    
    double xMin = shift;
    double xMax = shift + columns * resolution;
    double yMin = shift;
    double yMax = shift + columns * resolution;
    
    emit logMessage(QString("[hist2dplot-%1] Calculated coordinate intervals: X=[%2, %3], Y=[%4, %5]")
        .arg(m_title.isEmpty() ? "Unknown" : m_title)
        .arg(xMin, 0, 'f', 6)
        .arg(xMax, 0, 'f', 6)
        .arg(yMin, 0, 'f', 6)
        .arg(yMax, 0, 'f', 6));
    
    if(hasInvalidCoords) {
        emit logMessage(QString("[hist2dplot-%1] ERROR: Invalid coordinates detected! Aborting update to prevent crash.")
            .arg(m_title.isEmpty() ? "Unknown" : m_title));
        return;
    }
    
    
    // 如果数据没有变化，跳过更新（避免无效的UI更新）
    if(m_lastCounts == currentCounts && m_lastInMax == currentInMax) {
        // 性能优化：减少日志输出（只在调试时启用）
        // emit logMessage(QString("[hist2dplot-%1] Data unchanged (counts=%2, inmax=%3), skipping update to avoid UI blocking")
        //     .arg(m_title.isEmpty() ? "Unknown" : m_title)
        //     .arg(currentCounts)
        //     .arg(currentInMax));
        return;
    }
    

    QTime currentTime = QTime::currentTime();
    int elapsedMs = m_lastUpdateTime.msecsTo(currentTime);
    
    // 修复
    if(elapsedMs < 0) {
        elapsedMs = hist2dplot::UPDATE_INTERVAL_MS + 1;  // 强制立即更新
        // 性能优化：只在异常情况下输出日志（这是重要的错误信息）
        emit logMessage(QString("[hist2dplot-%1] Time wrap detected, forcing immediate update")
            .arg(m_title.isEmpty() ? "Unknown" : m_title));
    }
    
    if(elapsedMs < hist2dplot::UPDATE_INTERVAL_MS && m_lastCounts != -1) {
        // 保存待更新的直方图指针（总是保存最新的）
        m_pendingHist = hist;
        
        // 如果定时器还没启动，启动它
        if(!m_updateTimer->isActive()) {
            int remainingMs = hist2dplot::UPDATE_INTERVAL_MS - elapsedMs;
            // 确保 remainingMs 至少为 1ms（防止定时器启动失败）
            if(remainingMs < 1) {
                remainingMs = 1;
            }
            m_updateTimer->start(remainingMs);
            // 性能优化：减少日志输出（只在调试时启用）
            // emit logMessage(QString("[hist2dplot-%1] Update throttled: elapsed=%2ms, delaying %3ms to limit update frequency")
            //     .arg(m_title.isEmpty() ? "Unknown" : m_title)
            //     .arg(elapsedMs)
            //     .arg(remainingMs));
        } else {
            // 定时器已启动，只更新 pending 指针（这是合理的，因为我们只需要最终状态）
            // 性能优化：减少日志输出（只在调试时启用）
            // emit logMessage(QString("[hist2dplot-%1] Update already scheduled, updating pending histogram (counts=%2, inmax=%3)")
            //     .arg(m_title.isEmpty() ? "Unknown" : m_title)
            //     .arg(currentCounts)
            //     .arg(currentInMax));
        }
        return;
    }
    
    // 数据有变化且距离上次更新足够久，立即更新
    // 性能优化：减少日志输出（只在调试时启用）
    // emit logMessage(QString("[hist2dplot-%1] showData: hist=%2, columns=%3, counts=%4, inmax=%5, elapsed=%6ms")
    //     .arg(m_title.isEmpty() ? "Unknown" : m_title)
    //     .arg((quintptr)hist, 0, 16)
    //     .arg(hist->getColumns())
    //     .arg(currentCounts)
    //     .arg(currentInMax)
    //     .arg(elapsedMs));
    
    // 执行实际更新
    emit logMessage(QString("[hist2dplot-%1] Calling doActualUpdate()...").arg(m_title.isEmpty() ? "Unknown" : m_title));
    doActualUpdate(hist);
    emit logMessage(QString("[hist2dplot-%1] doActualUpdate() returned").arg(m_title.isEmpty() ? "Unknown" : m_title));
    
    // 更新记录
    m_lastCounts = currentCounts;
    m_lastInMax = currentInMax;
    m_lastUpdateTime = currentTime;
    m_pendingHist = nullptr;
    
    emit logMessage(QString("[hist2dplot-%1] ===== showData() EXIT =====").arg(m_title.isEmpty() ? "Unknown" : m_title));
}

void hist2dplot::doDelayedUpdate()
{
    // 延迟更新：处理待更新的直方图
    if(m_pendingHist) {
        // 性能优化：减少日志输出（只在调试时启用）
        // emit logMessage(QString("[hist2dplot-%1] Delayed update triggered, processing pending histogram")
        //     .arg(m_title.isEmpty() ? "Unknown" : m_title));
        doActualUpdate(m_pendingHist);
        
        // 更新记录
        m_lastCounts = (long)m_pendingHist->getCounts();
        m_lastInMax = m_pendingHist->getInMax();
        m_lastUpdateTime = QTime::currentTime();
        m_pendingHist = nullptr;
    }
}

void hist2dplot::doActualUpdate(Histogram2D *hist)
{
    emit logMessage(QString("[hist2dplot-%1] ===== doActualUpdate() ENTRY ===== hist=%2")
        .arg(m_title.isEmpty() ? "Unknown" : m_title)
        .arg((quintptr)hist, 0, 16));
    
    // 实际的更新逻辑（从原来的showData()中提取）
    if(!hist) {
        emit logMessage(QString("[hist2dplot-%1] ERROR: hist is null in doActualUpdate()!").arg(m_title.isEmpty() ? "Unknown" : m_title));
        return;
    }
    
    emit logMessage(QString("[hist2dplot-%1] Histogram details: columns=%2, counts=%3, inmax=%4, shift=%5, resolution=%6")
        .arg(m_title.isEmpty() ? "Unknown" : m_title)
        .arg(hist->getColumns())
        .arg(hist->getCounts(), 0, 'f', 0)
        .arg(hist->getInMax())
        .arg(hist->getShift(), 0, 'f', 6)
        .arg(hist->getResolution(), 0, 'f', 6));
    
    // 性能优化：减少日志输出（只在调试时启用）
    // if(hist->getCounts() == 0) {
    //     emit logMessage(QString("[hist2dplot-%1] WARNING: histogram has zero counts!").arg(m_title.isEmpty() ? "Unknown" : m_title));
    // }
    
    emit logMessage(QString("[hist2dplot-%1] Calling mydata->setValues()...").arg(m_title.isEmpty() ? "Unknown" : m_title));
    mydata->debugName = m_title.isEmpty() ? "Unknown" : m_title;
    mydata->setValues(hist);
    emit logMessage(QString("[hist2dplot-%1] mydata->setValues() returned").arg(m_title.isEmpty() ? "Unknown" : m_title));
    emit logMessage(QString("[hist2dplot-%1] Setting resample mode...").arg(m_title.isEmpty() ? "Unknown" : m_title));
    mydata->setResampleMode(QwtMatrixRasterData::BilinearInterpolation);
    
    emit logMessage(QString("[hist2dplot-%1] Getting Z-axis interval...").arg(m_title.isEmpty() ? "Unknown" : m_title));
    zInterval = d_spectrogram->data()->interval( Qt::ZAxis );
    
    emit logMessage(QString("[hist2dplot-%1] Z-axis interval: [%2, %3]")
        .arg(m_title.isEmpty() ? "Unknown" : m_title)
        .arg(zInterval.minValue(), 0, 'f', 2)
        .arg(zInterval.maxValue(), 0, 'f', 2));
    
    rightAxis->setColorBarEnabled(true);
    rightAxis->setColorBarWidth(10);
    
    // 性能优化：移除每次更新都调用 setCM(cm)，避免频繁创建 ColorMap 对象
    // ColorMap 应该只在用户手动切换时改变，而不是每次数据更新时
    // setCM(cm);  // 已移除：ColorMap 在用户切换时通过 setCM() 槽函数更新
    
   // rightAxis->setColorMap(zInterval, new ColorMap() );

   // d_rescaler->setReferenceAxis(QwtPlot::xBottom);
   // d_rescaler->setAspectRatio(QwtPlot::yLeft,1.0);
  //  d_rescaler->setAspectRatio(QwtPlot::yRight,0.0);
  //  d_rescaler->rescale();
#if 0
    d_rescaler->setExpandingDirection(QwtPlotRescaler::ExpandBoth);
    for ( int axis = 0; axis < QwtPlot::axisCnt; axis++ )

    setAxisAutoScale(QwtPlot::xBottom);
    setAxisAutoScale(QwtPlot::yLeft);
    d_spectrogram->plot()->updateAxes();
#endif
    emit logMessage(QString("[hist2dplot-%1] Setting axis scales...").arg(m_title.isEmpty() ? "Unknown" : m_title));
    setAxisScale(QwtPlot::yRight, zInterval.minValue(), zInterval.maxValue());
    setAxisAutoScale(QwtPlot::xBottom);
    setAxisAutoScale(QwtPlot::yLeft);
    axisScaleEngine(QwtPlot::xBottom)->setAttribute(QwtScaleEngine::Floating,true);
    axisScaleEngine(QwtPlot::yLeft)->setAttribute(QwtScaleEngine::Floating,true);
    if(firstzoom){d_zoomer->setZoomBase();firstzoom=false;}

    // ===== 跟踪日志：记录轴范围 =====
    double xMin = axisScaleDiv(QwtPlot::xBottom).lowerBound();
    double xMax = axisScaleDiv(QwtPlot::xBottom).upperBound();
    double yMin = axisScaleDiv(QwtPlot::yLeft).lowerBound();
    double yMax = axisScaleDiv(QwtPlot::yLeft).upperBound();
    
    emit logMessage(QString("[hist2dplot-%1] Axis ranges: X=[%2, %3], Y=[%4, %5], Z=[%6, %7]")
        .arg(m_title.isEmpty() ? "Unknown" : m_title)
        .arg(xMin, 0, 'f', 2)
        .arg(xMax, 0, 'f', 2)
        .arg(yMin, 0, 'f', 2)
        .arg(yMax, 0, 'f', 2)
        .arg(zInterval.minValue(), 0, 'f', 2)
        .arg(zInterval.maxValue(), 0, 'f', 2));

#if 0
    d_rescaler->rescale();
#else
    emit logMessage(QString("[hist2dplot-%1] Calling replot()...").arg(m_title.isEmpty() ? "Unknown" : m_title));
    replot();
    emit logMessage(QString("[hist2dplot-%1] replot() returned").arg(m_title.isEmpty() ? "Unknown" : m_title));
#endif
    
    emit logMessage(QString("[hist2dplot-%1] ===== doActualUpdate() EXIT =====").arg(m_title.isEmpty() ? "Unknown" : m_title));
}

void hist2dplot::setCM(int i)
{
    cm=i;

    switch(i)
    {
    case 0:d_spectrogram->setColorMap(new ColorMap());rightAxis->setColorMap(zInterval, new ColorMap());qDebug()<<"cmap 0";break;
    case 1:d_spectrogram->setColorMap(new ColorMap_MultiColor());rightAxis->setColorMap(zInterval, new ColorMap_MultiColor());qDebug()<<"cmap 1";break;
    case 2:d_spectrogram->setColorMap(new ColorMap_WhiteHot());rightAxis->setColorMap(zInterval, new ColorMap_WhiteHot());qDebug()<<"cmap 2";break;
    case 3:d_spectrogram->setColorMap(new ColorMap_BlackHot());rightAxis->setColorMap(zInterval, new ColorMap_BlackHot());qDebug()<<"cmap 3";break;
    case 4:d_spectrogram->setColorMap(new ColorMap_Incandescent());rightAxis->setColorMap(zInterval, new ColorMap_Incandescent());qDebug()<<"cmap 4";break;
    case 5:d_spectrogram->setColorMap(new ColorMap_Green());rightAxis->setColorMap(zInterval, new ColorMap_Green());qDebug()<<"cmap 4";break;
    default:d_spectrogram->setColorMap(new ColorMap());rightAxis->setColorMap(zInterval, new ColorMap());qDebug()<<"cmap default";
    }

  replot();
  qDebug()<<"replotol";
}

void hist2dplot::saveData()
{
}

void hist2dplot::exportPlot()
{
}
