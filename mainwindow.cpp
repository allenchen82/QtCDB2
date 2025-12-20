#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <qfiledialog.h>
#include <QDebug>
#include <QDate>
#include <QInputDialog>
#include <QThread>
#include <QMessageBox>
#include "sotosleep.h"
#include "calibdialog.h"
#include "temperaturewidget.h"
#include <QCoreApplication>
#include <QDir>
#include <QTextCursor>
#include <cmath>

//#pragma execution_character_set("utf-8")

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
//#ifdef _WIN32
//    QSettings wsettings(QSettings::UserScope,"Microsoft", "Windows");
//    wsettings.beginGroup("CurrentVersion/Explorer/Shell Folders");
//    QString wdir=settings.value("Personal").toString();
//    workdir=settings.value("workdir",wdir).toString();
//#else
    workdir=settings.value("workdir","~/Documents").toString();
//#endif
    filebase=settings.value("filebase","Undefined").toString();
    InputDisplay=settings.value("InputDisplay",1).toInt();
    ui->setupUi(this);

    initLogDir();
    
    // Read UI and file logging switches (compatible with old key loggingEnabled)
    bool legacyLogging = settings.value("loggingEnabled", true).toBool();
    m_uiLoggingEnabled   = settings.value("uiLoggingEnabled",   legacyLogging).toBool();
    m_fileLoggingEnabled = settings.value("fileLoggingEnabled", legacyLogging).toBool();
    
    // Initialize log category switches (read from settings, default all enabled)
    // But can pre-disable high-frequency logs to improve performance while keeping logs needed for optimize mode debugging
    for(int i = 0; i < LogCategoryCount; i++) {
        LogCategory cat = static_cast<LogCategory>(i);
        QString key = QString("logCategory_%1").arg(i);
        bool defaultEnabled = true;
        
        // Disable high-frequency logs to improve performance, but keep logs needed for optimize mode debugging
        if(cat == LogDisplay) {
            defaultEnabled = false;  // Disable detailed display logs (TrapezoidDisplay point-by-point logs)
        } else if(cat == LogTrapezoid) {
            defaultEnabled = false;  // Disable detailed trapezoid filter logs (real-time filter point-by-point logs)
        } else if(cat == LogHistogram) {
            defaultEnabled = false;  // Disable detailed histogram logs (largest volume, ~54K lines)
        } else if(cat == LogShapeDetect) {
            defaultEnabled = false;  // Disable shape detection logs (high frequency but not essential)
        }
        // LogMainWindow, LogOptimize, LogADC, LogGeneral remain enabled (for optimize mode debugging)
        
        m_categoryEnabled[cat] = settings.value(key, defaultEnabled).toBool();
    }
    
    setAllCategoriesEnabled(false);  // 关闭所有

    setCategoryEnabled(LogOptimize, true);
    setCategoryEnabled(LogMainWindow, true);
    setCategoryEnabled(LogADC, true);
    setCategoryEnabled(LogGeneral, true);

    setCategoryEnabled(LogHistogram, true);
    setCategoryEnabled(LogDisplay, false);
    setCategoryEnabled(LogTrapezoid, false);
    setCategoryEnabled(LogShapeDetect, false);

    //bool enabled = isCategoryEnabled(LogOptimize);

    // Force file logging only, disable UI logging
    setUiLoggingEnabled(false);
    setFileLoggingEnabled(false);
    
    // 初始化负能量过滤开关（从设置读取，默认启用）
    bool filterNegativeEnergy = settings.value("filterNegativeEnergy", true).toBool();
    histpr.setFilterNegativeEnergy(filterNegativeEnergy);

    setFilterNegativeEnergy(true);
    addLog("[MainWindow] Application started", LogMainWindow);
    //////////////////按钮区域
    //menu区域
    ui->menuFile->setTitle(QStringLiteral("文件"));
    ui->actionOpen->setText(QStringLiteral("打开"));
    ui->actionQuit->setText(QStringLiteral("退出"));
    ui->actionWorking_Directory->setText(QStringLiteral("工作目录"));
    ui->menuSetup->setTitle(QStringLiteral("设置"));
    ui->actionCalibration->setText(QStringLiteral("校准"));
    ui->actionTrapFilter->setText(QStringLiteral("滤波"));
    ui->actionLoad_Settings->setText(QStringLiteral("加载设置"));
    ui->actionSave_settings->setText(QStringLiteral("保存设置"));
    ui->menuHelp->setTitle(QStringLiteral("帮助"));
    ui->actionAbout->setText(QStringLiteral("关于"));
    ui->actionAbout_Qt->setText(QStringLiteral("关于Qt"));
    ui->actionAbout_Qwt->setText(QStringLiteral("关于Qwt"));
    ui->actionReset->setText(QStringLiteral("重置"));
    ui->actionRun->setText(QStringLiteral("运行"));
    ui->actionStop->setText(QStringLiteral("停止"));
    //Label界面区域--左侧
    ui->label->setText(QStringLiteral("样品"));
    ui->Clear->setText(QStringLiteral("清除缓冲区"));
    ui->etime->setText(QStringLiteral("已用时间"));
    ui->label_18->setText(QStringLiteral("等待..."));
    ui->lblCntTot->setText(QStringLiteral("总计数"));
    ui->vCountslb->setText(QStringLiteral("等待..."));
    ui->lblCntMax->setText(QStringLiteral("峰值计数"));
    ui->vCountsMaxlb->setText(QStringLiteral("等待..."));
    ui->label_22->setText(QStringLiteral("511区域计数"));
    ui->v511counts->setText(QStringLiteral("等待..."));
    ui->label_17->setText(QStringLiteral("缓冲区剩余时间"));
    ui->vBFtime->setText(QStringLiteral("等待..."));
    ui->Lbl511cntrate->setText(QStringLiteral("计数率"));
    ui->v511lb->setText(QStringLiteral("等待..."));
    ui->label_11->setText(QStringLiteral("符合率"));
    ui->vCoinc->setText(QStringLiteral("等待..."));
    ui->label_10->setText(QStringLiteral("已过滤"));
    ui->vSHPfiltlb->setText(QStringLiteral("等待..."));
    ui->label_19->setText(QStringLiteral("平均计数率"));
    ui->vAvgCountrate->setText(QStringLiteral("等待..."));
    ui->label_23->setText(QStringLiteral("511平均计数率"));
    ui->v511AvgCnt->setText(QStringLiteral("等待..."));
    ui->label_20->setText(QStringLiteral("峰值计数率"));
    ui->vPcountrate->setText(QStringLiteral("等待..."));
    ui->label_12->setText(QStringLiteral("半高宽"));
    ui->vFWHM->setText(QStringLiteral("等待..."));
    ////////////////////////////////
    ui->label_13->setText(QStringLiteral("分辨率[Kev/通道]"));
    ui->label_15->setText(QStringLiteral("缓冲区大小"));
    ui->label_21->setText(QStringLiteral("采样率"));
    //ui->vAvgCountrate->setText(QStringLiteral("等待..."));
    ///////////////////////////////
    ui->label_24->setText(QStringLiteral("保存条件"));
    ui->label_25->setText(QStringLiteral("511区域计数"));
    ui->lb_countsEnd->setText(QStringLiteral("完成"));
    ui->label_26->setText(QStringLiteral("时间[小时]"));
    ui->lb_finishTime->setText(QStringLiteral("完成"));
    ////////////////////////////////
    ui->label_16->setText(QStringLiteral("滤波器设置"));
    ui->label_28->setText(QStringLiteral("低位鉴别器"));
    ui->label_8->setText(QStringLiteral("平顶噪声"));
    ui->label_14->setText(QStringLiteral("符合时间:"));
    ui->label_4->setText(QStringLiteral("左通道衰减时间:"));
    ui->label_5->setText(QStringLiteral("右通道衰减时间:"));
    ui->label_27->setText(QStringLiteral("右基线恢复"));
    ui->label_7->setText(QStringLiteral("左基线恢复"));
    //中间区域
    /*ui->tab->setWindowTitle(QStringLiteral("二维图"));
    ui->tab_2->setWindowTitle(QStringLiteral("温度"));
    ui->tab_3->setWindowTitle(QStringLiteral("一维图"));
    ui->tab_4->setWindowTitle(QStringLiteral("日志"));
    ui->tab_5->setWindowTitle(QStringLiteral("示波器"));
    ui->tab_6->setWindowTitle(QStringLiteral("死时间"));*/
    ui->plotHist->setTabText(0, QStringLiteral("示波器"));
    ui->plotHist->setTabText(1, QStringLiteral("一维图"));
    ui->plotHist->setTabText(2, QStringLiteral("二维图"));
    ui->plotHist->setTabText(3, QStringLiteral("日志"));
    ui->plotHist->setTabText(4, QStringLiteral("死时间"));
    ui->plotHist->setTabText(5, QStringLiteral("温度"));
    ui->label_2->setText(QStringLiteral("存储"));
    ui->label_3->setText(QStringLiteral("X轴缩放"));
    ui->label_6->setText(QStringLiteral("偏移"));
    ui->laCR->setText(QStringLiteral("右侧计数"));
    ui->laCL->setText(QStringLiteral("左侧计数"));
    ui->laCC->setText(QStringLiteral("符合计数"));
    //QCombox设置
    ui->cbInputDisplay->clear();
    ui->cbInputDisplay->setItemText(0, QStringLiteral("梯形滤波"));
    ui->cbInputDisplay->setItemText(1, QStringLiteral("快速滤波"));
    ui->cbInputDisplay->setItemText(2, QStringLiteral("输入脉冲"));
    ui->cbInputDisplay->setItemText(3, QStringLiteral("平均基线IP"));
    ui->cbInputDisplay->setItemText(4, QStringLiteral("归一化梯形滤波"));
    ui->cbInputDisplay->setItemText(5, QStringLiteral("IP+快速滤波"));
    ui->cbInputDisplay->setItemText(6, QStringLiteral("梯形+时间"));
    ui->cbInputDisplay->setItemText(7, QStringLiteral("输入脉冲10倍时间"));
    ui->cbInputDisplay->setCurrentText(QStringLiteral("输入显示"));
    // 初始化优化按钮状态
    ui->btnOptimizeWaveform->setEnabled(true);
    ui->btnStopOptimize->setEnabled(false);
    // 初始化平顶宽度计算方式复选框（默认使用固定值）
    bool useFixed = settings.value("useFixedFlatWidth", true).toBool();
    ui->cbUseFixedFlatWidth->setChecked(useFixed);
    // 立即发送信号，确保AdlinkADC初始化时使用正确的设置
    emit setUseFixedFlatWidth(useFixed);
    // 初始化平顶宽度计算方式复选框（默认使用固定值）
    ui->cbUseFixedFlatWidth->setChecked(settings.value("useFixedFlatWidth", true).toBool());
    //////////////////
    ui->leFilebase->setText(filebase);
    ui->histLeft->setTitle("Left");
    ui->histLeft->setId(0);
    ui->histRight->setTitle("Right");
    ui->histRight->setId(1);
    ui->plot511->setTitle("511keV");
    ui->plotAll->setTitle("0-2MeV");
    ui->v511res->setText(settings.value("resolution").toString()+"keV");
    buffsize=settings.value("BuffSize",1000000).toInt();
    ui->vBufferSize->setText(QString::number(buffsize));
    ui->vSR->setText(QString::number(60/settings.value("sampintrv",3).toInt())+" MSps");
    ui->dialSlevel->setValue(settings.value("corr",1).toInt());
    ui->dial->setValue(settings.value("hgain",50).toInt());
    ui->dial_2->setValue(settings.value("hoffset",40).toInt());
    ui->sbFilt->setValue(settings.value("filt",10).toInt());

    connect(ui->sbLLD,SIGNAL(valueChanged(int)),ui->wB1L,SLOT(setLLD(int)));
    connect(ui->sbLLD,SIGNAL(valueChanged(int)),ui->wB1R,SLOT(setLLD(int)));
    connect(ui->sbLLD,SIGNAL(valueChanged(int)),ui->wH1L,SLOT(setLLD(int)));
    connect(ui->sbLLD,SIGNAL(valueChanged(int)),ui->wH1R,SLOT(setLLD(int)));
    ui->sbLLD->setValue(settings.value("LLD",200).toInt());    
    ui->sbTauL->setValue(settings.value("TauL",2700.0).toDouble());
    ui->sbTauR->setValue(settings.value("TauR",2700.0).toDouble());
    ui->dsbL_BLR->setValue(settings.value("lBLR",1.0).toDouble());
    ui->dsbR_BLR->setValue(settings.value("rBLR",1.0).toDouble());
    for(int i=1;i<21;i++)
    {
        ui->cbCoincTime->addItem(QString::number(i*1000*settings.value("sampintrv",3).toDouble()/60.0)+"ns");
    }
    ui->cbCoincTime->setCurrentIndex(settings.value("coincTime",3).toInt()-1);
    ui->cbInputDisplay->setCurrentIndex(InputDisplay);
    //this->setWindowTitle("QtCDB2 - "+workdir+" - "+filebase); 
    this->setWindowTitle(QStringLiteral("QtCDB2"));
    cADCthread = new QThread(this);
   // cBufthread = new QThread(this);

    cHistproducer = new QThread(this);

    connect(this,SIGNAL(coincTimeChanged(int)),&adlink,SLOT(setCoincTime(int)),Qt::DirectConnection);
    connect(cADCthread,SIGNAL(started()),&adlink, SLOT(doFilter()));
    connect(&adlink, SIGNAL(workFinished()),cADCthread,SLOT(quit()),Qt::DirectConnection);

    //
    connect(&adlink, SIGNAL(logMessage(QString)), this, SLOT(addLog(QString)));

    connect(cHistproducer,SIGNAL(started()),&histpr, SLOT(dohistogram()));
    connect(&histpr,SIGNAL(workFinished()),cHistproducer,SLOT(quit()),Qt::DirectConnection);
    connect(cHistproducer,SIGNAL(finished()),cHistproducer, SLOT(deleteLater()));

    stopky= new QTimer(this);
    buf = new cbuffer(this);

    connect (buf,SIGNAL(switchbuffers()),&adlink,SLOT(switchbuffers()),Qt::DirectConnection);
    connect (stopky,SIGNAL(timeout()),&adlink,SLOT(restetCount()),Qt::DirectConnection);
    connect (stopky,SIGNAL(timeout()),this,SLOT(showTime()));
    connect (&adlink,SIGNAL(counts(int)),this,SLOT(setCountratelbl(int)));
    connect (&adlink,SIGNAL(allcounts(double)),this,SLOT(setCountslbl(double)));
    connect (&adlink,SIGNAL(sopimp(int)),this,SLOT(setvCoinc(int)));
    connect (&adlink,SIGNAL(leftCount(int)),this,SLOT(showLC(int)));
    connect (&adlink,SIGNAL(rightCount(int)),this,SLOT(showRC(int)));
    connect (&adlink,SIGNAL(coincCount(int)),this,SLOT(showCC(int)));

    connect (&histpr, SIGNAL(sendInMax(long)),this,SLOT(setvCountInMax(long)));
    connect (&histpr, SIGNAL(send511counts(double)),this,SLOT(setv511Counts(double)));
    connect (&histpr, SIGNAL(sendFWHM(double)),this, SLOT(setvFWHM(double)));
    connect (&adlink,SIGNAL(allcounts(double)),this, SLOT(setvSbfTime(double)));
    connect (&adlink,SIGNAL(sendstatus(QString)),ui->statusBar,SLOT(showMessage(QString)));
    connect (&histpr,SIGNAL(sendstatus(QString)),this,SLOT(addLog(QString)));
    connect(buf, SIGNAL(logMessage(QString)), this, SLOT(addLog(QString)));
    connect (&adlink,SIGNAL(energyLR(double,double)),buf,SLOT(insertE(double,double)));

    connect (buf,SIGNAL(cap(int)),ui->bufprogress,SLOT(setValue(int)));
    connect (buf,SIGNAL(sendData(QVector<Energy>,Energy,Energy)),&histpr,SLOT(processdata(QVector<Energy>,Energy,Energy)),Qt::DirectConnection);
    connect (&adlink,SIGNAL(resetH1LR()),ui->wH1L,SLOT(reset()));
    connect (&adlink,SIGNAL(resetH1LR()),ui->wH1R,SLOT(reset()));
    connect (&adlink,SIGNAL(resetH1LR()),ui->wH1Sum,SLOT(reset()));  // 新增：重置叠加图
    connect (&adlink,SIGNAL(resetH1LR()),this,SLOT(onResetH1LR()));  // 新增：清除数据缓存
    connect (&adlink,SIGNAL(sendCalib1(double,double,double,double)),ui->wH1L,SLOT(setFull()));
    connect (&adlink,SIGNAL(sendCalib1(double,double,double,double)),ui->wH1R,SLOT(setFull()));
    //connect (&adlink, SIGNAL(resetH1LR()),buf,SLOT(switchThem()),Qt::DirectConnection);

    connect (&histpr, SIGNAL(sendhist2d511(Histogram2D*)),ui->plot511,SLOT(showData(Histogram2D*)));
    connect (&histpr, SIGNAL(sendhist2dAll(Histogram2D*)),ui->plotAll,SLOT(showData(Histogram2D*)));
    // 暂时禁用自动保存，避免 saveHist() 同步文件写入阻塞 histproducer 线程
    // connect (&histpr, SIGNAL(sendhist2d511(Histogram2D*)),this,SLOT(saveHist(Histogram2D*)));
    // connect (&histpr, SIGNAL(sendhist2dAll(Histogram2D*)),this,SLOT(saveHist(Histogram2D*)));
    // 连接二维图的日志信号
    connect(ui->plot511, SIGNAL(logMessage(QString)), this, SLOT(addLog(QString)));
    connect(ui->plotAll, SIGNAL(logMessage(QString)), this, SLOT(addLog(QString)));
    connect (&adlink, SIGNAL(sendHistL(chhist2d*)),ui->histLeft,SLOT(showData(chhist2d*)));
    connect (&adlink, SIGNAL(sendHistR(chhist2d*)),ui->histRight,SLOT(showData(chhist2d*)));    

    // 左右一致：显示完成后触发定期清空，避免累计过大导致色阶“冻结”
    connect (ui->histLeft, SIGNAL(dataOK()),&adlink,SLOT(clearhistL()),Qt::DirectConnection);
    connect (ui->histRight, SIGNAL(dataOK()),&adlink,SLOT(clearhistR()),Qt::DirectConnection);
    connect(this,SIGNAL(resetScopeZoom()),ui->histLeft,SLOT(resetZoom()));
    connect(this,SIGNAL(resetScopeZoom()),ui->histRight,SLOT(resetZoom()));
    connect(this, SIGNAL(correct(int)),&adlink,SLOT(correctT(int)),Qt::DirectConnection);
    connect(this,SIGNAL(gain(int)),&adlink,SLOT(hgain(int)),Qt::DirectConnection);
    connect(this, SIGNAL(offset(int)),&adlink,SLOT(hoffset(int)),Qt::DirectConnection);
    connect(this,SIGNAL(LLD(int)),&adlink,SLOT(setLLD(int)),Qt::DirectConnection);   
    connect(ui->dsbL_BLR,SIGNAL(valueChanged(double)),&adlink,SLOT(setL_BLR(double)),Qt::DirectConnection);
    connect(ui->dsbR_BLR,SIGNAL(valueChanged(double)),&adlink,SLOT(setR_BLR(double)),Qt::DirectConnection);
    connect(this,SIGNAL(filt(int)),&adlink,SLOT(setFilt(int)),Qt::DirectConnection);
    connect(this,SIGNAL(sendInputDisplay(int)),&adlink,SLOT(setInputDisplay(int)),Qt::DirectConnection);
    connect(this,SIGNAL(setOptimizeMode(bool)),&adlink,SLOT(setOptimizeMode(bool)),Qt::DirectConnection);
    connect(this,SIGNAL(setUseFixedFlatWidth(bool)),&adlink,SLOT(setUseFixedFlatWidth(bool)),Qt::DirectConnection);
    connect(ui->cbUseFixedFlatWidth, &QCheckBox::toggled, this, &MainWindow::on_cbUseFixedFlatWidth_toggled);
    connect(&adlink,SIGNAL(filtered(int)),this,SLOT(setFiltlb(int)),Qt::DirectConnection);
    connect(&adlink,SIGNAL(sendCalib1(double,double,double,double)),&histpr,SLOT(setCalib1(double,double,double,double)),Qt::DirectConnection);
    ui->wH1L->setId(0);
    ui->wH1R->setId(1);
    ui->wB1L->setId(2);
    ui->wB1R->setId(3);
    ui->wH1Sum->setId(4);
    ui->wB1Diff->setId(5);

    ui->wH1L->setName(QStringLiteral("左通道能量谱"));
    ui->wH1R->setName(QStringLiteral("右通道能量谱"));
    ui->wB1L->setName(QStringLiteral("左通道基线谱"));
    ui->wB1R->setName(QStringLiteral("右通道基线谱"));
    ui->wH1Sum->setName(QStringLiteral("能量叠加图"));
    ui->wB1Diff->setName(QStringLiteral("能量差值图"));

    // 初始化数据缓存标志
    m_h1lDataValid = false;
    m_h1rDataValid = false;
    m_b1lDataValid = false;
    m_b1rDataValid = false;
    
    // 初始化校准参数标志
    m_h1lCalib_k = 0.0;
    m_h1lCalib_q = 0.0;
    m_h1lCalib_v_k = 0.0;
    m_h1lCalib_v_q = 0.0;
    m_h1rCalib_k = 0.0;
    m_h1rCalib_q = 0.0;
    m_h1rCalib_v_k = 0.0;
    m_h1rCalib_v_q = 0.0;
    m_h1lCalibrated = false;
    m_h1rCalibrated = false;
    
    m_zoomDialog = nullptr;
    m_currentZoomDialogType = -1;  // 无对话框打开（-1=无, 0=H1L, 1=H1R, 2=B1L, 3=B1R, 4=H1Sum, 5=B1Diff）

    bool conn1 = connect(&adlink,SIGNAL(rightHist(QVector<double>*)),ui->wH1R,SLOT(showData(QVector<double>*)));
    bool conn2 = connect(&adlink,SIGNAL(leftHist(QVector<double>*)),ui->wH1L,SLOT(showData(QVector<double>*)));
    bool conn3 = connect(&adlink,SIGNAL(rightBHist(QVector<double>*)),ui->wB1R,SLOT(showData(QVector<double>*)));
    bool conn4 = connect(&adlink,SIGNAL(leftBHist(QVector<double>*)),ui->wB1L,SLOT(showData(QVector<double>*)));
    
    // 新增：连接到自定义槽函数，用于计算叠加和差值
    connect(&adlink,SIGNAL(leftHist(QVector<double>*)),this,SLOT(onLeftHistData(QVector<double>*)));
    connect(&adlink,SIGNAL(rightHist(QVector<double>*)),this,SLOT(onRightHistData(QVector<double>*)));
    connect(&adlink,SIGNAL(leftBHist(QVector<double>*)),this,SLOT(onLeftBHistData(QVector<double>*)));
    connect(&adlink,SIGNAL(rightBHist(QVector<double>*)),this,SLOT(onRightBHistData(QVector<double>*)));
    bool conn5 = connect(&adlink,SIGNAL(DTHist(QVector<double>*)),ui->wDT,SLOT(showData(QVector<double>*)));
    
    // 连接 Hist1dplot 的 logMessage 信号到 MainWindow::addLog
    connect(ui->wH1L, SIGNAL(logMessage(QString)), this, SLOT(addLog(QString)));
    connect(ui->wH1R, SIGNAL(logMessage(QString)), this, SLOT(addLog(QString)));
    // 连接一维图校准参数变化信号，用于更新二维图的校准参数（c_k/c_q用于通道→能量，v_k/v_q用于原始值→能量）
    connect(ui->wH1L, SIGNAL(calibrationChanged(double,double,double,double)), this, SLOT(onH1LCalibrationChanged(double,double,double,double)));
    connect(ui->wH1R, SIGNAL(calibrationChanged(double,double,double,double)), this, SLOT(onH1RCalibrationChanged(double,double,double,double)));
    connect(ui->wB1L, SIGNAL(logMessage(QString)), this, SLOT(addLog(QString)));
    connect(ui->wB1R, SIGNAL(logMessage(QString)), this, SLOT(addLog(QString)));
    connect(ui->wH1Sum, SIGNAL(logMessage(QString)), this, SLOT(addLog(QString)));
    connect(ui->wB1Diff, SIGNAL(logMessage(QString)), this, SLOT(addLog(QString)));
    connect(ui->wDT, SIGNAL(logMessage(QString)), this, SLOT(addLog(QString)));
    connect(ui->wH1L, SIGNAL(doubleClicked()), this, SLOT(onWH1LDoubleClicked()));
    connect(ui->wH1R, SIGNAL(doubleClicked()), this, SLOT(onWH1RDoubleClicked()));
    connect(ui->wB1L, SIGNAL(doubleClicked()), this, SLOT(onWB1LDoubleClicked()));
    connect(ui->wB1R, SIGNAL(doubleClicked()), this, SLOT(onWB1RDoubleClicked()));
    connect(ui->wH1Sum, SIGNAL(doubleClicked()), this, SLOT(onWH1SumDoubleClicked()));
    connect(ui->wB1Diff, SIGNAL(doubleClicked()), this, SLOT(onWB1DiffDoubleClicked()));
    
    addLog("[Histogram] Hist1D signal-slot connections established", LogHistogram);
    addLog(QString("[Histogram] leftHist -> wH1L: %1").arg(conn2 ? "SUCCESS" : "FAILED"), LogHistogram);
    addLog(QString("[Histogram] rightHist -> wH1R: %1").arg(conn1 ? "SUCCESS" : "FAILED"), LogHistogram);
    addLog(QString("[Histogram] leftBHist -> wB1L: %1").arg(conn4 ? "SUCCESS" : "FAILED"), LogHistogram);
    addLog(QString("[Histogram] rightBHist -> wB1R: %1").arg(conn3 ? "SUCCESS" : "FAILED"), LogHistogram);
    addLog(QString("[Histogram] DTHist -> wDT: %1").arg(conn5 ? "SUCCESS" : "FAILED"), LogHistogram);


    connect(&adlink,SIGNAL(sendBufferTime(double)),ui->wH1R,SLOT(setBufferTime(double)));
    connect(&adlink,SIGNAL(sendBufferTime(double)),ui->wH1L,SLOT(setBufferTime(double)));
    connect(&adlink,SIGNAL(sendBufferTime(double)),ui->wB1R,SLOT(setBufferTime(double)));
    connect(&adlink,SIGNAL(sendBufferTime(double)),ui->wB1L,SLOT(setBufferTime(double)));
    connect(&adlink,SIGNAL(sendBufferTime(double)),ui->wH1Sum,SLOT(setBufferTime(double)));
    connect(&adlink,SIGNAL(sendBufferTime(double)),ui->wB1Diff,SLOT(setBufferTime(double)));
    connect(&adlink,SIGNAL(sendBufferTime(double)),ui->wDT,SLOT(setBufferTime(double)));

    connect(ui->wH1L,SIGNAL(doReset(int)),&adlink,SLOT(myReset(int)),Qt::DirectConnection);
    connect(ui->wH1R,SIGNAL(doReset(int)),&adlink,SLOT(myReset(int)),Qt::DirectConnection);
    connect(ui->wB1L,SIGNAL(doReset(int)),&adlink,SLOT(myReset(int)),Qt::DirectConnection);
    connect(ui->wB1R,SIGNAL(doReset(int)),&adlink,SLOT(myReset(int)),Qt::DirectConnection);
    connect(ui->wDT,SIGNAL(doReset(int)),&adlink,SLOT(myReset(int)),Qt::DirectConnection);
    connect(this,SIGNAL(ScopeOn(bool)),&adlink,SLOT(ScopeOn(bool)),Qt::DirectConnection);
    adlink.initADC();
    //stopky->start(1000);
    adlink.moveToThread(cADCthread);
    histpr.moveToThread(cHistproducer);
    cADCthread->start();
    cHistproducer->start();
    start=QDateTime::currentMSecsSinceEpoch();
    avgcnt=1;

    cl_counter=0;
    saveHourCounter=0;
    saveCountsCounter=0;
    saveHours=settings.value("saveHours",24).toInt();
    saveCounts=settings.value("saveCounts",1e8).toDouble();
    ui->sbSaveCounts->setValue(saveCounts);
    ui->sbSaveHours->setValue(saveHours);
    nScounts=0;
    nShours=0;
    oldCounts=0;
    LC=0;
    RC=0;
    CC=0;
    cps511=0;
    calibDialog=new CalibDialog(this);
    connect(calibDialog,SIGNAL(peak1L(double,double)),ui->wH1L,SLOT(showPeak1(double,double)));
    connect(calibDialog,SIGNAL(peak2L(double,double)),ui->wH1L,SLOT(showPeak2(double,double)));
    connect(calibDialog,SIGNAL(peak1R(double,double)),ui->wH1R,SLOT(showPeak1(double,double)));
    connect(calibDialog,SIGNAL(peak2R(double,double)),ui->wH1R,SLOT(showPeak2(double,double)));
    connect(calibDialog,SIGNAL(peak1L(double,double)),ui->wB1L,SLOT(showPeak1(double,double)));
    connect(calibDialog,SIGNAL(peak2L(double,double)),ui->wB1L,SLOT(showPeak2(double,double)));
    connect(calibDialog,SIGNAL(peak1R(double,double)),ui->wB1R,SLOT(showPeak1(double,double)));
    connect(calibDialog,SIGNAL(peak2R(double,double)),ui->wB1R,SLOT(showPeak2(double,double)));

    connect(calibDialog,SIGNAL(bL(double,double)),ui->histLeft,SLOT(moveBaseline(double,double)));
    connect(calibDialog,SIGNAL(bR(double,double)),ui->histRight,SLOT(moveBaseline(double,double)));
    twidget=new temperatureWidget(this);
    ui->vlTemperature->addWidget(twidget);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    settings.setValue("geometry",saveGeometry());
    settings.setValue("windowState",saveState());
    addLog("[MainWindow] closeEvent called", LogMainWindow);
    QMainWindow::closeEvent(event);
}

void MainWindow::readSettings()
{
    restoreGeometry(settings.value("geometry").toByteArray());
    restoreState(settings.value("windowState").toByteArray());
}

// 初始化日志文件夹：项目启动根目录下的 log 文件夹（如 D:\NewQTCdb2\log）
void MainWindow::initLogDir()
{
    // 1. 获取项目启动根目录（即 exe 所在目录）
    QString appRootPath = QCoreApplication::applicationDirPath();
    // 2. 拼接日志文件夹路径（根目录 + /log）
    m_logDirPath = appRootPath + "/log";
    // 3. 检查文件夹是否存在，不存在则创建
    QDir logDir(m_logDirPath);
    if (!logDir.exists())
    {
        bool createOk = logDir.mkpath(m_logDirPath); // 创建多级目录（若需）
        if (createOk)
        {
            qDebug() << "[Log initialization] Log folder created successfully:" << m_logDirPath;
        }
        else
        {
            qDebug() << "[Log initialization] Failed to create log folder:" << m_logDirPath;
        }
    }
    else
    {
        qDebug() << "[Log initialization] Log folder already exists:" << m_logDirPath;
    }
}

QString MainWindow::getLogFilePath()
{
    // 日志文件名格式：log_yyyyMMdd.txt（年月日）
    QString dateStr = QDate::currentDate().toString("yyyyMMdd");
    QString logFileName = "log_" + dateStr + ".txt";
    // 完整路径：日志文件夹 + 文件名（如 D:\NewQTCdb2\log\log_20240922.txt）
    return m_logDirPath + "/" + logFileName;
}

MainWindow::~MainWindow()
{  
    saveLog();
    adlink.setStop(true);
    stopky->stop();
    delete stopky;
    delete buf;
    adlink.stopthread();
    histpr.stopthread();
    sotoSleep::sleep(1); // wait for threads end
    settings.setValue("workdir",workdir);
    settings.setValue("filebase",filebase);
    settings.setValue("corr",ui->dialSlevel->value());
    settings.setValue("hgain",ui->dial->value());
    settings.setValue("hoffset",ui->dial_2->value());
    settings.setValue("LLD",ui->sbLLD->value());    
    settings.setValue("filt",ui->sbFilt->value());
    settings.setValue("InputDisplay",InputDisplay);
    settings.setValue("saveHours",saveHours);
    settings.setValue("saveCounts",saveCounts);
    settings.setValue("rBLR",ui->dsbR_BLR->value());
    settings.setValue("lBLR",ui->dsbL_BLR->value());

    delete ui;

}

void MainWindow::addLog(QString text, LogCategory category)
{
    // If category not specified (using default LogGeneral), try auto-detection
    if(category == LogGeneral) {
        category = detectCategoryFromText(text);
    }
    
    // Check category switch first
    if(!m_categoryEnabled.value(category, true)) {
        cl_counter++;
        return;  // Category disabled, return directly
    }
    
    // If both are disabled, only increment counter to maintain continuity
    if(!m_uiLoggingEnabled && !m_fileLoggingEnabled) {
        cl_counter++;
        return;
    }
    
    // Build log content (counter, date, precise time, log message)
    QString dateStr = QDate::currentDate().toString("yyyy-MM-dd");
    QString timeStr = QTime::currentTime().toString("HH:mm:ss.zzz");
    QString logContent = QString::number(cl_counter) + " " + dateStr + " " + timeStr + " " + text + "\n";

    // Output to UI text box (and scroll to latest line)
    if(m_uiLoggingEnabled && ui && ui->textEdit) {
        ui->textEdit->insertPlainText(logContent);
        ui->textEdit->moveCursor(QTextCursor::End);
    }

    // Write to log file (append mode, create if not exists)
    if(m_fileLoggingEnabled) {
        QFile logFile(getLogFilePath());
        if (logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        {
            QTextStream logStream(&logFile);
            logStream << logContent;
            logFile.close();
        }
        else
        {
            qDebug() << "[LogWrite] Failed:" << logFile.errorString() << ", Path:" << getLogFilePath();
        }
    }

    cl_counter++;
}

void MainWindow::setLoggingEnabled(bool enabled)
{
    setUiLoggingEnabled(enabled);
    setFileLoggingEnabled(enabled);
    settings.setValue("loggingEnabled", enabled); // 兼容旧键
}

void MainWindow::setUiLoggingEnabled(bool enabled)
{
    m_uiLoggingEnabled = enabled;
    settings.setValue("uiLoggingEnabled", enabled);
    if(enabled) {
        // 只写入 UI，避免递归被开关挡住
        QString msg = "[MainWindow] UI logging enabled";
        QString dateStr = QDate::currentDate().toString("yyyy-MM-dd");
        QString timeStr = QTime::currentTime().toString("HH:mm:ss.zzz");
        QString logContent = QString::number(cl_counter) + " " + dateStr + " " + timeStr + " " + msg + "\n";
        if(ui && ui->textEdit) {
            ui->textEdit->insertPlainText(logContent);
            ui->textEdit->moveCursor(QTextCursor::End);
        }
        cl_counter++;
    } else {
        qDebug() << "[MainWindow] UI logging disabled";
    }
}

void MainWindow::setFileLoggingEnabled(bool enabled)
{
    m_fileLoggingEnabled = enabled;
    settings.setValue("fileLoggingEnabled", enabled);
    if(enabled) {
        QString msg = "[MainWindow] File logging enabled";
        QString dateStr = QDate::currentDate().toString("yyyy-MM-dd");
        QString timeStr = QTime::currentTime().toString("HH:mm:ss.zzz");
        QString logContent = QString::number(cl_counter) + " " + dateStr + " " + timeStr + " " + msg + "\n";
        QFile logFile(getLogFilePath());
        if (logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        {
            QTextStream logStream(&logFile);
            logStream << logContent;
            logFile.close();
        }
        cl_counter++;
    } else {
        qDebug() << "[MainWindow] File logging disabled";
    }
}

bool MainWindow::isLoggingEnabled() const
{
    return m_uiLoggingEnabled && m_fileLoggingEnabled;
}

void MainWindow::setFilterNegativeEnergy(bool enabled)
{
    histpr.setFilterNegativeEnergy(enabled);
    addLog(QString("[MainWindow] Negative energy filtering %1")
        .arg(enabled ? "enabled" : "disabled"), LogMainWindow);
}

bool MainWindow::isFilterNegativeEnergyEnabled() const
{
    return histpr.isFilterNegativeEnergyEnabled();
}

void MainWindow::showRC(int i)
{
    RC+=i;
    ui->lcdRC->display(i);
    addLog("[MainWindow] showRC called", LogMainWindow);
}

void MainWindow::showLC(int i)
{
    ui->lcdLC->display(i);
    LC+=i;
}

void MainWindow::showCC(int i)
{
    CC+=i;
    ui->lcdCC->display(i);
    addLog("[MainWindow] showCC called", LogMainWindow);
}

void MainWindow::on_actionWorking_Directory_triggered()
{
    QString nwdir;

    nwdir=QFileDialog::getExistingDirectory(this,"",workdir);
    if(nwdir.size()>0)
    {
    QDir ndir;
    ndir.setPath(nwdir);
    QString newname=QInputDialog::getText(this, tr("Get sample name"),
                                                 tr("Sample Label:"), QLineEdit::Normal,
                                                 ndir.dirName());
    if(newname.size()>0)filebase=newname;
     ui->leFilebase->setText(filebase);
     workdir=nwdir;
     this->setWindowTitle("QtCDB2 - "+workdir+" - "+filebase);
    }
    settings.setValue("workdir",workdir);
}

void MainWindow::on_leFilebase_editingFinished()
{
    filebase=ui->leFilebase->text();
    this->setWindowTitle("QtCDB2 - "+workdir+" - "+filebase);
}

void MainWindow::saveHist(Histogram2D *hist)
{
   //if(cl_counter%10==9){
    QString filename;
   // filename.sprintf("%03d",cl_counter);
    filename=workdir+"\\"+filename+filebase+hist->getName()+".txt";
    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)){qDebug()<<"Could not open file"<<filename;}
    QTextStream ts(&file);
    for(int i=0;i<hist->getColumns();i++)
       {
        for(int j=0;j<hist->getColumns();j++)
            ts<<*hist->getValue(i,j)<<" ";
        ts<<"\n";
    }
    file.close();
    qDebug()<<"File "<<filename<<"saved";
   //}
}

void MainWindow::saveLog()
{
    if(!ui->textEdit->toPlainText().trimmed().isEmpty())
    {
    QString filename=workdir+"\\"+filebase+"Log.txt";
    QFile file(filename);
   int n=1;

    while(file.exists()){
        filename=workdir+"\\"+filebase+"Log"+QString::number(n)+".txt";
        n++;
        file.setFileName(filename);
    }
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)){qDebug()<<"Could not open file"<<filename;}
    QTextStream ts(&file);
    ts <<"N \t Date \t Time\t AL \t AR \t BL \t BR\n";
    ts <<ui->textEdit->toPlainText();
    ts <<"\nTrap Filter: K="<<adlink.getK()<<" M="<<adlink.getM()<<" K2="<<adlink.getK2()<<"\n";
    ts <<"Shape filter: filt="<<adlink.getFilt()<<"\n";
    ts<<"Settings:\n";
    QHash<QString, QVariant> hash;
    QStringList keys=settings.allKeys();
    keys.sort();
    foreach(QString key, keys){
        hash[key] = settings.value(key);
        QString str=key+"="+hash[key].toString()+"\n";
        ts<<str;
    }
    file.close();
    qDebug()<<"File "<<filename<<"saved";
   }
}

void MainWindow::on_actionTrapFilter_triggered()
{
    FilterDialog.setModal(true);
    FilterDialog.show();
    addLog("[MainWindow] TrapFilter_triggered", LogMainWindow);
}

void MainWindow::on_dialSlevel_valueChanged(int value)
{
    emit correct(value);
}

void MainWindow::on_dial_valueChanged(int value)
{
    emit gain(value);
}

void MainWindow::on_dial_2_valueChanged(int value)
{
    emit offset(value);
}


void MainWindow::setFiltlb(int n)
{
    ui->vSHPfiltlb->setText(QString::number(n)+" %");
}

void MainWindow::setCountslbl(double n)
{
    ui->vCountslb->setText(QString::number(n,'E',2));
    avgcnt=1000*n/(QDateTime::currentMSecsSinceEpoch()-start);
    ui->vAvgCountrate->setText(QString::number(avgcnt)+" cps");
}

void MainWindow::setCountratelbl(int n)
{
    ui->v511lb->setText(QString::number(n)+" cps");
}

void MainWindow::setvCountInMax(long n)
{
    ui->vCountsMaxlb->setText(QString::number(n));
    int x=60.0*60.0*1000.0*n/(QDateTime::currentMSecsSinceEpoch()-start);
    ui->vPcountrate->setText(QString::number(x)+" cph");
}

void MainWindow::setv511Counts(double n)
{
    ui->v511counts->setText(QString::number(n,'E',2));
    cps511=1000*n/(QDateTime::currentMSecsSinceEpoch()-start);
    ui->v511AvgCnt->setText(QString::number(cps511)+" cps");
    QDateTime kedy;
    kedy=QDateTime::currentDateTime();
    kedy=kedy.addSecs((ui->sbSaveCounts->value()-n)/cps511);
    ui->lb_countsEnd->setText(kedy.toString("ddd hh:mm"));
    saveCountsCounter+=(n-oldCounts);
    oldCounts=n;
    //qDebug()<<"setv511Counts"<<n<<saveCountsCounter;
}

void MainWindow::setvCoinc(int n)
{
    ui->vCoinc->setText(QString::number(n)+" cps");
}

void MainWindow::setvFWHM(double n)
{
    ui->vFWHM->setText(QString::number(n,'f',3)+" keV");
}

void MainWindow::setvSbfTime(double t)
{
    int n;
    n=(buffsize-((int)t)%buffsize);
    if (avgcnt!=0)n/=avgcnt;
    else n=0;
    ui->vBFtime->setText(QString::number(n/60)+"m "+QString::number(n%60)+"s");
}

void MainWindow::on_sbTauL_valueChanged(double arg1)
{
    adlink.setEML(arg1);
}

void MainWindow::on_sbTauR_valueChanged(double arg1)
{
    adlink.setEMR(arg1);
}

void MainWindow::on_sbLLD_valueChanged(int arg1)
{
    emit LLD(arg1);
}

void MainWindow::on_sbFilt_valueChanged(int arg1)
{
    emit filt(arg1);
}

void MainWindow::on_cbInputDisplay_activated(int index)
{
    InputDisplay=index;
    emit sendInputDisplay(InputDisplay);
    emit resetScopeZoom();
    if(index != 0) {
        if(ui->btnStopOptimize->isEnabled()) {
            addLog(QString("[MainWindow] Switching away from trapezoid mode, stopping optimize mode"), LogMainWindow);
            on_btnStopOptimize_clicked();
        }
    }
}

void MainWindow::on_btnOptimizeWaveform_clicked()
{
    addLog(QString("[MainWindow] 'Optimize Waveform' button clicked"), LogMainWindow);
    if(InputDisplay != 0) {
        addLog(QString("[MainWindow] WARNING: Not in trapezoid mode (current mode=%1), please select trapezoid mode first").arg(InputDisplay), LogMainWindow);
        return;
    }
    
    addLog(QString("[MainWindow] Enabling optimize mode - will use auto-estimated parameters from input pulse"), LogOptimize);
    
    // 启用优化模式（内部会清除显示）
    emit setOptimizeMode(true);
    
    // 更新按钮状态
    ui->btnOptimizeWaveform->setEnabled(false);
    ui->btnStopOptimize->setEnabled(true);
    
    addLog(QString("[MainWindow] Optimize mode enabled - waiting for input pulse data"), LogOptimize);
}

void MainWindow::on_btnStopOptimize_clicked()
{
    addLog(QString("[MainWindow] 'Stop Optimize' button clicked"), LogMainWindow);
    
    // 禁用优化模式
    emit setOptimizeMode(false);
    
    // 更新按钮状态
    ui->btnOptimizeWaveform->setEnabled(true);
    ui->btnStopOptimize->setEnabled(false);
    
    addLog(QString("[MainWindow] Optimize mode disabled - switching back to UI parameters"), LogOptimize);
    addLog(QString("[MainWindow] Optimize mode stopped, display will be cleared and switched to normal mode"), LogOptimize);
}

void MainWindow::on_cbUseFixedFlatWidth_toggled(bool checked)
{
    // 保存设置
    settings.setValue("useFixedFlatWidth", checked);
    emit setUseFixedFlatWidth(checked);
    addLog(QString("[MainWindow] Flat width calculation mode changed: %1")
        .arg(checked ? "Fixed (1.1μs, conforms to documentation)" : "Dynamic estimation (from input pulse)"), LogMainWindow);
}

void MainWindow::showTime()
{
    QDateTime daysFromStart;
    daysFromStart.setMSecsSinceEpoch(QDateTime::currentMSecsSinceEpoch()-start);
   QString tim=QString::number(-1*daysFromStart.daysTo(QDateTime::fromMSecsSinceEpoch(0).addSecs(-3600)))+"d "+daysFromStart.time().addSecs(-3600).toString();
   ui->etime->setText(tim);

   ui->laCL->setText("LC: "+QString::number(LC));
   ui->laCR->setText("RC: "+QString::number(RC));
   ui->laCC->setText("CC: "+QString::number(CC));


   ui->pbLTOR->setValue(RC/(LC+RC)*100.0);
  // LC=0;
  // RC=0;
  // CC=0;
   saveHourCounter+=(1.0/3600.0);

   if(saveHourCounter>saveHours){
       qDebug()<<"Save hours reached";
       saveHourCounter=0;
       QString filename1;
       QString filename2;
       nShours++;
       filename1=workdir+"\\"+filebase+"s511.txt";
       filename2=workdir+"\\"+QDateTime::currentDateTime().toString("yyMMddhhmm")+"_"+filebase+"_"+QString::number(saveHours*nShours)+"h_s511.txt";
       qDebug()<<"Copy "<<filename1<<" to "<<filename2;
       QFile::copy(filename1,filename2);

   }
   ui->progressTime->setValue(100*saveHourCounter/saveHours);
   if(saveCountsCounter>saveCounts){
       qDebug()<<"Save counts reached";
       saveCountsCounter=0;
       QString filename1;
       QString filename2;
       nScounts++;
       filename1=workdir+"\\"+filebase+"s511.txt";
       filename2=workdir+"\\"+QDateTime::currentDateTime().toString("yyMMddhhmm")+"_"+filebase+"_"+QString::number(saveCounts*nScounts)+"c_s511.txt";
       QFile::copy(filename1,filename2);

   }
   ui->progressCounts->setValue(100*saveCountsCounter/saveCounts);

}

void MainWindow::on_actionAbout_triggered()
{

    QMessageBox mbox;
    QString s;
    s=APP_REVISION;
    qDebug()<<s;
#ifdef X64
    mbox.setText("<b>QtCDB2 64bit</b><br> git rev.:"+s);
#else
    mbox.setText("<b>QtCDB2 32bit</b><br> git rev.:"+s);
#endif
    mbox.setInformativeText("QtCDB2 is software for coincidence doppler broadening measurement with Adlink PCI9820 daq card<br><br>Copyright 2012 Martin Petriska. <br> License GPL.<br><br> For technical support contact me on <a href='mailto:petriska@gmail.com'>petriska@gmail.com</a><br>Sources: <a href='http://sourceforge.net/projects/qtcdb2/'>http://sourceforge.net/projects/qtcdb2/</a><br>QtCDB2 is based in part on the work of the Qwt project (http://qwt.sf.net).");
    mbox.setIconPixmap(QPixmap(":/pict/UJFI.png"));

    mbox.exec();

}

void MainWindow::on_actionAbout_Qt_triggered()
{
    QMessageBox::aboutQt(this,"About Qt");
}

void MainWindow::on_actionQuit_triggered()
{
    close();
}

void MainWindow::on_plotHist_currentChanged(int index)
{
    if(index==0) emit ScopeOn(true);
    else emit ScopeOn(false);
}

void MainWindow::on_Clear_clicked()
{
    qDebug()<<"Clear Buffer";
    buf->clear();
}

void MainWindow::on_sbSaveHours_valueChanged(int arg1)
{
    saveHours=arg1;
}

void MainWindow::on_sbSaveCounts_valueChanged(double arg1)
{
    saveCounts=arg1;
    QDateTime kedy;
    kedy=QDateTime::currentDateTime();
    if(cps511!=0)
    {
     kedy=kedy.addSecs((saveCounts-saveCountsCounter)/cps511);
     ui->lb_countsEnd->setText(kedy.toString("ddd hh:mm"));
    }
}



void MainWindow::on_actionRun_triggered()
{
    qDebug()<<"run";
    adlink.setStop(false);
    stopky->start(1000);
    start=QDateTime::currentMSecsSinceEpoch();
}

void MainWindow::on_actionStop_triggered()
{
    qDebug()<<"stop";
    adlink.setStop(true);
    stopky->stop();
}

void MainWindow::on_actionReset_triggered()
{
    qDebug()<<"reset";
    adlink.setStop(true);
    stopky->stop();
    buf->clear();
    on_actionWorking_Directory_triggered();
    avgcnt=1;
    cl_counter=0;
    saveHourCounter=0;
    saveCountsCounter=0;
    saveHours=settings.value("saveHours",24).toInt();
    saveCounts=settings.value("saveCounts",1e8).toDouble();
    ui->sbSaveCounts->setValue(saveCounts);
    ui->sbSaveHours->setValue(saveHours);
    nScounts=0;
    nShours=0;
    oldCounts=0;
    LC=0;
    RC=0;
    CC=0;
    cps511=0;
    histpr.initAll();
    SaveSettings(workdir+"\\"+QDateTime::currentDateTime().toString("yyMMddhhmm_")+filebase+".cfg");
}

void MainWindow::SaveSettings(QString file)
{
    QFile fileOut(file);
    if(fileOut.open(QIODevice::WriteOnly))
    {
        QDataStream out(&fileOut);
        out.setVersion(QDataStream::Qt_4_6);
        QHash<QString, QVariant> hash;
        QStringList keys = settings.allKeys();
        keys.sort();
        foreach(QString key, keys){
          hash[key] = settings.value(key);
        }
        out<<hash;
        fileOut.flush();
        fileOut.close();
    }
}

void MainWindow::LoadSettings(QString file)
{
    QFile fileIn(file);
    if(fileIn.open(QIODevice::ReadOnly))
    {
        QHash<QString, QVariant> inputs;
        QDataStream in(&fileIn);
        in.setVersion(QDataStream::Qt_4_6);
        in >> inputs;
        fileIn.close();
        QHashIterator<QString, QVariant> i(inputs);
          while (i.hasNext()) {
            i.next();
            qDebug() << i.key() << ":" << i.value();
            settings.setValue(i.key(),i.value());

          }
    }
}

void MainWindow::on_actionCalibration_triggered()
{
    calibDialog->show();
}

void MainWindow::on_cbCoincTime_currentIndexChanged(int index)
{
    coincTimeChanged(index+1);
}

void MainWindow::on_actionSave_settings_triggered()
{
    QString filename = QFileDialog::getSaveFileName(this,tr("Save Settings"),settings.value("workdir").toString() , tr("Settings Files (*.cfg)"));
    SaveSettings(filename);
}

void MainWindow::on_actionLoad_Settings_triggered()
{
    QString filename = QFileDialog::getOpenFileName(this,tr("Open Settings"),settings.value("workdir").toString() , tr("Settings Files (*.cfg)"));
    LoadSettings(filename);
}

// Log category management implementation
void MainWindow::setCategoryEnabled(LogCategory category, bool enabled)
{
    m_categoryEnabled[category] = enabled;
    QString key = QString("logCategory_%1").arg(category);
    settings.setValue(key, enabled);
    
    if(enabled) {
        addLog(QString("[LogCategory] Category %1 enabled").arg(category), LogMainWindow);
    } else {
        qDebug() << QString("[LogCategory] Category %1 disabled").arg(category);
    }
}

bool MainWindow::isCategoryEnabled(LogCategory category) const
{
    return m_categoryEnabled.value(category, true);
}

void MainWindow::setAllCategoriesEnabled(bool enabled)
{
    for(int i = 0; i < LogCategoryCount; i++) {
        LogCategory cat = static_cast<LogCategory>(i);
        m_categoryEnabled[cat] = enabled;
        QString key = QString("logCategory_%1").arg(cat);
        settings.setValue(key, enabled);
    }
    
    if(enabled) {
        addLog("[LogCategory] All categories enabled", LogMainWindow);
    } else {
        qDebug() << "[LogCategory] All categories disabled";
    }
}

LogCategory MainWindow::detectCategoryFromText(const QString& text)
{
    // Auto-detect category from log text prefix
    if(text.startsWith("[MainWindow]")) {
        return LogMainWindow;
    } else if(text.startsWith("[H1L]") || text.startsWith("[H1R]") || 
              text.startsWith("[B1L]") || text.startsWith("[B1R]") ||
              text.startsWith("[Hist1D]") || text.startsWith("[Histogram")) {
        return LogHistogram;
    } else if(text.startsWith("[Trapezoid-") && !text.startsWith("[TrapezoidDisplay-")) {
        return LogTrapezoid;
    } else if(text.startsWith("[TrapezoidDisplay-")) {
        return LogDisplay;
    } else if(text.startsWith("[OptimizeMode]") || text.startsWith("[EstimateParams-") ||
              text.startsWith("[CalculateTrapezoid-") || text.startsWith("[TrapezoidEstimate-")) {
        return LogOptimize;
    } else if(text.startsWith("[ShapeDetect-")) {
        return LogShapeDetect;
    } else if(text.startsWith("[ADC]") || text.startsWith("[initADC]")) {
        return LogADC;
    }
    
    return LogGeneral;  // Default category
}

void MainWindow::onLeftHistData(QVector<double>* data)
{
    addLog(QString("[Histogram-MainWindow] onLeftHistData called: data=%1, isEmpty=%2")
        .arg(data ? "valid" : "null")
        .arg(data ? data->isEmpty() : true), LogHistogram);
    
    if (data && !data->isEmpty()) {
        // 统计数据信息
        double sum = 0;
        double maxVal = 0;
        int nonZeroCount = 0;
        int maxIndex = -1;
        for (int i = 0; i < data->size(); ++i) {
            double val = data->at(i);
            sum += val;
            if (val > 0) nonZeroCount++;
            if (val > maxVal) {
                maxVal = val;
                maxIndex = i;
            }
        }
        
        addLog(QString("[Histogram-MainWindow] H1L data received: size=%1, sum=%2, maxVal=%3 at index=%4, nonZeroCount=%5")
            .arg(data->size())
            .arg(sum, 0, 'f', 0)
            .arg(maxVal, 0, 'f', 2)
            .arg(maxIndex)
            .arg(nonZeroCount), LogHistogram);
        
        m_h1lData = *data;
        m_h1lDataValid = true;
        
        addLog("[Histogram-MainWindow] H1L data cached, calling updateH1Sum()", LogHistogram);
        updateH1Sum();
        
        // 如果放大对话框显示的是H1L，则实时更新它
        if (m_zoomDialog && m_currentZoomDialogType == 0 && !m_h1lData.isEmpty()) {
            if (m_zoomDialog->isVisible()) {
                m_zoomDialog->setData(&m_h1lData);
                addLog("[Histogram-MainWindow] H1L zoom dialog updated (visible)", LogHistogram);
            } else {
                addLog("[Histogram-MainWindow] H1L zoom dialog not visible, skipping update", LogHistogram);
            }
        }
    } else {
        addLog(QString("[Histogram-MainWindow] ERROR: H1L data is null or empty! data=%1")
            .arg(data ? "empty" : "null"), LogHistogram);
    }
}

void MainWindow::onRightHistData(QVector<double>* data)
{
    addLog(QString("[Histogram-MainWindow] onRightHistData called: data=%1, isEmpty=%2")
        .arg(data ? "valid" : "null")
        .arg(data ? data->isEmpty() : true), LogHistogram);
    
    if (data && !data->isEmpty()) {
        // 统计数据信息
        double sum = 0;
        double maxVal = 0;
        int nonZeroCount = 0;
        int maxIndex = -1;
        for (int i = 0; i < data->size(); ++i) {
            double val = data->at(i);
            sum += val;
            if (val > 0) nonZeroCount++;
            if (val > maxVal) {
                maxVal = val;
                maxIndex = i;
            }
        }
        
        addLog(QString("[Histogram-MainWindow] H1R data received: size=%1, sum=%2, maxVal=%3 at index=%4, nonZeroCount=%5")
            .arg(data->size())
            .arg(sum, 0, 'f', 0)
            .arg(maxVal, 0, 'f', 2)
            .arg(maxIndex)
            .arg(nonZeroCount), LogHistogram);
        
        m_h1rData = *data;
        m_h1rDataValid = true;
        
        addLog("[Histogram-MainWindow] H1R data cached, calling updateH1Sum()", LogHistogram);
        updateH1Sum();
        if (m_zoomDialog && m_currentZoomDialogType == 1 && !m_h1rData.isEmpty()) {
            if (m_zoomDialog->isVisible()) {
                m_zoomDialog->setData(&m_h1rData);
                addLog("[Histogram-MainWindow] H1R zoom dialog updated (visible)", LogHistogram);
            } else {
                addLog("[Histogram-MainWindow] H1R zoom dialog not visible, skipping update", LogHistogram);
            }
        }
    } else {
        addLog(QString("[Histogram-MainWindow] ERROR: H1R data is null or empty! data=%1")
            .arg(data ? "empty" : "null"), LogHistogram);
    }
}

void MainWindow::onLeftBHistData(QVector<double>* data)
{
    addLog(QString("[Histogram-MainWindow] onLeftBHistData called: data=%1, isEmpty=%2")
        .arg(data ? "valid" : "null")
        .arg(data ? data->isEmpty() : true), LogHistogram);
    
    if (data && !data->isEmpty()) {
        // 统计数据信息
        double sum = 0;
        double maxVal = 0;
        int nonZeroCount = 0;
        int maxIndex = -1;
        for (int i = 0; i < data->size(); ++i) {
            double val = data->at(i);
            sum += val;
            if (val > 0) nonZeroCount++;
            if (val > maxVal) {
                maxVal = val;
                maxIndex = i;
            }
        }
        
        addLog(QString("[Histogram-MainWindow] B1L data received: size=%1, sum=%2, maxVal=%3 at index=%4, nonZeroCount=%5")
            .arg(data->size())
            .arg(sum, 0, 'f', 0)
            .arg(maxVal, 0, 'f', 2)
            .arg(maxIndex)
            .arg(nonZeroCount), LogHistogram);
        
        m_b1lData = *data;
        m_b1lDataValid = true;
        
        addLog("[Histogram-MainWindow] B1L data cached, calling updateB1Diff()", LogHistogram);
        updateB1Diff();
        
        if (m_zoomDialog && m_currentZoomDialogType == 2 && !m_b1lData.isEmpty()) {
            if (m_zoomDialog->isVisible()) {
                m_zoomDialog->setData(&m_b1lData);
                addLog("[Histogram-MainWindow] B1L zoom dialog updated (visible)", LogHistogram);
            } else {
                addLog("[Histogram-MainWindow] B1L zoom dialog not visible, skipping update", LogHistogram);
            }
        }
    } else {
        addLog(QString("[Histogram-MainWindow] ERROR: B1L data is null or empty! data=%1")
            .arg(data ? "empty" : "null"), LogHistogram);
    }
}

void MainWindow::onRightBHistData(QVector<double>* data)
{
    addLog(QString("[Histogram-MainWindow] onRightBHistData called: data=%1, isEmpty=%2")
        .arg(data ? "valid" : "null")
        .arg(data ? data->isEmpty() : true), LogHistogram);
    
    if (data && !data->isEmpty()) {
        // 统计数据信息
        double sum = 0;
        double maxVal = 0;
        int nonZeroCount = 0;
        int maxIndex = -1;
        for (int i = 0; i < data->size(); ++i) {
            double val = data->at(i);
            sum += val;
            if (val > 0) nonZeroCount++;
            if (val > maxVal) {
                maxVal = val;
                maxIndex = i;
            }
        }
        
        addLog(QString("[Histogram-MainWindow] B1R data received: size=%1, sum=%2, maxVal=%3 at index=%4, nonZeroCount=%5")
            .arg(data->size())
            .arg(sum, 0, 'f', 0)
            .arg(maxVal, 0, 'f', 2)
            .arg(maxIndex)
            .arg(nonZeroCount), LogHistogram);
        
        m_b1rData = *data;
        m_b1rDataValid = true;
        
        addLog("[Histogram-MainWindow] B1R data cached, calling updateB1Diff()", LogHistogram);
        updateB1Diff();
        
        // 如果放大对话框显示的是B1R，则实时更新它
        if (m_zoomDialog && m_currentZoomDialogType == 3 && !m_b1rData.isEmpty()) {
            if (m_zoomDialog->isVisible()) {
                m_zoomDialog->setData(&m_b1rData);
                addLog("[Histogram-MainWindow] B1R zoom dialog updated (visible)", LogHistogram);
            } else {
                addLog("[Histogram-MainWindow] B1R zoom dialog not visible, skipping update", LogHistogram);
            }
        }
    } else {
        addLog(QString("[Histogram-MainWindow] ERROR: B1R data is null or empty! data=%1")
            .arg(data ? "empty" : "null"), LogHistogram);
    }
}

void MainWindow::updateH1Sum()
{
    addLog(QString("[Histogram-MainWindow] updateH1Sum called: H1L valid=%1, H1R valid=%2")
        .arg(m_h1lDataValid)
        .arg(m_h1rDataValid), LogHistogram);
    
    if (!m_h1lDataValid || !m_h1rDataValid) {
        addLog(QString("[Histogram-MainWindow] updateH1Sum SKIPPED: Data not ready (H1L valid=%1, H1R valid=%2)")
            .arg(m_h1lDataValid)
            .arg(m_h1rDataValid), LogHistogram);
        return;
    }

    int size = qMin(m_h1lData.size(), m_h1rData.size());
    if (size == 0) {
        addLog("[Histogram-MainWindow] updateH1Sum SKIPPED: Data size is 0", LogHistogram);
        return;
    }

    addLog(QString("[Histogram-MainWindow] Calculating H1Sum: size=%1").arg(size), LogHistogram);
    
    if (m_h1SumData.size() != size) {
        m_h1SumData.resize(size);
    }

    double sumSum = 0;
    double maxSum = 0;
    int maxSumIndex = -1;
    int nonZeroSumCount = 0;
    
    for (int i = 0; i < size; ++i) {
        m_h1SumData[i] = m_h1lData[i] + m_h1rData[i];
        sumSum += m_h1SumData[i];
        if (m_h1SumData[i] > 0) nonZeroSumCount++;
        if (m_h1SumData[i] > maxSum) {
            maxSum = m_h1SumData[i];
            maxSumIndex = i;
        }
    }
    
    addLog(QString("[Histogram-MainWindow] H1Sum calculated: totalSum=%1, maxVal=%2 at index=%3, nonZeroCount=%4")
        .arg(sumSum, 0, 'f', 0)
        .arg(maxSum, 0, 'f', 2)
        .arg(maxSumIndex)
        .arg(nonZeroSumCount), LogHistogram);
    
    addLog("[Histogram-MainWindow] Calling wH1Sum->showData()", LogHistogram);
    ui->wH1Sum->showData(&m_h1SumData);
    
    // 如果放大对话框显示的是H1Sum，则实时更新它
    if (m_zoomDialog && m_currentZoomDialogType == 4 && !m_h1SumData.isEmpty()) {
        if (m_zoomDialog->isVisible()) {
            m_zoomDialog->setData(&m_h1SumData);
            addLog("[Histogram-MainWindow] H1Sum zoom dialog updated (visible)", LogHistogram);
        } else {
            addLog("[Histogram-MainWindow] H1Sum zoom dialog not visible, skipping update", LogHistogram);
        }
    }
}

void MainWindow::updateB1Diff()
{
    addLog(QString("[Histogram-MainWindow] updateB1Diff called: B1L valid=%1, B1R valid=%2")
        .arg(m_b1lDataValid)
        .arg(m_b1rDataValid), LogHistogram);
    
    if (!m_b1lDataValid || !m_b1rDataValid) {
        addLog(QString("[Histogram-MainWindow] updateB1Diff SKIPPED: Data not ready (B1L valid=%1, B1R valid=%2)")
            .arg(m_b1lDataValid)
            .arg(m_b1rDataValid), LogHistogram);
        return;
    }
    
    int size = qMin(m_b1lData.size(), m_b1rData.size());
    if (size == 0) {
        addLog("[Histogram-MainWindow] updateB1Diff SKIPPED: Data size is 0", LogHistogram);
        return;
    }

    addLog(QString("[Histogram-MainWindow] Calculating B1Diff: size=%1").arg(size), LogHistogram);
    
    if (m_b1DiffData.size() != size) {
        m_b1DiffData.resize(size);
    }
    
    double sumDiff = 0;
    double maxDiff = 0;
    double minDiff = 0;
    int maxDiffIndex = -1;
    int nonZeroDiffCount = 0;
    
    for (int i = 0; i < size; ++i) {
        m_b1DiffData[i] = m_b1lData[i] - m_b1rData[i];
        sumDiff += m_b1DiffData[i];
        if (m_b1DiffData[i] > 0) nonZeroDiffCount++;
        if (m_b1DiffData[i] > maxDiff) {
            maxDiff = m_b1DiffData[i];
            maxDiffIndex = i;
        }
        if (m_b1DiffData[i] < minDiff) {
            minDiff = m_b1DiffData[i];
        }
    }
    
    addLog(QString("[Histogram-MainWindow] B1Diff calculated: totalSum=%1, maxVal=%2 at index=%3, minVal=%4, nonZeroCount=%5")
        .arg(sumDiff, 0, 'f', 0)
        .arg(maxDiff, 0, 'f', 2)
        .arg(maxDiffIndex)
        .arg(minDiff, 0, 'f', 2)
        .arg(nonZeroDiffCount), LogHistogram);
    
    addLog("[Histogram-MainWindow] Calling wB1Diff->showData()", LogHistogram);
    ui->wB1Diff->showData(&m_b1DiffData);
    
    // 如果放大对话框显示的是B1Diff，则实时更新它
    if (m_zoomDialog && m_currentZoomDialogType == 5 && !m_b1DiffData.isEmpty()) {
        if (m_zoomDialog->isVisible()) {
            m_zoomDialog->setData(&m_b1DiffData);
            addLog("[Histogram-MainWindow] B1Diff zoom dialog updated (visible)", LogHistogram);
        } else {
            addLog("[Histogram-MainWindow] B1Diff zoom dialog not visible, skipping update", LogHistogram);
        }
    }
}

void MainWindow::onH1LCalibrationChanged(double c_k, double c_q, double v_k, double v_q)
{
    // 左通道校准参数变化，保存并更新histproducer
    m_h1lCalib_k = c_k;
    m_h1lCalib_q = c_q;
    m_h1lCalib_v_k = v_k;
    m_h1lCalib_v_q = v_q;
    m_h1lCalibrated = (c_k != 0.0);
    
    addLog(QString("[MainWindow] Left channel calibration changed: c_k=%1, c_q=%2, v_k=%3, v_q=%4")
        .arg(c_k, 0, 'f', 6).arg(c_q, 0, 'f', 2)
        .arg(v_k, 0, 'f', 6).arg(v_q, 0, 'f', 2), LogMainWindow);
    
    // 如果右通道也已校准，则发送给histproducer（使用 v_k/v_q，因为 histproducer 处理的是原始ADC值）
    // 使用绝对值检查，避免非常小的值被误判为未设置
    if (m_h1rCalibrated && std::fabs(m_h1rCalib_v_k) > 1e-10) {
        histpr.setCalib1(m_h1lCalib_v_k, m_h1lCalib_v_q, m_h1rCalib_v_k, m_h1rCalib_v_q);
        addLog(QString("[MainWindow] Updated histproducer calibration (using v_k/v_q for raw ADC values): L_v_k=%1, L_v_q=%2, R_v_k=%3, R_v_q=%4")
            .arg(m_h1lCalib_v_k, 0, 'f', 6).arg(m_h1lCalib_v_q, 0, 'f', 2)
            .arg(m_h1rCalib_v_k, 0, 'f', 6).arg(m_h1rCalib_v_q, 0, 'f', 2), LogMainWindow);
    } else {
        addLog(QString("[MainWindow] Right channel not calibrated yet (v_k=%1), waiting for right channel calibration")
            .arg(m_h1rCalib_v_k, 0, 'f', 6), LogMainWindow);
    }
}

void MainWindow::onH1RCalibrationChanged(double c_k, double c_q, double v_k, double v_q)
{
    // 右通道校准参数变化，保存并更新histproducer
    m_h1rCalib_k = c_k;
    m_h1rCalib_q = c_q;
    m_h1rCalib_v_k = v_k;
    m_h1rCalib_v_q = v_q;
    m_h1rCalibrated = (c_k != 0.0);
    
    addLog(QString("[MainWindow] Right channel calibration changed: c_k=%1, c_q=%2, v_k=%3, v_q=%4")
        .arg(c_k, 0, 'f', 6).arg(c_q, 0, 'f', 2)
        .arg(v_k, 0, 'f', 6).arg(v_q, 0, 'f', 2), LogMainWindow);
    
    // 如果左通道也已校准，则发送给histproducer（使用 v_k/v_q，因为 histproducer 处理的是原始ADC值）
    // 使用绝对值检查，避免非常小的值被误判为未设置
    if (m_h1lCalibrated && std::fabs(m_h1lCalib_v_k) > 1e-10) {
        histpr.setCalib1(m_h1lCalib_v_k, m_h1lCalib_v_q, m_h1rCalib_v_k, m_h1rCalib_v_q);
        addLog(QString("[MainWindow] Updated histproducer calibration (using v_k/v_q for raw ADC values): L_v_k=%1, L_v_q=%2, R_v_k=%3, R_v_q=%4")
            .arg(m_h1lCalib_v_k, 0, 'f', 6).arg(m_h1lCalib_v_q, 0, 'f', 2)
            .arg(m_h1rCalib_v_k, 0, 'f', 6).arg(m_h1rCalib_v_q, 0, 'f', 2), LogMainWindow);
    } else {
        addLog(QString("[MainWindow] Left channel not calibrated yet (v_k=%1), waiting for left channel calibration")
            .arg(m_h1lCalib_v_k, 0, 'f', 6), LogMainWindow);
    }
}

void MainWindow::onResetH1LR()
{
    m_h1lDataValid = false;
    m_h1rDataValid = false;
    m_h1SumData.clear();
    m_h1lData.clear();
    m_h1rData.clear();
    m_b1lDataValid = false;
    m_b1rDataValid = false;
    m_b1DiffData.clear();
    m_b1lData.clear();
    m_b1rData.clear();
}

void MainWindow::onWH1LDoubleClicked()
{
    if (!m_zoomDialog) {
        m_zoomDialog = new Hist1dZoomDialog(this);
        connect(m_zoomDialog, &QDialog::finished, this, [this]() {
            m_currentZoomDialogType = -1;
        });
        // 连接 buffertime 信号，直接连接到对话框中的 plot 的 setBufferTime 槽
        connect(&adlink, SIGNAL(sendBufferTime(double)), m_zoomDialog->getPlot(), SLOT(setBufferTime(double)));
    }
    if (m_h1lDataValid && !m_h1lData.isEmpty()) {
        m_currentZoomDialogType = 0;  // 标记为H1L类型
        QSettings settings;
        double peak1LLD = settings.value("Peak1LLD0", 0).toDouble();
        double peak1ULD = settings.value("Peak1ULD0", 2000).toDouble();
        double peak2LLD = settings.value("Peak2LLD0", 5000).toDouble();
        double peak2ULD = settings.value("Peak2ULD0", 10000).toDouble();

        if (peak1LLD == 0 && peak1ULD == 0) {
            peak1ULD = 2000;
        }
        if (peak2LLD == 0 && peak2ULD == 0) {
            peak2LLD = 5000;
            peak2ULD = 10000;
        }
        
        m_zoomDialog->getPlot()->showPeak1(peak1LLD, peak1ULD);
        m_zoomDialog->getPlot()->showPeak2(peak2LLD, peak2ULD);
        addLog(QString("[Histogram-MainWindow] Copied peak ranges to zoom dialog: Peak1=[%1, %2], Peak2=[%3, %4]")
            .arg(peak1LLD).arg(peak1ULD).arg(peak2LLD).arg(peak2ULD), LogHistogram);
        
        m_zoomDialog->setData(&m_h1lData);
        m_zoomDialog->setTitle(QStringLiteral("左通道能量直方图"));
        m_zoomDialog->show();
        m_zoomDialog->raise();
        m_zoomDialog->activateWindow();
    }
}

void MainWindow::onWH1RDoubleClicked()
{
    if (!m_zoomDialog) {
        m_zoomDialog = new Hist1dZoomDialog(this);
        connect(m_zoomDialog, &QDialog::finished, this, [this]() {
            m_currentZoomDialogType = -1;
        });
        // 连接 buffertime 信号，直接连接到对话框中的 plot 的 setBufferTime 槽
        connect(&adlink, SIGNAL(sendBufferTime(double)), m_zoomDialog->getPlot(), SLOT(setBufferTime(double)));
    }
    if (m_h1rDataValid && !m_h1rData.isEmpty()) {
        m_currentZoomDialogType = 1;  // 标记为H1R类型
        QSettings settings;
        double peak1LLD = settings.value("Peak1LLD1", 0).toDouble();
        double peak1ULD = settings.value("Peak1ULD1", 2000).toDouble();
        double peak2LLD = settings.value("Peak2LLD1", 5000).toDouble();
        double peak2ULD = settings.value("Peak2ULD1", 10000).toDouble();
        
        if (peak1LLD == 0 && peak1ULD == 0) {
            peak1ULD = 2000;
        }
        if (peak2LLD == 0 && peak2ULD == 0) {
            peak2LLD = 5000;
            peak2ULD = 10000;
        }
        
        m_zoomDialog->getPlot()->showPeak1(peak1LLD, peak1ULD);
        m_zoomDialog->getPlot()->showPeak2(peak2LLD, peak2ULD);
        addLog(QString("[Histogram-MainWindow] Copied peak ranges to zoom dialog: Peak1=[%1, %2], Peak2=[%3, %4]")
            .arg(peak1LLD).arg(peak1ULD).arg(peak2LLD).arg(peak2ULD), LogHistogram);
        
        m_zoomDialog->setData(&m_h1rData);
        m_zoomDialog->setTitle(QStringLiteral("右通道能量直方图"));
        m_zoomDialog->show();
        m_zoomDialog->raise();
        m_zoomDialog->activateWindow();
    }
}

void MainWindow::onWB1LDoubleClicked()
{
    if (!m_zoomDialog) {
        m_zoomDialog = new Hist1dZoomDialog(this);
        // 连接对话框关闭信号，重置对话框类型
        connect(m_zoomDialog, &QDialog::finished, this, [this]() {
            m_currentZoomDialogType = -1;
        });
        // 连接 buffertime 信号，直接连接到对话框中的 plot 的 setBufferTime 槽
        connect(&adlink, SIGNAL(sendBufferTime(double)), m_zoomDialog->getPlot(), SLOT(setBufferTime(double)));
    }
    if (m_b1lDataValid && !m_b1lData.isEmpty()) {
        m_currentZoomDialogType = 2;  // 标记为B1L类型
        
        QSettings settings;
        double peak1LLD = settings.value("Peak1LLD2", 0).toDouble();
        double peak1ULD = settings.value("Peak1ULD2", 2000).toDouble();
        double peak2LLD = settings.value("Peak2LLD2", 5000).toDouble();
        double peak2ULD = settings.value("Peak2ULD2", 10000).toDouble();
        
        if (peak1LLD == 0 && peak1ULD == 0) {
            peak1ULD = 2000;
        }
        if (peak2LLD == 0 && peak2ULD == 0) {
            peak2LLD = 5000;
            peak2ULD = 10000;
        }
        
        m_zoomDialog->getPlot()->showPeak1(peak1LLD, peak1ULD);
        m_zoomDialog->getPlot()->showPeak2(peak2LLD, peak2ULD);
        addLog(QString("[Histogram-MainWindow] Copied peak ranges to zoom dialog: Peak1=[%1, %2], Peak2=[%3, %4]")
            .arg(peak1LLD).arg(peak1ULD).arg(peak2LLD).arg(peak2ULD), LogHistogram);
        
        m_zoomDialog->setData(&m_b1lData);
        m_zoomDialog->setTitle(QStringLiteral("左通道基线直方图"));
        m_zoomDialog->show();
        m_zoomDialog->raise();
        m_zoomDialog->activateWindow();
    }
}

void MainWindow::onWB1RDoubleClicked()
{
    if (!m_zoomDialog) {
        m_zoomDialog = new Hist1dZoomDialog(this);
        // 连接对话框关闭信号，重置对话框类型
        connect(m_zoomDialog, &QDialog::finished, this, [this]() {
            m_currentZoomDialogType = -1;
        });
        connect(&adlink, SIGNAL(sendBufferTime(double)), m_zoomDialog->getPlot(), SLOT(setBufferTime(double)));
    }
    if (m_b1rDataValid && !m_b1rData.isEmpty()) {
        m_currentZoomDialogType = 3;  // 标记为B1R类型
        
        QSettings settings;
        double peak1LLD = settings.value("Peak1LLD3", 0).toDouble();
        double peak1ULD = settings.value("Peak1ULD3", 2000).toDouble();
        double peak2LLD = settings.value("Peak2LLD3", 5000).toDouble();
        double peak2ULD = settings.value("Peak2ULD3", 10000).toDouble();
        
        if (peak1LLD == 0 && peak1ULD == 0) {
            peak1ULD = 2000;
        }
        if (peak2LLD == 0 && peak2ULD == 0) {
            peak2LLD = 5000;
            peak2ULD = 10000;
        }
        
        m_zoomDialog->getPlot()->showPeak1(peak1LLD, peak1ULD);
        m_zoomDialog->getPlot()->showPeak2(peak2LLD, peak2ULD);
        addLog(QString("[Histogram-MainWindow] Copied peak ranges to zoom dialog: Peak1=[%1, %2], Peak2=[%3, %4]")
            .arg(peak1LLD).arg(peak1ULD).arg(peak2LLD).arg(peak2ULD), LogHistogram);
        
        m_zoomDialog->setData(&m_b1rData);
        m_zoomDialog->setTitle(QStringLiteral("右通道基线直方图"));
        m_zoomDialog->show();
        m_zoomDialog->raise();
        m_zoomDialog->activateWindow();
    }
}

void MainWindow::onWH1SumDoubleClicked()
{
    if (!m_zoomDialog) {
        m_zoomDialog = new Hist1dZoomDialog(this);
        // 连接对话框关闭信号，重置对话框类型
        connect(m_zoomDialog, &QDialog::finished, this, [this]() {
            m_currentZoomDialogType = -1;
        });
        connect(&adlink, SIGNAL(sendBufferTime(double)), m_zoomDialog->getPlot(), SLOT(setBufferTime(double)));
    }
    if (m_h1lDataValid && m_h1rDataValid && !m_h1SumData.isEmpty()) {
        m_currentZoomDialogType = 4;  // 标记为H1Sum类型
        
        QSettings settings;
        double peak1LLD = settings.value("Peak1LLD0", 0).toDouble();
        double peak1ULD = settings.value("Peak1ULD0", 2000).toDouble();
        double peak2LLD = settings.value("Peak2LLD0", 5000).toDouble();
        double peak2ULD = settings.value("Peak2ULD0", 10000).toDouble();
        
        if (peak1LLD == 0 && peak1ULD == 0) {
            peak1ULD = 2000;
        }
        if (peak2LLD == 0 && peak2ULD == 0) {
            peak2LLD = 5000;
            peak2ULD = 10000;
        }
        
        m_zoomDialog->getPlot()->showPeak1(peak1LLD, peak1ULD);
        m_zoomDialog->getPlot()->showPeak2(peak2LLD, peak2ULD);
        addLog(QString("[Histogram-MainWindow] Copied peak ranges to zoom dialog (H1Sum): Peak1=[%1, %2], Peak2=[%3, %4]")
            .arg(peak1LLD).arg(peak1ULD).arg(peak2LLD).arg(peak2ULD), LogHistogram);
        
        m_zoomDialog->setData(&m_h1SumData);
        m_zoomDialog->setTitle(QStringLiteral("能量叠加图 (H1L+H1R)"));
        m_zoomDialog->show();
        m_zoomDialog->raise();
        m_zoomDialog->activateWindow();
    }
}

void MainWindow::onWB1DiffDoubleClicked()
{
    if (!m_zoomDialog) {
        m_zoomDialog = new Hist1dZoomDialog(this);
        // 连接对话框关闭信号，重置对话框类型
        connect(m_zoomDialog, &QDialog::finished, this, [this]() {
            m_currentZoomDialogType = -1;
        });
        // 连接 buffertime 信号，直接连接到对话框中的 plot 的 setBufferTime 槽
        connect(&adlink, SIGNAL(sendBufferTime(double)), m_zoomDialog->getPlot(), SLOT(setBufferTime(double)));
    }
    if (m_b1lDataValid && m_b1rDataValid && !m_b1DiffData.isEmpty()) {
        m_currentZoomDialogType = 5;  // 标记为B1Diff类型

        QSettings settings;
        double peak1LLD = settings.value("Peak1LLD2", 0).toDouble();
        double peak1ULD = settings.value("Peak1ULD2", 2000).toDouble();
        double peak2LLD = settings.value("Peak2LLD2", 5000).toDouble();
        double peak2ULD = settings.value("Peak2ULD2", 10000).toDouble();
        
        if (peak1LLD == 0 && peak1ULD == 0) {
            peak1ULD = 2000;
        }
        if (peak2LLD == 0 && peak2ULD == 0) {
            peak2LLD = 5000;
            peak2ULD = 10000;
        }
        
        m_zoomDialog->getPlot()->showPeak1(peak1LLD, peak1ULD);
        m_zoomDialog->getPlot()->showPeak2(peak2LLD, peak2ULD);
        addLog(QString("[Histogram-MainWindow] Copied peak ranges to zoom dialog (B1Diff): Peak1=[%1, %2], Peak2=[%3, %4]")
            .arg(peak1LLD).arg(peak1ULD).arg(peak2LLD).arg(peak2ULD), LogHistogram);
        
        m_zoomDialog->setData(&m_b1DiffData);
        m_zoomDialog->setTitle(QStringLiteral("能量差值图 (B1L-B1R)"));
        m_zoomDialog->show();
        m_zoomDialog->raise();
        m_zoomDialog->activateWindow();
    }
}
