#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QThread>
#include <QSettings>
#include "adlinkadc.h"
#include "cbuffer.h"
#include "histproducer.h"
#include "adcsetupdialog.h"
#include "calibdialog.h"
#include "temperaturewidget.h"
#include "hist1dzoomdialog.h"
#include <QMap>
#include <QVector>

namespace Ui {
class MainWindow;
}

// Log category enumeration for business classification
enum LogCategory {
    LogGeneral = 0,      // General logs (default)
    LogMainWindow,       // MainWindow related
    LogADC,              // ADC data acquisition
    LogHistogram,        // Histogram processing (H1L/H1R/B1L/B1R/Hist1D)
    LogTrapezoid,        // Trapezoid filter and display
    LogOptimize,         // Optimize mode related
    LogShapeDetect,      // Shape detection
    LogDisplay,          // Display related (TrapezoidDisplay etc.)
    LogCategoryCount     // Total count (for loops)
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = 0);
    void closeEvent(QCloseEvent *event);
    void readSettings();
    ~MainWindow();
signals:
    void save();
    void correct(int value);
    void gain(int value);
    void offset(int value);
    void LLD(int value);
    void filt(int value);
    void sendInputDisplay(int value);
    void ScopeOn(bool value);
    void setOptimizeMode(bool enabled);  // 设置优化模式
    void setUseFixedFlatWidth(bool useFixed);  // 设置是否使用固定平顶宽度
    void coincTimeChanged(int);
    void resetScopeZoom();  // 重置示波器左右图缩放
public slots:
    void addLog(QString text, LogCategory category = LogGeneral);  // Add category parameter
    void setLoggingEnabled(bool enabled);          // Set both UI and file logging (compatible with old interface)
    void setUiLoggingEnabled(bool enabled);        // Control UI logging only
    void setFileLoggingEnabled(bool enabled);      // Control file logging only
    bool isLoggingEnabled() const;                 // Get "both" status (compatible with old interface)
    bool isUiLoggingEnabled() const { return m_uiLoggingEnabled; }
    bool isFileLoggingEnabled() const { return m_fileLoggingEnabled; }
    
    // 负能量过滤控制
    void setFilterNegativeEnergy(bool enabled);   // 设置是否过滤负能量值
    bool isFilterNegativeEnergyEnabled() const;   // 查询负能量过滤状态
    
    // Log category management
    void setCategoryEnabled(LogCategory category, bool enabled);
    bool isCategoryEnabled(LogCategory category) const;
    void setAllCategoriesEnabled(bool enabled);    // Enable/disable all categories
    static LogCategory detectCategoryFromText(const QString& text);  // Auto-detect category from log text

private slots:

    void showRC(int i);
    void showLC(int i);
    void showCC(int i);
    void on_actionWorking_Directory_triggered();

    void on_leFilebase_editingFinished();
    void saveHist(Histogram2D *hist);



    void on_actionTrapFilter_triggered();

    void on_dialSlevel_valueChanged(int value);

    void on_dial_valueChanged(int value);

    void on_dial_2_valueChanged(int value);

    void setFiltlb(int n);
    void setCountslbl(double n);
    void setCountratelbl(int n);
    void setvCountInMax(long n);
    void setv511Counts(double n);
    void setvCoinc(int n);
    void setvFWHM(double n);
    void setvSbfTime(double t);
    void on_sbTauL_valueChanged(double arg1);

    void on_sbTauR_valueChanged(double arg1);

    void on_sbLLD_valueChanged(int arg1);

    void on_sbFilt_valueChanged(int arg1);


    void on_cbInputDisplay_activated(int index);
    void on_btnOptimizeWaveform_clicked();
    void on_btnStopOptimize_clicked();
    void on_cbUseFixedFlatWidth_toggled(bool checked);
    void showTime();

    void on_actionAbout_triggered();

    void on_actionAbout_Qt_triggered();

    void on_actionQuit_triggered();

    void on_plotHist_currentChanged(int index);

    void on_Clear_clicked();

    void on_sbSaveHours_valueChanged(int arg1);

    void on_sbSaveCounts_valueChanged(double arg1);

    void on_actionRun_triggered();

    void on_actionStop_triggered();

    void on_actionReset_triggered();


    void on_actionCalibration_triggered();

    void on_cbCoincTime_currentIndexChanged(int index);

    void on_actionSave_settings_triggered();

    void on_actionLoad_Settings_triggered();

    void onLeftHistData(QVector<double>* data);
    void onRightHistData(QVector<double>* data);
    void onLeftBHistData(QVector<double>* data);
    void onRightBHistData(QVector<double>* data);
    void updateH1Sum();
    void updateB1Diff();
    void onResetH1LR();
    void onH1LCalibrationChanged(double c_k, double c_q, double v_k, double v_q);  // 左通道校准参数变化（c_k/c_q用于通道→能量，v_k/v_q用于原始值→能量）
    void onH1RCalibrationChanged(double c_k, double c_q, double v_k, double v_q);  // 右通道校准参数变化（c_k/c_q用于通道→能量，v_k/v_q用于原始值→能量）
    void onWH1LDoubleClicked();
    void onWH1RDoubleClicked();
    void onWB1LDoubleClicked();
    void onWB1RDoubleClicked();
    void onWH1SumDoubleClicked();
    void onWB1DiffDoubleClicked();

private:
    Ui::MainWindow *ui;
    QString m_logDirPath;
    QString getLogFilePath();
    void initLogDir();

    AdlinkADC adlink;
    histproducer histpr;
    QTimer *stopky;
    QString workdir;
    QString filebase;
    cbuffer *buf;
    QSettings settings;
    long cl_counter;
    bool m_uiLoggingEnabled;    // Control UI text box log output
    bool m_fileLoggingEnabled;  // Control file log output
    QMap<LogCategory, bool> m_categoryEnabled;  // Enable/disable status for each category
    void saveLog();
    AdcSetupDialog FilterDialog;
    CalibDialog *calibDialog;
    int InputDisplay;
    QThread *cADCthread;
    QThread *cHistproducer;
    //QThread *cBufthread;
    qint64 start;
    int avgcnt;
    int buffsize;
    int saveHours;
    double saveCounts;
    double saveHourCounter;
    double saveCountsCounter;
    double cps511;
    double oldCounts;
    int nScounts;
    int nShours;
    // pulse counters per second LC - LeftChannel, RC - RightChannel, CC - Coincidence
    double LC;
    double RC;
    int CC;
    temperatureWidget *twidget;
    void SaveSettings(QString file);
    void LoadSettings(QString file);
    
    QVector<double> m_h1lData;
    QVector<double> m_h1rData;
    QVector<double> m_b1lData;
    QVector<double> m_b1rData;
    QVector<double> m_h1SumData;
    QVector<double> m_b1DiffData;
    bool m_h1lDataValid;
    bool m_h1rDataValid;
    bool m_b1lDataValid;
    bool m_b1rDataValid;

    Hist1dZoomDialog *m_zoomDialog;
    int m_currentZoomDialogType;  // 当前对话框类型 (-1=无, 0=H1L, 1=H1R, 2=B1L, 3=B1R, 4=H1Sum, 5=B1Diff)
    
    // 保存左右通道的校准参数，用于组合后传递给histproducer
    double m_h1lCalib_k;  // 左通道：通道→能量转换参数（c_k）
    double m_h1lCalib_q;  // 左通道：通道→能量转换参数（c_q）
    double m_h1lCalib_v_k;  // 左通道：原始值→能量转换参数（v_k）
    double m_h1lCalib_v_q;  // 左通道：原始值→能量转换参数（v_q）
    double m_h1rCalib_k;  // 右通道：通道→能量转换参数（c_k）
    double m_h1rCalib_q;  // 右通道：通道→能量转换参数（c_q）
    double m_h1rCalib_v_k;  // 右通道：原始值→能量转换参数（v_k）
    double m_h1rCalib_v_q;  // 右通道：原始值→能量转换参数（v_q）
    bool m_h1lCalibrated;
    bool m_h1rCalibrated;
};

#endif // MAINWINDOW_H
