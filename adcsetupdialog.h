#ifndef ADCSETUPDIALOG_H
#define ADCSETUPDIALOG_H

#include <QDialog>
#include <QSettings>
namespace Ui {
class AdcSetupDialog;
}

class AdcSetupDialog : public QDialog
{
    Q_OBJECT
    
public:
    explicit AdcSetupDialog(QWidget *parent = 0);
    ~AdcSetupDialog();
signals:
    void TauLchanged(double);
    void TauRchanged(double);
private slots:
    void on_buttonBox_accepted();

    void on_dspbTauL_valueChanged(double arg1);

    void on_dspbTauR_valueChanged(double arg1);

    void on_sbK_valueChanged(int arg1);

    void on_sbM_valueChanged(int arg1);


    void on_checkBox_stateChanged(int arg1);




    void on_cbSamplFreq_currentIndexChanged(int index);

private:
    Ui::AdcSetupDialog *ui;
    QSettings settings;
    int SamplingInterv;
};

#endif // ADCSETUPDIALOG_H
