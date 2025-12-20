#include "hist1dplot.h"
#include <qwt_scale_engine.h>
#include <qwt_symbol.h>
#include <QDebug>
#include <QAction>
#include <QComboBox>
#include <QWidgetAction>
#include <QFileDialog>
#include <QInputDialog>
#include <qwt_scale_draw.h>
#include <qwt_plot_layout.h>
#include <qwt_plot_canvas.h>
#include <qwt_scale_widget.h>
#include <QMouseEvent>
#include <algorithm>  // 用于 std::sort
#include <qwt_text.h>

// PeakPicker 类的实现
PeakPicker::PeakPicker(int xAxis, int yAxis, QWidget *canvas, Hist1dplot *plot)
    : QwtPlotPicker(xAxis, yAxis, QwtPlotPicker::VLineRubberBand, QwtPicker::AlwaysOn, canvas),
      m_plot(plot)
{
    setRubberBandPen(QColor(Qt::black));
    setRubberBand(QwtPicker::CrossRubberBand);
    setTrackerPen(QColor(Qt::black));
}

QwtText PeakPicker::trackerText(const QPoint &pos) const
{
    if (!m_plot) {
        return QwtPlotPicker::trackerText(pos);
    }
    
    QPointF plotPos = invTransform(pos);
    double xValue = plotPos.x();
    
    QVector<QPointF> points = m_plot->getPoints();
    if (points.isEmpty()) {
        return QwtPlotPicker::trackerText(pos);
    }
    
    double minX = points.first().x();
    double maxX = points.last().x();
    if (xValue < minX || xValue > maxX) {
        return QwtPlotPicker::trackerText(pos);
    }
    
    PeakInfo* peak = m_plot->findPeakAtX(xValue);
    if (peak && peak->valid) {
        // 构建峰值信息文本
        QString infoText;
        double c_k = m_plot->getC_k();
        double c_q = m_plot->getC_q();
        
        if (c_k > 0) {
            // 已校准，显示能量信息
            QString peakName = "";
            int m_im511 = m_plot->getM_im511();
            int m_im1274 = m_plot->getM_im1274();
            
            if (peak->channel == m_im511 && m_im511 >= 0) {
                peakName = "511 keV";
            } else if (peak->channel == m_im1274 && m_im1274 >= 0) {
                peakName = "1274 keV";
            }
            
            if (!peakName.isEmpty()) {
                infoText = QString("峰值: %1\n"
                                  "能量: %2 keV\n"
                                  "道数: %3\n"
                                  "计数: %4\n"
                                  "FWHM: %5 keV")
                    .arg(peakName)
                    .arg(peak->energy, 0, 'f', 2)
                    .arg(peak->channel)
                    .arg(peak->height, 0, 'f', 0)
                    .arg(peak->fwhm, 0, 'f', 2);
            } else {
                infoText = QString("峰值信息:\n"
                                  "能量: %1 keV\n"
                                  "道数: %2\n"
                                  "计数: %3\n"
                                  "FWHM: %4 keV")
                    .arg(peak->energy, 0, 'f', 2)
                    .arg(peak->channel)
                    .arg(peak->height, 0, 'f', 0)
                    .arg(peak->fwhm, 0, 'f', 2);
            }
        } else {
            // 未校准，只显示道数信息
            infoText = QString("峰值信息:\n"
                              "道数: %1\n"
                              "计数: %2\n"
                              "FWHM: %3 道")
                .arg(peak->channel)
                .arg(peak->height, 0, 'f', 0)
                .arg(peak->fwhm, 0, 'f', 1);
        }
        
        QwtText text(infoText);
        text.setBackgroundBrush(QBrush(QColor(255, 255, 200, 230)));  // 浅黄色背景，半透明
        text.setColor(Qt::black);
        text.setFont(QFont("Arial", 9, QFont::Normal));
        text.setBorderRadius(5);
        return text;
    }
    
    return QwtPlotPicker::trackerText(pos);
}

Hist1dplot::Hist1dplot(QWidget *parent) :
    QWidget(parent)
{
    c_k=1;v_k=1;c_q=0;v_q=0;
    plot=new QwtPlot(this);
    plot->setAxisScaleEngine(QwtPlot::yLeft, new QwtLogScaleEngine);
    plot->setStyleSheet("color:white; background-color: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1, stop: 0 #606060, stop: 1 #8a8b8e);");
    plot->setPalette( Qt::white);
    plot->plotLayout()->setAlignCanvasToScales( true );
    for ( int axis = 0; axis < QwtPlot::axisCnt; axis++ )
            plot->axisWidget( axis )->setMargin( 0 );
    QwtPlotCanvas *canvas = new QwtPlotCanvas();
    canvas->setAutoFillBackground( false );
    canvas->setFrameStyle( QFrame::NoFrame );
    plot->setCanvas( canvas );
    LogOn=true;
    BkgOff=false;

    plot->axisScaleEngine(QwtPlot::xBottom)->setAttribute(QwtScaleEngine::Floating,true);
    plot->setAxisTitle(QwtPlot::yLeft, QStringLiteral("计数"));
    curve=new QwtPlotCurve(QStringLiteral("光谱"));
    curve->setPen(Qt::white);
    curve->setStyle(QwtPlotCurve::Steps);
    QLinearGradient brush(QPointF(80, -50), QPointF(80, 500));
    QColor cc(Qt::blue);
    cc.setAlpha(90);
    brush.setColorAt(0.0, Qt::white);
    brush.setColorAt(1.0, cc);
    brush_run=brush;
    curve->setBrush(brush);
    curve->setBaseline(1.0);
    curve->setLegendAttribute(QwtPlotCurve::LegendShowLine);
   // curve->setSymbol(new QwtSymbol(QwtSymbol::Ellipse,Qt::darkBlue,QPen(Qt::black),QSize(1,1)));

    curve->attach(plot);

    grid=new QwtPlotGrid();
    grid->setMajorPen(QPen(Qt::gray, 0, Qt::DotLine));
    grid->setMinorPen(QPen(Qt::gray, 0 , Qt::DotLine));
    grid->attach(plot);
    vlayout=new QVBoxLayout(this);
    vlayout->addWidget(plot);
    info=new QLabel(this);
    vlayout->addWidget(info);
    tm=100;
    sbTM=new QSpinBox(this);
    sbTM->setMaximum(1000);
    sbTM->setMinimum(1);
    sbTM->setValue(tm);
    sbTM->setPrefix(QStringLiteral("本底时间")+ " tm = ");
    sbTM->setSuffix(QStringLiteral("点"));
    sbTM->setHidden(true);
    vlayout->addWidget(sbTM);
    connect(sbTM,SIGNAL(valueChanged(int)),this,SLOT(setTm(int)));

    info->setText(QStringLiteral("峰值 1: 511keV, 半高宽 xx, 峰值2 1274.537keV 半高宽 xx "));
    menubar=new QMenuBar(this);
    iD=0;
    QMenu *file;
  
    file= menubar->addMenu(QStringLiteral("文件(&F)"));
    QAction *Save= new QAction(QStringLiteral("保存(&S)"),this);
    file->addAction(Save);

    connect(Save,SIGNAL(triggered()),this,SLOT(save()));

    QMenu *xscale;

    xscale=menubar->addMenu(QStringLiteral("X轴刻度(&X)"));

    boff=new QAction(QStringLiteral("本底过滤关闭"),this);
    boff->setCheckable(true);

    boff->setToolTip(QStringLiteral("切换本底过滤"));
    menubar->addAction(boff);
    connect(boff,SIGNAL(toggled(bool)),this,SLOT(setBoff(bool)));
    QAction *Xchannels=new QAction(QStringLiteral("通道(&C)"),this);
    QAction *Xkev=new QAction(QStringLiteral("能量(&K)"),this);
    LogLin=new QAction(QStringLiteral("对数"),this);

    menubar->addAction(LogLin);
    connect(LogLin,SIGNAL(triggered()),this,SLOT(switchLogLin()));

    xscale->addAction(Xchannels);
    xscale->addAction(Xkev);
    connect(Xkev,SIGNAL(triggered()),this,SLOT(calibrate()));
    connect(Xchannels,SIGNAL(triggered()),this,SLOT(rescalibrate()));

    QAction *HReset=new QAction(QStringLiteral("重置(&R)"),this);
    menubar->addAction(HReset);
    connect(HReset,SIGNAL(triggered()),this,SLOT(sendReset()));

    QAction *P1max=new QAction(QStringLiteral("峰值1最大值(&P)"),this);
    menubar->addAction(P1max);
    connect(P1max,SIGNAL(triggered()),this,SLOT(setP1max()));

    QAction *Tmax=new QAction(QStringLiteral("保存时间(&T)"),this);
    menubar->addAction(Tmax);
    connect(Tmax,SIGNAL(triggered()),this,SLOT(setTmax()));
    QMenu *calibration;
    QAction *Calibrate=new QAction(QStringLiteral("校准"),this);
    QAction *LoadCalib=new QAction(QStringLiteral("加载"),this);
    QAction *SaveCalib=new QAction(QStringLiteral("保存"),this);
    calibration=menubar->addMenu(QStringLiteral("校准"));
    calibration->addAction(Calibrate);
    calibration->addAction(LoadCalib);
    calibration->addAction(SaveCalib);

    connect(LoadCalib,SIGNAL(triggered()),this,SLOT(lcalib()));
    connect(SaveCalib,SIGNAL(triggered()),this,SLOT(scalib()));
    connect(Calibrate,SIGNAL(triggered()),this,SLOT(calibrate()));
    vlayout->addWidget(menubar);

    QColor s2(Qt::red);
    s2.setAlpha(50);
    peak1 = new QwtPlotZoneItem();
    peak1->setPen(s2);
    peak1->setBrush(s2);
    peak1->setOrientation(Qt::Vertical);
    peak1->setInterval(0.0,0.0);
    peak1ULD=0;
    peak2ULD=0;
    peak1LLD=0;
    peak2LLD=0;
    p1counts=0;
    p2counts=0;
    peak1->attach(plot);
    QColor s3(Qt::green);
    s3.setAlpha(50);
    peak2 = new QwtPlotZoneItem();
    peak2->setPen(s3);
    peak2->setBrush(s3);
    peak2->setOrientation(Qt::Vertical);
    peak2->setInterval(0.0,0.0);
    peak2->attach(plot);

    d_zoomer = new QwtPlotZoomer( QwtPlot::xBottom, QwtPlot::yLeft,plot->canvas());
    d_zoomer->setRubberBand(QwtPicker::RectRubberBand);
    d_zoomer->setRubberBandPen(QColor(Qt::black));
    d_zoomer->setTrackerMode(QwtPicker::ActiveOnly);
    d_zoomer->setTrackerPen(QColor(Qt::red));
    d_picker = new PeakPicker(QwtPlot::xBottom, QwtPlot::yLeft, plot->canvas(), this);
    connect(d_picker, SIGNAL(moved(QPointF)), this, SLOT(onPickerMoved(QPointF)));

    // 初始化峰值信息标记
    d_peakMarker = new QwtPlotMarker();
    d_peakMarker->setLineStyle(QwtPlotMarker::VLine);
    d_peakMarker->setLinePen(QPen(QColor(255, 0, 0), 2, Qt::DashLine));
    d_peakMarker->setLabelAlignment(Qt::AlignLeft | Qt::AlignTop);
    d_peakMarker->attach(plot);
    d_peakMarker->setVisible(false);
    m_peakMarkerVisible = false;
    
    // 初始化峰值位置索引
    m_im511 = -1;
    m_im1274 = -1;

    firstZoom=true;
    saving=false;
    N=0;
    oldN=0;
    buffertime=1;
    livetime=0;
    Nmax=1e6;

   // d_editor=new ROIeditor(plot);
    lcalib();
    
    // 初始化峰值检测相关变量
    m_peakDetectionCount = 0;
    m_peaksStable = false;
    m_stableCount = 0;
    m_currentPeaks.clear();
    m_lastPeaks.clear();
    
    reset();
}

Hist1dplot::~Hist1dplot()
{
    settings.setValue("tm"+QString::number(iD),tm);
}

QVector<PeakInfo> Hist1dplot::detectPeaks(const QVector<double>& data)
{
    QVector<PeakInfo> peaks;
    
    if (data.isEmpty() || data.size() < 5) {
        return peaks;
    }
    
    // 计算数据的最小有效阈值（最大值的5%或至少1）
    double maxVal = 0;
    for (int i = 0; i < data.size(); ++i) {
        if (data[i] > maxVal) maxVal = data[i];
    }
    double minPeakHeight = qMax(1.0, maxVal * 0.05);  // 最小峰值高度为最大值的5%
    
    // 使用滑动窗口检测局部最大值
    int windowSize = 5;  // 窗口大小（左右各2个点）
    for (int i = windowSize; i < data.size() - windowSize; ++i) {
        double centerVal = data[i];
        
        // 跳过零值
        if (centerVal <= 0) continue;
        
        // 检查是否是局部最大值
        bool isLocalMax = true;
        for (int j = i - windowSize; j <= i + windowSize; ++j) {
            if (j != i && data[j] >= centerVal) {
                isLocalMax = false;
                break;
            }
        }
        
        // 如果满足条件，记录峰值
        if (isLocalMax && centerVal >= minPeakHeight) {
            PeakInfo peak;
            peak.channel = i;
            peak.energy = i * c_k + c_q;  // 如果已校准，转换为keV
            peak.height = centerVal;
            peak.valid = true;
            
            // 计算半高宽（FWHM）
            double halfMax = centerVal / 2.0;
            int leftEdge = i;
            int rightEdge = i;
            
            // 向左查找半高宽左边界
            for (int j = i - 1; j >= 0 && j >= i - 100; --j) {
                if (data[j] <= halfMax) {
                    leftEdge = j;
                    break;
                }
            }
            
            // 向右查找半高宽右边界
            for (int j = i + 1; j < data.size() && j <= i + 100; ++j) {
                if (data[j] <= halfMax) {
                    rightEdge = j;
                    break;
                }
            }
            
            peak.leftEdge = leftEdge;
            peak.rightEdge = rightEdge;
            peak.fwhm = (rightEdge - leftEdge) * c_k;  // 转换为keV（如果已校准）
            if (c_k == 0) peak.fwhm = rightEdge - leftEdge;  // 未校准时使用道数
            
            peaks.append(peak);
        }
    }
    
    // 按高度排序（从高到低）
    std::sort(peaks.begin(), peaks.end(), [](const PeakInfo& a, const PeakInfo& b) {
        return a.height > b.height;
    });
    
    // 限制峰值数量（最多20个）
    if (peaks.size() > 20) {
        peaks.resize(20);
    }
    
    return peaks;
}

// 检查峰值是否稳定
bool Hist1dplot::arePeaksStable(const QVector<PeakInfo>& current, const QVector<PeakInfo>& last)
{
    if (last.isEmpty() || current.isEmpty()) {
        return false;
    }
    
    int compareCount = qMin(5, qMin(current.size(), last.size()));
    int stableCount = 0;
    
    for (int i = 0; i < compareCount; ++i) {
        double minDist = 1e10;
        int bestMatch = -1;
        for (int j = 0; j < last.size(); ++j) {
            double dist = qAbs(current[i].channel - last[j].channel);
            if (dist < minDist) {
                minDist = dist;
                bestMatch = j;
            }
        }
        
        if (bestMatch >= 0) {
            double channelDiff = qAbs(current[i].channel - last[bestMatch].channel);
            double heightDiff = qAbs(current[i].height - last[bestMatch].height) / qMax(1.0, last[bestMatch].height);
            
            // 位置变化小于3个道数，高度变化小于10%
            if (channelDiff < 3 && heightDiff < 0.1) {
                stableCount++;
            }
        }
    }
    
    // 如果至少3个峰值稳定，认为整体稳定
    return stableCount >= 3;
}

void Hist1dplot::showData(QVector<double> *data)
{
    emit logMessage(QString("[Hist1dplot-%1] showData called: dataSize=%2, saving=%3, c_k=%4, c_q=%5")
        .arg(iD)
        .arg(data ? data->size() : 0)
        .arg(saving)
        .arg(c_k, 0, 'f', 6)
        .arg(c_q, 0, 'f', 2));
    
    if(!saving){
        if (!data || data->isEmpty()) {
            emit logMessage(QString("[Hist1dplot-%1] ERROR: data is null or empty!").arg(iD));
            return;
        }
        
        // 保存原始数据，用于校准后重新处理
        m_lastData = *data;
        bool allZero = true;
        double dataSum = 0;
        double dataMax = 0;
        int dataMaxIndex = -1;
        int nonZeroCount = 0;
        for (int i = 0; i < data->size(); ++i) {
            double val = data->at(i);
            dataSum += val;
            if (val > 0) {
                allZero = false;
                nonZeroCount++;
            }
            if (val > dataMax) {
                dataMax = val;
                dataMaxIndex = i;
            }
        }
        
        emit logMessage(QString("[Hist1dplot-%1] Data check: totalSum=%2, maxVal=%3 at index=%4, nonZeroCount=%5, allZero=%6")
            .arg(iD)
            .arg(dataSum, 0, 'f', 0)
            .arg(dataMax, 0, 'f', 2)
            .arg(dataMaxIndex)
            .arg(nonZeroCount)
            .arg(allZero));
        
        if (allZero) {
            emit logMessage(QString("[Hist1dplot-%1] WARNING: All data values are zero! dataSize=%2").arg(iD).arg(data->size()));
        }
        
    QPointF P;
    points.clear();
    N=0;
    p1counts=0;
    p2counts=0;
    QVector<double> v;
    QVector<double> w;
    QVector<double> b;
    w.fill(0,data->size());
    double a1;
    double a2;
    double min;
    if(BkgOff){
     for(int i=0;i<data->size();i++)
      v<<log(log(sqrt(data->at(i)+1)+1)+1);
     for(int p=1;p<=tm;p++){
         for(int i=p;i<data->size()-p;i++){
             a1=v.at(i);
             a2=(v.at(i-p)+v.at(i+p))/2;
             if(a1>a2)min=a2;
             else min=a1;
             w.replace(i,min);
         }
         for(int i=p;i<data->size()-p;i++)
             v.replace(i,w.at(i));
     }
     for(int i=0;i<data->size();i++)
         b<<(exp(exp(v.at(i))-1)-1)*(exp(exp(v.at(i))-1)-1)-1;
    }

    int firstNonZeroIndex = -1;
    int lastNonZeroIndex = -1;
    for(int i=0;i<data->size();i++)
    {
        if(data->at(i) > 0) {
            if(firstNonZeroIndex == -1) firstNonZeroIndex = i;
            lastNonZeroIndex = i;
        }
    }
    
    emit logMessage(QString("[Hist1dplot-%1] Processing data: firstNonZeroIndex=%2, lastNonZeroIndex=%3, c_k=%4, c_q=%5")
        .arg(iD)
        .arg(firstNonZeroIndex)
        .arg(lastNonZeroIndex)
        .arg(c_k, 0, 'f', 6)
        .arg(c_q, 0, 'f', 2));
    
    // 添加X轴范围有效性检查
    double expectedMaxX = (data->size() - 1) * c_k + c_q;
    double expectedMinX = 0 * c_k + c_q;
    
    emit logMessage(QString("[Hist1dplot-%1] X-axis calibration: c_k=%2, c_q=%3, expected X range=[%4, %5]")
        .arg(iD)
        .arg(c_k, 0, 'f', 6)
        .arg(c_q, 0, 'f', 2)
        .arg(expectedMinX, 0, 'f', 2)
        .arg(expectedMaxX, 0, 'f', 2));
    
    if (c_k == 0.0 && c_q == 0.0) {
        emit logMessage(QString("[Hist1dplot-%1] WARNING: Calibration not set (c_k=0, c_q=0), X axis will show channel numbers (0-%2)")
            .arg(iD)
            .arg(data->size() - 1));
    }
    
    for(int i=0;i<data->size();i++)
    {
        // 修复：当校准未设置时，使用通道号作为X坐标
        if (c_k == 0.0 && c_q == 0.0) {
            P.setX(i);  // 使用通道号作为X坐标
        } else {
            P.setX(i*c_k+c_q);  // 使用校准后的X坐标
        }
        N+=data->at(i);
        if((i>peak1LLD)&&(i>peak1ULD))p1counts+=data->at(i);
        if((i>peak2LLD)&&(i>peak2ULD))p2counts+=data->at(i);
        if(BkgOff)P.setY(data->at(i)-b.at(i)+1); //+1 log 0  hack
        else P.setY(data->at(i)+1);
        points<<P;
    }
    if((p1max!=0)&&(p1counts>p1max)){
        p1max=0;
        QString fname=settings.value("workdir",".").toString()+"\\"+"CDB1Dn"+QString::number(iD)+".csv";
        save(fname);
    }
    if((tmax!=0)&&(livetime>tmax)){
          tmax=0;
          QString fname=settings.value("workdir",".").toString()+"\\"+"LT"+QString::number((int)(livetime))+"sec_CDB1Dn"+QString::number(iD)+".csv";
          save(fname);
    }
    if(N<=Nmax){
        livetime+=4*buffertime;
        realtime=QDateTime::currentDateTime().toSecsSinceEpoch()-starttime.toSecsSinceEpoch();
        info->setText(QStringLiteral("<table width=100%><tr><td><b>N")+QString::number(iD,'g',3)+QStringLiteral("=</b>")+QString::number(N,'g',3)+QStringLiteral("</td><td><b>cps=</b>")+QString::number((N-oldN)/buffertime,'g',3)+QStringLiteral("</td><td>AVGcps=")+QString::number(N/realtime,'g',3)+QStringLiteral("</td><td>P1c=")+QString::number(p1counts,'g',6)+QStringLiteral("</td><td>P2c=")+QString::number(p2counts,'g',6)+QStringLiteral("</td></tr><tr><td>Live Time=")+QDateTime::fromSecsSinceEpoch( livetime, Qt::UTC ).toString( "d hh:mm:ss" )+QStringLiteral("</td><td> Real Time=")+QDateTime::fromSecsSinceEpoch( realtime, Qt::UTC ).toString( "d hh:mm:ss" )+QStringLiteral("</td><td> Nmax=")+QString::number(Nmax)+QStringLiteral("</td><td>P1max=")+QString::number(p1max)+QStringLiteral("</td><td>Tsave=")+QDateTime::fromSecsSinceEpoch( tmax-livetime, Qt::UTC ).toString( "d hh:mm:ss" )+QStringLiteral("</td></tr></table>"));
    oldN=N;
    }

    double maxY = 0;
    double minY = 1e10;
    double maxX = -1e10;
    double minX = 1e10;
    int maxYIndex = -1;
    for (int i = 0; i < points.size(); ++i) {
        if (points[i].y() > maxY) {
            maxY = points[i].y();
            maxYIndex = i;
        }
        if (points[i].y() < minY) minY = points[i].y();
        if (points[i].x() > maxX) maxX = points[i].x();
        if (points[i].x() < minX) minX = points[i].x();
    }
    
    emit logMessage(QString("[Hist1dplot-%1] Data processed: points=%2, N=%3, maxY=%4 at index=%5, minY=%6, X range=[%7, %8], c_k=%9, c_q=%10")
        .arg(iD)
        .arg(points.size())
        .arg(N, 0, 'f', 0)
        .arg(maxY, 0, 'f', 2)
        .arg(maxYIndex)
        .arg(minY, 0, 'f', 2)
        .arg(minX, 0, 'f', 2)
        .arg(maxX, 0, 'f', 2)
        .arg(c_k, 0, 'f', 6)
        .arg(c_q, 0, 'f', 2));
    
    // 检查 X 坐标范围是否合理
    if (maxX < minX || (maxX - minX) < 0.001) {
        emit logMessage(QString("[Hist1dplot-%1] WARNING: Invalid X range! minX=%2, maxX=%3, c_k=%4, c_q=%5")
            .arg(iD)
            .arg(minX, 0, 'f', 2)
            .arg(maxX, 0, 'f', 2)
            .arg(c_k, 0, 'f', 6)
            .arg(c_q, 0, 'f', 2));
    }
    
    if (c_k == 0.0 && c_q == 0.0) {
        // 校准未设置，使用通道号范围
        if (data->size() > 0) {
            plot->setAxisScale(QwtPlot::xBottom, 0, data->size() - 1);
            // 关键修复：禁用X轴自动缩放，防止updateAxes()覆盖手动设置的范围
            plot->setAxisAutoScale(QwtPlot::xBottom, false);
            emit logMessage(QString("[Hist1dplot-%1] Setting X axis range to [0, %2] (channels, no calibration, autoScale disabled)").arg(iD).arg(data->size() - 1));
        }
    } else if (maxX >= minX && (maxX - minX) > 0.001) {
        // 校准已设置且数据范围有效，使用数据范围
        double margin = (maxX - minX) * 0.05;  // 添加5%的边距
        plot->setAxisScale(QwtPlot::xBottom, minX - margin, maxX + margin);
        // 关键修复：禁用X轴自动缩放，防止updateAxes()覆盖手动设置的范围
        plot->setAxisAutoScale(QwtPlot::xBottom, false);
        emit logMessage(QString("[Hist1dplot-%1] Setting X axis range to [%2, %3] (calibrated, autoScale disabled)").arg(iD).arg(minX - margin, 0, 'f', 2).arg(maxX + margin, 0, 'f', 2));
    } else {
        // 数据范围无效，使用通道号范围作为后备
        if (data->size() > 0) {
            plot->setAxisScale(QwtPlot::xBottom, 0, data->size() - 1);
            // 关键修复：禁用X轴自动缩放，防止updateAxes()覆盖手动设置的范围
            plot->setAxisAutoScale(QwtPlot::xBottom, false);
            emit logMessage(QString("[Hist1dplot-%1] WARNING: Invalid data range, using channel range [0, %2] (autoScale disabled)").arg(iD).arg(data->size() - 1));
        }
    }
    
    curve->setSamples(points);
    if(firstZoom){d_zoomer->setZoomBase();firstZoom=false;}
    plot->setAxisAutoScale(QwtPlot::yLeft);
    plot->updateAxes();
    plot->replot();
    
    // 获取实际的X轴范围（从plot获取）
    double actualMinX = plot->axisScaleDiv(QwtPlot::xBottom).lowerBound();
    double actualMaxX = plot->axisScaleDiv(QwtPlot::xBottom).upperBound();
    
    emit logMessage(QString("[Hist1dplot-%1] Plot updated and replotted: curve samples=%2, actual X range=[%3, %4], Y auto-scale enabled")
        .arg(iD)
        .arg(points.size())
        .arg(actualMinX, 0, 'f', 2)
        .arg(actualMaxX, 0, 'f', 2));
    
    if (!data->isEmpty() && N > 100) {  // 至少100个计数才开始检测峰值
        m_peakDetectionCount++;
        
        // 检测峰值（每10次检测一次，避免过于频繁）
        if (m_peakDetectionCount % 10 == 0) {
            m_currentPeaks = detectPeaks(*data);
            
            // 检查峰值是否稳定
            bool isStable = arePeaksStable(m_currentPeaks, m_lastPeaks);
            
            if (isStable) {
                m_stableCount++;
            } else {
                m_stableCount = 0;
            }
            
            // 如果峰值稳定且之前未打印过详细信息，打印详细信息
            if (isStable && m_stableCount == 5 && !m_peaksStable) {
                m_peaksStable = true;
                
                // 打印峰值详细信息
                emit logMessage(QString("[Hist1dplot-%1] ========== Peak Detection Report ==========").arg(iD));
                emit logMessage(QString("[Hist1dplot-%1] Total peaks detected: %2").arg(iD).arg(m_currentPeaks.size()));
                emit logMessage(QString("[Hist1dplot-%1] Calibration: c_k=%2, c_q=%3").arg(iD)
                    .arg(c_k, 0, 'f', 6).arg(c_q, 0, 'f', 2));
                emit logMessage(QString("[Hist1dplot-%1] Total counts: N=%2").arg(iD).arg(N, 0, 'f', 0));
                
                for (int i = 0; i < m_currentPeaks.size(); ++i) {
                    const PeakInfo& peak = m_currentPeaks[i];
                    if (c_k > 0) {
                        // 已校准，显示keV
                        emit logMessage(QString("[Hist1dplot-%1] Peak #%2: Channel=%3, Energy=%4 keV, Height=%5, FWHM=%6 keV, Range=[%7, %8]")
                            .arg(iD).arg(i + 1)
                            .arg(peak.channel)
                            .arg(peak.energy, 0, 'f', 2)
                            .arg(peak.height, 0, 'f', 2)
                            .arg(peak.fwhm, 0, 'f', 2)
                            .arg(peak.leftEdge).arg(peak.rightEdge));
                    } else {
                        // 未校准，只显示道数
                        emit logMessage(QString("[Hist1dplot-%1] Peak #%2: Channel=%3, Height=%4, FWHM=%5 channels, Range=[%6, %7]")
                            .arg(iD).arg(i + 1)
                            .arg(peak.channel)
                            .arg(peak.height, 0, 'f', 2)
                            .arg(peak.fwhm, 0, 'f', 2)
                            .arg(peak.leftEdge).arg(peak.rightEdge));
                    }
                }
                
                emit logMessage(QString("[Hist1dplot-%1] ==========================================").arg(iD));
            }
            
            // 如果峰值稳定且连续稳定10次，打印汇总信息
            if (m_peaksStable && m_stableCount == 10) {
                emit logMessage(QString("[Hist1dplot-%1] ========== Peak Summary Report ==========").arg(iD));
                emit logMessage(QString("[Hist1dplot-%1] Peak detection stable! Total peaks: %2").arg(iD).arg(m_currentPeaks.size()));
                emit logMessage(QString("[Hist1dplot-%1] Detection time: %2").arg(iD)
                    .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")));
                emit logMessage(QString("[Hist1dplot-%1] Total counts: N=%2").arg(iD).arg(N, 0, 'f', 0));
                emit logMessage(QString("[Hist1dplot-%1] Live time: %2 sec").arg(iD).arg(livetime, 0, 'f', 1));
                
                if (c_k > 0 && !m_currentPeaks.isEmpty()) {
                    emit logMessage(QString("[Hist1dplot-%1] Energy range: [%2, %3] keV").arg(iD)
                        .arg(m_currentPeaks.last().energy, 0, 'f', 2)
                        .arg(m_currentPeaks.first().energy, 0, 'f', 2));
                }
                
                emit logMessage(QString("[Hist1dplot-%1] Top 5 peaks:").arg(iD));
                for (int i = 0; i < qMin(5, m_currentPeaks.size()); ++i) {
                    const PeakInfo& peak = m_currentPeaks[i];
                    if (c_k > 0) {
                        emit logMessage(QString("[Hist1dplot-%1]   #%2: Energy=%3 keV (Channel=%4), Height=%5, FWHM=%6 keV")
                            .arg(iD).arg(i + 1)
                            .arg(peak.energy, 0, 'f', 2)
                            .arg(peak.channel)
                            .arg(peak.height, 0, 'f', 2)
                            .arg(peak.fwhm, 0, 'f', 2));
                    } else {
                        emit logMessage(QString("[Hist1dplot-%1]   #%2: Channel=%3, Height=%4, FWHM=%5 channels")
                            .arg(iD).arg(i + 1)
                            .arg(peak.channel)
                            .arg(peak.height, 0, 'f', 2)
                            .arg(peak.fwhm, 0, 'f', 2));
                    }
                }
                
                emit logMessage(QString("[Hist1dplot-%1] ==========================================").arg(iD));
                
                m_stableCount = 15;  // 设置为15，避免再次触发
            }
            
            // 更新上一次的峰值
            m_lastPeaks = m_currentPeaks;
        }
    }
    } else {
        emit logMessage(QString("[Hist1dplot-%1] Skipping display (saving mode)").arg(iD));
    }
}

void Hist1dplot::calibrate()
{
    // 检查 points 是否为空或不足以进行峰值查找
    if (points.isEmpty()) {
        emit logMessage(QString("[Hist1dplot-%1] ERROR: calibrate() called but points is empty! Cannot find peaks.")
            .arg(iD));
        return;
    }
    
    // 检查峰值范围是否在有效范围内
    if (peak1LLD < 0 || peak1ULD >= points.size() || peak1LLD >= peak1ULD) {
        emit logMessage(QString("[Hist1dplot-%1] ERROR: Invalid peak1 range: LLD=%2, ULD=%3, points.size()=%4")
            .arg(iD)
            .arg(peak1LLD)
            .arg(peak1ULD)
            .arg(points.size()));
        return;
    }
    
    if (peak2LLD < 0 || peak2ULD >= points.size() || peak2LLD >= peak2ULD) {
        emit logMessage(QString("[Hist1dplot-%1] ERROR: Invalid peak2 range: LLD=%2, ULD=%3, points.size()=%4")
            .arg(iD)
            .arg(peak2LLD)
            .arg(peak2ULD)
            .arg(points.size()));
        return;
    }
    
    int m=0;
    int im511=0;
    int im1274=0;
    for(int i=peak1LLD;i<peak1ULD;i++)
    {
        if(points.at(i).y()>m){m=points.at(i).y();im511=i;}
    }
    m=0;
    for(int i=peak2LLD;i<peak2ULD;i++)
    {
        if(points.at(i).y()>m){m=points.at(i).y();im1274=i;}
    }
    
    // 检查是否找到了有效的峰值
    if (im511 == 0 && im1274 == 0) {
        emit logMessage(QString("[Hist1dplot-%1] WARNING: calibrate() could not find valid peaks in specified ranges")
            .arg(iD));
        return;
    }
    
    if (im1274 == im511) {
        emit logMessage(QString("[Hist1dplot-%1] ERROR: Peak1 and Peak2 are at same index (%2), cannot calibrate")
            .arg(iD)
            .arg(im511));
        return;
    }
    
    // 保存峰值位置到成员变量，用于鼠标悬停显示
    m_im511 = im511;
    m_im1274 = im1274;
    
    c_k=(1274.537-511.0)/(double)(im1274-im511);
    c_q=511.0-c_k*im511;
    
    // 计算 v_k/v_q（原始值→能量转换参数）
    // 如果 v_k/v_q 已经通过 setCalib() 设置过，则使用已设置的值
    // 否则，需要根据原始值的范围计算（这里使用估算值）
    // 从 histogram1d.cpp 的公式：v_k = (c_k * size) / (max - min), v_q = c_k * size + c_q - v_k * max
    // 假设 min=0, max=原始值最大值（约2000万），size=16384
    // 但 hist1dplot 不知道原始值的 max，所以如果 v_k/v_q 未设置，使用默认值
    // 注意：v_k/v_q 应该通过 histogram1d::calibrate() 计算并通过 setCalib() 设置
    // 如果 v_k/v_q 未设置（仍为初始值），则使用估算值
    if (v_k == 1.0 && v_q == 0.0) {
        // v_k/v_q 未设置，使用估算值
        // 假设原始值范围：min=0, max=20000000（约2000万），size=16384
        double estimatedMax = 20000000.0;
        double size = points.isEmpty() ? 16384.0 : (double)points.size();
        v_k = (c_k * size) / estimatedMax;
        v_q = c_k * size + c_q - v_k * estimatedMax;
        emit logMessage(QString("[Hist1dplot-%1] WARNING: v_k/v_q not set via setCalib(), using estimated values: v_k=%2, v_q=%3 (estimatedMax=%4)")
            .arg(iD)
            .arg(v_k, 0, 'f', 6)
            .arg(v_q, 0, 'f', 2)
            .arg(estimatedMax, 0, 'f', 0));
    }
    
    emit logMessage(QString("[Hist1dplot-%1] calibrate() called: new c_k=%2, c_q=%3, v_k=%4, v_q=%5, im511=%6, im1274=%7")
        .arg(iD)
        .arg(c_k, 0, 'f', 6)
        .arg(c_q, 0, 'f', 2)
        .arg(v_k, 0, 'f', 6)
        .arg(v_q, 0, 'f', 2)
        .arg(im511)
        .arg(im1274));
    
    // 发送校准参数变化信号，用于更新二维图的校准参数（同时发送 c_k/c_q 和 v_k/v_q）
    emit calibrationChanged(c_k, c_q, v_k, v_q);
    
    showZones();
    plot->axisAutoScale(QwtPlot::xBottom);
    plot->setAxisTitle(QwtPlot::xBottom, QStringLiteral("E[keV]"));
    
    // 如果有保存的数据，重新处理并显示（使用新的校准系数）
    if (!m_lastData.isEmpty()) {
        emit logMessage(QString("[Hist1dplot-%1] Re-processing data after calibration with new coefficients (data size=%2)")
            .arg(iD)
            .arg(m_lastData.size()));
        showData(&m_lastData);
        // showData 内部已经设置了缩放基点（如果 firstZoom 为 true），但这里需要强制更新
        // 因为坐标系统已改变，需要重新设置缩放基点
        d_zoomer->setZoomBase();
        emit logMessage(QString("[Hist1dplot-%1] Zoom base reset after calibration (X-axis changed from channels to energy)").arg(iD));
    } else {
        emit logMessage(QString("[Hist1dplot-%1] WARNING: No saved data to re-process after calibration, points.size()=%2")
            .arg(iD)
            .arg(points.size()));
        if (!points.isEmpty()) {
            // 重新计算所有点的 X 坐标
            for(int i = 0; i < points.size(); ++i) {
                points[i].setX(i * c_k + c_q);
            }
            curve->setSamples(points);
            plot->axisAutoScale(QwtPlot::xBottom);
            plot->updateAxes();
            plot->replot();
            // 重新设置缩放基点，因为X轴坐标系统已改变（从道数变为能量值）
            d_zoomer->setZoomBase();
            emit logMessage(QString("[Hist1dplot-%1] Updated existing points X coordinates with new calibration and reset zoom base (X-axis changed from channels to energy)").arg(iD));
        }
    }
}

void Hist1dplot::rescalibrate()
{
    c_k=1;c_q=0;
    
    emit logMessage(QString("[Hist1dplot-%1] rescalibrate() called: reset to c_k=1, c_q=0")
        .arg(iD));
    
    showZones();
    plot->setAxisTitle(QwtPlot::xBottom, QStringLiteral("通道"));
    
    // 如果有保存的数据，重新处理并显示
    if (!m_lastData.isEmpty()) {
        emit logMessage(QString("[Hist1dplot-%1] Re-processing data after re-calibration (data size=%2)")
            .arg(iD)
            .arg(m_lastData.size()));
        showData(&m_lastData);
        d_zoomer->setZoomBase();
        emit logMessage(QString("[Hist1dplot-%1] Zoom base reset after re-calibration (X-axis changed from energy to channels)").arg(iD));
    } else {
        emit logMessage(QString("[Hist1dplot-%1] WARNING: No saved data to re-process after re-calibration, points.size()=%2")
            .arg(iD)
            .arg(points.size()));
        // 如果没有保存的数据，至少更新现有点的 X 坐标
        if (!points.isEmpty()) {
            for(int i = 0; i < points.size(); ++i) {
                points[i].setX(i);  // c_k=1, c_q=0, 所以 X = i*1 + 0 = i
            }
            curve->setSamples(points);
            plot->axisAutoScale(QwtPlot::xBottom);
            plot->updateAxes();
            plot->replot();
            // 重新设置缩放基点，因为X轴坐标系统已改变（从能量值变回道数）
            d_zoomer->setZoomBase();
            emit logMessage(QString("[Hist1dplot-%1] Updated existing points X coordinates (reset to channels) and reset zoom base (X-axis changed from energy to channels)").arg(iD));
        }
    }
}

void Hist1dplot::setCalib(double nc_k, double nc_q, double nv_k, double nv_q)
{
    c_k=nc_k;c_q=nc_q;v_k=nv_k;v_q=nv_q;
    emit logMessage(QString("[Hist1dplot-%1] setCalib called: c_k=%2, c_q=%3, v_k=%4, v_q=%5")
        .arg(iD)
        .arg(c_k, 0, 'f', 6)
        .arg(c_q, 0, 'f', 2)
        .arg(v_k, 0, 'f', 6)
        .arg(v_q, 0, 'f', 2));
    
    // 如果有保存的数据，重新处理并显示
    if (!m_lastData.isEmpty()) {
        emit logMessage(QString("[Hist1dplot-%1] Re-processing data after setCalib (data size=%2)")
            .arg(iD)
            .arg(m_lastData.size()));
        showData(&m_lastData);
        // 重新设置缩放基点，因为X轴坐标系统可能已改变
        d_zoomer->setZoomBase();
        emit logMessage(QString("[Hist1dplot-%1] Zoom base reset after setCalib (X-axis coordinates updated)").arg(iD));
    } else {
        emit logMessage(QString("[Hist1dplot-%1] WARNING: No saved data to re-process after setCalib, points.size()=%2")
            .arg(iD)
            .arg(points.size()));
        // 如果没有保存的数据，至少更新现有点的 X 坐标
        if (!points.isEmpty()) {
            for(int i = 0; i < points.size(); ++i) {
                points[i].setX(i * c_k + c_q);
            }
            curve->setSamples(points);
            plot->axisAutoScale(QwtPlot::xBottom);
            plot->updateAxes();
            plot->replot();
            // 重新设置缩放基点，因为X轴坐标系统已改变
            d_zoomer->setZoomBase();
            emit logMessage(QString("[Hist1dplot-%1] Updated existing points X coordinates with new calibration and reset zoom base").arg(iD));
        }
    }
}

void Hist1dplot::setToChannels()
{
    scaletype=2;
}

void Hist1dplot::setToValues()
{
    scaletype=1;
}

void Hist1dplot::setTokEv()
{
    scaletype=0;
}

void Hist1dplot::showZones()
{
    peak1->setInterval(peak1LLD*c_k+c_q,peak1ULD*c_k+c_q);
    peak2->setInterval(peak2LLD*c_k+c_q,peak2ULD*c_k+c_q);
    plot->replot();
}

void Hist1dplot::showPeak1(double LLD, double ULD)
{
    peak1LLD=LLD;
    peak1ULD=ULD;
    showZones();
}

void Hist1dplot::showPeak2(double LLD, double ULD)
{
    peak2LLD=LLD;
    peak2ULD=ULD;
    showZones();
}

void Hist1dplot::setFull()
{
    //ToDo add store to 3D histogram or file or recalculate calibration
    finishtime=QDateTime::currentDateTime();
    QColor c(Qt::yellow);
    c.setAlpha(90);
    curve->setBrush(QBrush(c, Qt::Dense2Pattern));
    curve->setPen(c);
}

void Hist1dplot::setName(QString value)
{
    plot->setTitle(value);
}

void Hist1dplot::setId(int value)
{
    iD=value;
    emit logMessage(QString("[Hist1dplot-%1] setId called: iD=%2, initial c_k=%3, c_q=%4")
        .arg(iD)
        .arg(value)
        .arg(c_k, 0, 'f', 6)
        .arg(c_q, 0, 'f', 2));
    tm=settings.value("tm"+QString::number(iD),"100").toInt();
    sbTM->setValue(tm);
    peak1LLD=settings.value("Peak1LLD"+QString::number(iD),0).toDouble();
    peak2LLD=settings.value("Peak2LLD"+QString::number(iD),0).toDouble();
    peak1ULD=settings.value("Peak1ULD"+QString::number(iD),0).toDouble();
    peak2ULD=settings.value("Peak2ULD"+QString::number(iD),0).toDouble();
    p1max=settings.value("p1max"+QString::number(iD),0).toDouble();
    showZones();
}

void Hist1dplot::reset()
{
    starttime=QDateTime::currentDateTime();
    curve->setBrush(brush_run);
    livetime=0;
    p1counts=0;
    p2counts=0;   
    tmax=settings.value("tmax"+QString::number(iD),0).toDouble();
    m_lastData.clear();  // 清除保存的数据
    
    // 重置峰值位置索引
    m_im511 = -1;
    m_im1274 = -1;
    hidePeakInfo();  // 隐藏峰值信息标记
    
    // 重置峰值检测相关变量
    m_peakDetectionCount = 0;
    m_peaksStable = false;
    m_stableCount = 0;
    m_currentPeaks.clear();
    m_lastPeaks.clear();
}

void Hist1dplot::save(QString filename)
{
    saving=true;
    qDebug()<<"Save";   
    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)){qDebug()<<"Could not open file"<<filename;}
    QTextStream ts(&file);
    QFileInfo finfo(file);
    if(finfo.suffix()=="asc")
    {
     ts<<(int)livetime;
     ts<<"\n";
     ts<<(int)realtime;//"\n3600\n";
     ts<<"\n";
     for(int i=0;i<points.size();i++)
     {
        ts<<points.at(i).y()-1;
        ts<<"\n";
     }
    }else if(finfo.suffix()=="csv")
    {
        for(int i=0;i<points.size();i++)
        {
           ts<<i;
           ts<<",";
           ts<<(int)points.at(i).y()-1;
           ts<<"\n";
        }
    }else if(finfo.suffix()=="tka")
    {
        ts<<(int)livetime;
        ts<<"\n";
        ts<<(int)realtime;//"\n3600\n";
        ts<<"\n";
        for(int i=2;i<points.size();i++)
        {
           ts<<points.at(i).y()-1;
           ts<<"\n";
        }
    }else if(finfo.suffix()=="txt")
    {
        ts<<"-------------------------------------------\n";
        ts<<QStringLiteral(" Theremino_MCA - 脉冲高度直方图    \n");
        ts<<"-------------------------------------------\n";
        ts<<QStringLiteral("       开始时间: ");
        ts<<starttime.toString("yyyy/MM/dd hh:mm:ss");
        ts<<"\n";
        ts<<QStringLiteral("       总时间: ");
        ts<<realtime;
        ts<<QStringLiteral(" 秒\n");
        ts<<QStringLiteral("     总脉冲数: ");
        ts<<N;
        ts<<"\n";
        ts<<QStringLiteral("  每秒脉冲数: ");
        ts<<N/livetime;
        ts<<"\n";
        ts<<QStringLiteral("         采样率: 192000 Hz\n"); //Fake not sure if 20Mhz is possible
        ts<<QStringLiteral("最小能量: ");
        ts<<2.0*(m_LLD*c_k+c_q);
        ts<<"\n";
        ts<<QStringLiteral("通道倍增器: 1\n");
        ts<<"-------------------------------------------\n";
        ts<<QStringLiteral(" 能量(keV)    计数                     \n");
        ts<<"-------------------------------------------\n";
        for(int i=0;i<points.size();i++)
        {
          if(points.at(i).x()>=0){
           ts<<QString::number(points.at(i).x(),'f',1);
           ts<<",\t\t";
           ts<<points.at(i).y()-1;
           ts<<"\n";
          }
        }
    }else if(finfo.suffix()=="xml")
    {
        ts<<"<?xml version=\"1.0\"?>\n";
        ts<<"<ResultDataFile xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" ";
        ts<<"xmlns:xsd=\"http://www.w3.org/2001/XMLSchema\">\n";
        ts<<"  <FormatVersion>120920</FormatVersion>\n";
        ts<<"  <ResultDataList>\n";
        ts<<"    <ResultData>\n";
        ts<<"      <SampleInfo>\n";
        ts<<"        <Name />\n";
        ts<<"        <Location />\n";
        ts<<"        <Time>";
        ts<<QDateTime::currentDateTime().toString("yyyy-MM-ddTHH:MM:ss.z0000+01:00");
        ts<<"</Time>\n";
        ts<<"        <Weight>1</Weight>\n";
        ts<<"        <Volume>1</Volume>\n";
        ts<<"        <Note />\n";
        ts<<"      </SampleInfo>\n";
        ts<<"      <DeviceConfigReference>\n";
        ts<<"        <Name>QtCDB2</Name>\n";
        ts<<"        <Guid>5136f01e-58a5-483e-a331-d5a6ba5cdc7d</Guid>\n";
        ts<<"      </DeviceConfigReference>\n";
        ts<<"      <ROIConfigReference />\n";
        ts<<"      <BackgroundSpectrumFile />\n";
        ts<<"      <StartTime>";
        ts<<starttime.toString("yyyy-MM-ddTHH:MM:ss.z0000+01:00");
        ts<<"</StartTime>\n";
        ts<<"      <EndTime>";
        ts<<QDateTime::currentDateTime().toString("yyyy-MM-ddTHH:MM:ss.z0000+01:00");
        ts<<"</EndTime>\n";
        ts<<"      <PresetTime>";
        ts<<realtime;
        ts<<"</PresetTime>\n";
        ts<<"      <EnergySpectrum>\n";
        ts<<"        <NumberOfChannels>";
        ts<<points.size();
        ts<<"</NumberOfChannels>\n";
        ts<<"        <ChannelPitch>1.0</ChannelPitch>\n";
        ts<<"        <EnergyCalibration>\n";
        ts<<"          <PolynomialOrder>2</PolynomialOrder>\n";
        ts<<"          <Coefficients>\n";
        ts<<"            <Coefficient>";
        ts<<c_q;
        ts<<"</Coefficient>\n";
        ts<<"            <Coefficient>";
        ts<<c_k;
        ts<<"</Coefficient>\n";
        ts<<"            <Coefficient>0</Coefficient>\n";
        ts<<"          </Coefficients>\n";
        ts<<"        </EnergyCalibration>\n";
        ts<<"        <ValidPulseCount>";
        ts<<N;
        ts<<"</ValidPulseCount>\n";
        ts<<"        <TotalPulseCount>";
        ts<<N;
        ts<<"</TotalPulseCount>\n";
        ts<<"        <MeasurementTime>";
        ts<<realtime;
        ts<<"</MeasurementTime>\n";
        ts<<"        <NumberOfSamples>0</NumberOfSamples>\n";
        ts<<"        <Spectrum>\n";
        for(int i=0;i<points.size();i++)
        {
        ts<<"          <DataPoint>";
        ts<<points.at(i).y()-1;
        ts<<"</DataPoint>\n";
        }
        ts<<"        </Spectrum>\n";
        ts<<"      </EnergySpectrum>\n";
        ts<<"      <Visible>true</Visible>\n";
        ts<<"      <PulseCollection>\n";
        ts<<"        <Format>Base64 encoded binary</Format>\n";
        ts<<"        <Pulses />\n";
        ts<<"      </PulseCollection>\n";
        ts<<"    </ResultData>\n";
        ts<<"  </ResultDataList>\n";
        ts<<"</ResultDataFile>\n";
    }
    file.close();
    qDebug()<<"File "<<filename<<"saved";
    saving=false;
}

void Hist1dplot::save()
{
    saving=true;
    qDebug()<<"Save";
    QString filename=QFileDialog::getSaveFileName(
        this,
        QStringLiteral("保存光谱"),
        settings.value("workdir",".").toString()+"\\H"+QString::number(iD)+"_"+starttime.toString("yyMMddhhmm"),
        QStringLiteral("Theremino MCA文件 (*.txt);;ASC光谱文件 (*.asc);;BecqMoni CSV文件 (*.csv);;BecqMoni XML文件 (*.xml);;Canberra TKA文件 (*.tka *.TKA)")
    );
    save(filename);
}

void Hist1dplot::sendReset()
{
    emit doReset(iD);
    reset();
}

void Hist1dplot::switchLogLin()
{
    if(LogOn){
        plot->setAxisScaleEngine(QwtPlot::yLeft,new QwtLinearScaleEngine);
        LogOn=false;
        LogLin->setText(QStringLiteral("线性"));
    }else{
        plot->setAxisScaleEngine(QwtPlot::yLeft,new QwtLogScaleEngine);
        LogOn=true;
        LogLin->setText(QStringLiteral("对数"));
    }
}

void Hist1dplot::setP1max()
{
    p1max=settings.value("p1max"+QString::number(iD),0).toDouble();
    p1max=QInputDialog::getDouble(
        this,
        QStringLiteral("获取P1计数触发值"),
        QStringLiteral("P1最大值"),
        p1max,0,1e16
    );
    settings.setValue("p1max"+QString::number(iD),p1max);
}

void Hist1dplot::setTmax()
{
    tmax=settings.value("tmax"+QString::number(iD),0).toDouble();
    tmax=QInputDialog::getInt(
        this,
        QStringLiteral("获取自动保存时间（秒）"),
        QStringLiteral("最大时间"),
        tmax,0,2147483647
    );
    settings.setValue("tmax"+QString::number(iD),tmax);
}

void Hist1dplot::setBoff(bool value)
{
    BkgOff=value;
    sbTM->setHidden(!BkgOff);
    if(BkgOff)boff->setText(QStringLiteral("本底过滤开启"));
    else boff->setText(QStringLiteral("本底过滤关闭"));
}

void Hist1dplot::setTm(int value)
{
    tm=value;
}

void Hist1dplot::lcalib()
{
    c_k=settings.value("CK"+QString::number(iD)).toDouble();
    c_q=settings.value("CQ"+QString::number(iD)).toDouble();
    emit logMessage(QString("[Hist1dplot-%1] lcalib called: loaded c_k=%2, c_q=%3 from settings")
        .arg(iD)
        .arg(c_k, 0, 'f', 6)
        .arg(c_q, 0, 'f', 2));
    showZones();
    plot->axisAutoScale(QwtPlot::xBottom);
    plot->setAxisTitle(QwtPlot::xBottom, QStringLiteral("能量[keV]"));
    if (!m_lastData.isEmpty()) {
        emit logMessage(QString("[Hist1dplot-%1] Re-processing data after loading calibration (data size=%2)")
            .arg(iD)
            .arg(m_lastData.size()));
        showData(&m_lastData);  // 重新处理数据，使用加载的校准系数
        // 重新设置缩放基点，因为X轴坐标系统可能已改变（从道数变为能量值）
        d_zoomer->setZoomBase();
        emit logMessage(QString("[Hist1dplot-%1] Zoom base reset after loading calibration (X-axis coordinates updated)").arg(iD));
    } else {
        emit logMessage(QString("[Hist1dplot-%1] WARNING: No saved data to re-process after loading calibration, points.size()=%2")
            .arg(iD)
            .arg(points.size()));
        // 如果没有保存的数据，至少更新现有点的 X 坐标
        if (!points.isEmpty()) {
            for(int i = 0; i < points.size(); ++i) {
                points[i].setX(i * c_k + c_q);
            }
            curve->setSamples(points);
            plot->axisAutoScale(QwtPlot::xBottom);
            plot->updateAxes();
            plot->replot();
            // 重新设置缩放基点，因为X轴坐标系统已改变
            d_zoomer->setZoomBase();
            emit logMessage(QString("[Hist1dplot-%1] Updated existing points X coordinates with loaded calibration and reset zoom base").arg(iD));
        }
    }
}

void Hist1dplot::scalib()
{
    settings.setValue("CK"+QString::number(iD),c_k);
    settings.setValue("CQ"+QString::number(iD),c_q);
    emit logMessage(QString("[Hist1dplot-%1] scalib called: saved c_k=%2, c_q=%3 to settings")
        .arg(iD)
        .arg(c_k, 0, 'f', 6)
        .arg(c_q, 0, 'f', 2));
    // scalib 只是保存校准系数，不需要重新处理数据
}

void Hist1dplot::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        emit doubleClicked();  // 发出双击信号
    }
    QWidget::mouseDoubleClickEvent(event);
}

PeakInfo* Hist1dplot::findPeakAtX(double xValue)
{
    if (points.isEmpty()) {
        return nullptr;
    }
    
    if (c_k > 0 && c_q >= 0) {
        // 将能量值转换为道数
        int channel = (int)((xValue - c_q) / c_k + 0.5);
        if (m_im511 >= 0 && qAbs(channel - m_im511) < 50) {
            static PeakInfo peak511;
            peak511.channel = m_im511;
            peak511.energy = m_im511 * c_k + c_q;
            peak511.height = (m_im511 < points.size()) ? points[m_im511].y() : 0;
            peak511.leftEdge = qMax(0, m_im511 - 50);
            peak511.rightEdge = qMin((int)points.size() - 1, m_im511 + 50);
            peak511.fwhm = 100 * c_k;  // 估算值
            peak511.valid = true;
            return &peak511;
        }

        if (m_im1274 >= 0 && qAbs(channel - m_im1274) < 50) {
            static PeakInfo peak1274;
            peak1274.channel = m_im1274;
            peak1274.energy = m_im1274 * c_k + c_q;
            peak1274.height = (m_im1274 < points.size()) ? points[m_im1274].y() : 0;
            peak1274.leftEdge = qMax(0, m_im1274 - 50);
            peak1274.rightEdge = qMin((int)points.size() - 1, m_im1274 + 50);
            peak1274.fwhm = 100 * c_k;  // 估算值
            peak1274.valid = true;
            return &peak1274;
        }
    } else if (m_im511 >= 0 || m_im1274 >= 0) {
        // 未校准，使用道数直接比较
        int channel = (int)(xValue + 0.5);
        
        if (m_im511 >= 0 && qAbs(channel - m_im511) < 50) {
            static PeakInfo peak511;
            peak511.channel = m_im511;
            peak511.energy = m_im511;
            peak511.height = (m_im511 < points.size()) ? points[m_im511].y() : 0;
            peak511.leftEdge = qMax(0, m_im511 - 50);
            peak511.rightEdge = qMin((int)points.size() - 1, m_im511 + 50);
            peak511.fwhm = 100;
            peak511.valid = true;
            return &peak511;
        }
        
        if (m_im1274 >= 0 && qAbs(channel - m_im1274) < 50) {
            static PeakInfo peak1274;
            peak1274.channel = m_im1274;
            peak1274.energy = m_im1274;
            peak1274.height = (m_im1274 < points.size()) ? points[m_im1274].y() : 0;
            peak1274.leftEdge = qMax(0, m_im1274 - 50);
            peak1274.rightEdge = qMin((int)points.size() - 1, m_im1274 + 50);
            peak1274.fwhm = 100;
            peak1274.valid = true;
            return &peak1274;
        }
    }
    
    // 如果没有找到已知峰值，检查检测到的峰值列表
    for (int i = 0; i < m_currentPeaks.size(); ++i) {
        PeakInfo& peak = m_currentPeaks[i];
        if (!peak.valid) continue;
        
        double peakLeft = (c_k > 0) ? (peak.leftEdge * c_k + c_q) : peak.leftEdge;
        double peakRight = (c_k > 0) ? (peak.rightEdge * c_k + c_q) : peak.rightEdge;
        
        // 判断X坐标是否在峰值范围内
        if (xValue >= peakLeft && xValue <= peakRight) {
            return &peak;
        }
    }
    
    return nullptr;
}

// 显示峰值信息
void Hist1dplot::showPeakInfo(double xValue)
{
    PeakInfo* peak = findPeakAtX(xValue);
    if (!peak || !peak->valid) {
        hidePeakInfo();
        return;
    }
    
    // 构建峰值信息文本
    QString infoText;
    if (c_k > 0) {
        // 已校准，显示能量信息
        QString peakName = "";
        if (peak->channel == m_im511 && m_im511 >= 0) {
            peakName = "511 keV";
        } else if (peak->channel == m_im1274 && m_im1274 >= 0) {
            peakName = "1274 keV";
        }
        
        if (!peakName.isEmpty()) {
            infoText = QString("峰值: %1\n"
                              "能量: %2 keV\n"
                              "道数: %3\n"
                              "计数: %4\n"
                              "FWHM: %5 keV")
                .arg(peakName)
                .arg(peak->energy, 0, 'f', 2)
                .arg(peak->channel)
                .arg(peak->height, 0, 'f', 0)
                .arg(peak->fwhm, 0, 'f', 2);
        } else {
            infoText = QString("峰值信息:\n"
                              "能量: %1 keV\n"
                              "道数: %2\n"
                              "计数: %3\n"
                              "FWHM: %4 keV")
                .arg(peak->energy, 0, 'f', 2)
                .arg(peak->channel)
                .arg(peak->height, 0, 'f', 0)
                .arg(peak->fwhm, 0, 'f', 2);
        }
    } else {
        // 未校准，只显示道数信息
        infoText = QString("峰值信息:\n"
                          "道数: %1\n"
                          "计数: %2\n"
                          "FWHM: %3 道")
            .arg(peak->channel)
            .arg(peak->height, 0, 'f', 0)
            .arg(peak->fwhm, 0, 'f', 1);
    }
    
    // 设置标记位置和标签
    double peakHeight = (peak->channel < points.size()) ? points[peak->channel].y() : peak->height;
    double peakX = (c_k > 0) ? peak->energy : peak->channel;
    
    d_peakMarker->setValue(peakX, peakHeight);
    QwtText label(infoText);
    label.setBackgroundBrush(QBrush(QColor(255, 255, 200, 230)));  // 浅黄色背景，半透明
    label.setColor(Qt::black);
    label.setFont(QFont("Arial", 9, QFont::Normal));
    label.setBorderRadius(5);
    d_peakMarker->setLabel(label);
    d_peakMarker->setVisible(true);
    m_peakMarkerVisible = true;
    
    plot->replot();
}

void Hist1dplot::hidePeakInfo()
{
    if (m_peakMarkerVisible) {
        d_peakMarker->setVisible(false);
        m_peakMarkerVisible = false;
        plot->replot();
    }
}

void Hist1dplot::onPickerMoved(const QPointF& pos)
{
    if (points.isEmpty()) {
        hidePeakInfo();
        return;
    }
    
    double xValue = pos.x();
    
    // 检查是否在数据范围内
    double minX = points.first().x();
    double maxX = points.last().x();
    if (xValue < minX || xValue > maxX) {
        hidePeakInfo();
        return;
    }
    
    // 显示峰值信息
    showPeakInfo(xValue);
}
