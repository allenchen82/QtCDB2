#ifndef CALIBDIALOG_H
#define CALIBDIALOG_H

#include <QDialog>
#include <QSettings>

namespace Ui {
class CalibDialog;
}

class CalibDialog : public QDialog
{
    Q_OBJECT
    
public:
    explicit CalibDialog(QWidget *parent = 0);
    ~CalibDialog();
signals:
    void peak1L(double LLD,double ULD);
    void peak1R(double LLD,double ULD);
    void peak2L(double LLD,double ULD);
    void peak2R(double LLD,double ULD);
    void bL(double min,double max);
    void bR(double min, double max);
private slots:
    void on_buttonBox_accepted();
    void changePeak1L();
    void changePeak1R();
    void changePeak2L();
    void changePeak2R();
    void changeBLeft();
    void changeBRight();
private:
    void loadSettings();
    void saveSettings();



    Ui::CalibDialog *ui;
    QSettings settings;
};

#endif // CALIBDIALOG_H
