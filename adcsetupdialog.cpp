#include "adcsetupdialog.h"
#include "ui_adcsetupdialog.h"
#include <QDebug>
#include <QMessageBox>

AdcSetupDialog::AdcSetupDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::AdcSetupDialog)
{
    ui->setupUi(this);
    ui->sbK->setValue(settings.value("K",150).toInt());
    ui->sbK_2->setValue(settings.value("K2",32).toInt());
    ui->sbM->setValue(settings.value("M",20).toInt());
    ui->sbBuffeSize->setValue(settings.value("BuffSize",1000000).toInt());
    ui->dsbResolution->setValue(settings.value("resolution",0.066).toDouble());
    ui->dspbTauL->setValue(settings.value("TauL",45.0).toDouble());
    ui->dspbTauR->setValue(settings.value("TauR",45.0).toDouble());
    QString text;
    text=QString::number((ui->sbM->value()+2*ui->sbK->value())/60.0)+" uS";
    ui->lblshptime->setText(text);
    SamplingInterv=settings.value("sampintrv",3).toInt();
    ui->cbdInputRange->setCurrentIndex(settings.value("InputRange",0).toInt());
    switch(SamplingInterv){
     case 1:ui->cbSamplFreq->setCurrentIndex(0);break;
     case 2:ui->cbSamplFreq->setCurrentIndex(1);break;
     case 3:ui->cbSamplFreq->setCurrentIndex(2);break;
     case 4:ui->cbSamplFreq->setCurrentIndex(3);break;
     case 5:ui->cbSamplFreq->setCurrentIndex(4);break;
     case 6:ui->cbSamplFreq->setCurrentIndex(5);break;
     case 10:ui->cbSamplFreq->setCurrentIndex(6);break;
     default:ui->cbSamplFreq->setCurrentIndex(7);break;
    }

    text=QString::number((ui->sbM->value())/60.0)+" uS";
    ui->lbM->setText(text);
    text=QString::number((ui->sbK->value())/60.0)+" uS";
    ui->lbK->setText(text);
    ui->sbSenzor->setValue(settings.value("Senzor",3).toInt());
    ui->sbTempAL->setValue(settings.value("TempAL",0.0145).toDouble());
    ui->sbTempAR->setValue(settings.value("TempAR",0.0134).toDouble());
    ui->sbTempBL->setValue(settings.value("TempAL",0.7667).toDouble());
    ui->sbTempBR->setValue(settings.value("TempAL",0.7212).toDouble());
    ui->checkBox->setChecked(settings.value("TempControl",true).toBool());
    ui->comboBox->setCurrentIndex(settings.value("ADCMODE",0).toInt());
    ui->sbGainL->setValue(settings.value("GainL",0.0003).toDouble());
    ui->sbGainR->setValue(settings.value("GainR",0.0003).toDouble());

}

AdcSetupDialog::~AdcSetupDialog()
{
    delete ui;
}

void AdcSetupDialog::on_buttonBox_accepted()
{
    settings.setValue("K",ui->sbK->value());
    settings.setValue("M",ui->sbM->value());
    settings.setValue("K2",ui->sbK_2->value());
    settings.setValue("BuffSize",ui->sbBuffeSize->value());
    settings.setValue("resolution",ui->dsbResolution->value());
    settings.setValue("sampintrv",SamplingInterv);
    settings.setValue("TauL",ui->dspbTauL->value());
    settings.setValue("TauR",ui->dspbTauR->value());
    settings.setValue("TempAL",ui->sbTempAL->value());
    settings.setValue("TempAR",ui->sbTempAR->value());
    settings.setValue("TempBL",ui->sbTempBL->value());
    settings.setValue("TempBR",ui->sbTempBR->value());
    settings.setValue("Senzor",ui->sbSenzor->value());
    settings.setValue("TempControl",ui->checkBox->isChecked());
    settings.setValue("ADCMODE",ui->comboBox->currentIndex());
    settings.setValue("GainL",ui->sbGainL->value());
    settings.setValue("GainR",ui->sbGainR->value());
    settings.setValue("InputRange",ui->cbdInputRange->currentIndex());
    QMessageBox msgbox;
    msgbox.setText(tr("To apply changes please restart application."));
    msgbox.exec();
}

void AdcSetupDialog::on_dspbTauL_valueChanged(double arg1)
{
    emit TauLchanged(arg1);
}

void AdcSetupDialog::on_dspbTauR_valueChanged(double arg1)
{
    emit TauRchanged(arg1);
}

void AdcSetupDialog::on_sbK_valueChanged(int arg1)
{
    ui->lblshptime->setText(QString::number((ui->sbM->value()+2*arg1)/60.0)+" uS");
    ui->lbK->setText(QString::number(arg1/60.0)+" uS");
}

void AdcSetupDialog::on_sbM_valueChanged(int arg1)
{
    ui->lblshptime->setText(QString::number((ui->sbK->value()*2+arg1)/60.0)+ "uS");
    ui->lbM->setText(QString::number(arg1/60.0)+ "uS");
}


void AdcSetupDialog::on_checkBox_stateChanged(int arg1)
{
    qDebug()<<"temperature control"<<arg1;
}



void AdcSetupDialog::on_cbSamplFreq_currentIndexChanged(int index)
{
    switch(index){
     case 0:SamplingInterv=1;break; //60Msps
     case 1:SamplingInterv=2;break; //30Msps
     case 2:SamplingInterv=3;break; //20MSps
     case 3:SamplingInterv=4;break; //15Msps
     case 4:SamplingInterv=5;break; //12MSps
     case 5:SamplingInterv=6;break; //10MSps
     case 6:SamplingInterv=10;break; //6MSps
     default: SamplingInterv=12;break; //5MSps

    }
}
