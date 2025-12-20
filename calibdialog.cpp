#include "calibdialog.h"
#include "ui_calibdialog.h"
#include <QDebug>

CalibDialog::CalibDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::CalibDialog)
{
    ui->setupUi(this);
    loadSettings();
    connect (ui->sbPeak1LLDL, SIGNAL(valueChanged(int)),this,SLOT(changePeak1L()));
    connect (ui->sbPeak1ULDL, SIGNAL(valueChanged(int)),this,SLOT(changePeak1L()));
    connect (ui->sbPeak2LLDL, SIGNAL(valueChanged(int)),this,SLOT(changePeak2L()));
    connect (ui->sbPeak2ULDL, SIGNAL(valueChanged(int)),this,SLOT(changePeak2L()));
    connect (ui->sbPeak1LLDR, SIGNAL(valueChanged(int)),this,SLOT(changePeak1R()));
    connect (ui->sbPeak1ULDR, SIGNAL(valueChanged(int)),this,SLOT(changePeak1R()));
    connect (ui->sbPeak2LLDR, SIGNAL(valueChanged(int)),this,SLOT(changePeak2R()));
    connect (ui->sbPeak2ULDR, SIGNAL(valueChanged(int)),this,SLOT(changePeak2R()));
    connect (ui->dSBBmin0m, SIGNAL(valueChanged(double)),this,SLOT(changeBLeft()));
    connect (ui->dSBBmax0m, SIGNAL(valueChanged(double)),this,SLOT(changeBLeft()));
    connect (ui->sbBmin0e, SIGNAL(valueChanged(int)),this,SLOT(changeBLeft()));
    connect (ui->sbBmax0e, SIGNAL(valueChanged(int)),this,SLOT(changeBLeft()));

    connect (ui->dSBBmin1m, SIGNAL(valueChanged(double)),this,SLOT(changeBRight()));
    connect (ui->dSBBmax1m, SIGNAL(valueChanged(double)),this,SLOT(changeBRight()));
    connect (ui->sbBmin1e, SIGNAL(valueChanged(int)),this,SLOT(changeBRight()));
    connect (ui->sbBmax1e, SIGNAL(valueChanged(int)),this,SLOT(changeBRight()));






    }

CalibDialog::~CalibDialog()
{
    delete ui;
}

void CalibDialog::loadSettings()
{
    ui->dsbPeak1EL->setValue(settings.value("Peak1E0",511.0).toDouble());
    ui->dsbPeak2EL->setValue(settings.value("Peak2E0",1274.537).toDouble());
    ui->sbPeak1LLDL->setValue(settings.value("Peak1LLD0",0).toInt());
    ui->sbPeak2LLDL->setValue(settings.value("Peak2LLD0",5000).toInt());
    ui->sbPeak1ULDL->setValue(settings.value("Peak1ULD0",4000).toInt());
    ui->sbPeak2ULDL->setValue(settings.value("Peak2ULD0",9900).toInt());

    ui->dsbPeak1ER->setValue(settings.value("Peak1E1",511.0).toDouble());
    ui->dsbPeak2ER->setValue(settings.value("Peak2E1",1274.537).toDouble());
    ui->sbPeak1LLDR->setValue(settings.value("Peak1LLD1",0).toInt());
    ui->sbPeak2LLDR->setValue(settings.value("Peak2LLD1",5000).toInt());
    ui->sbPeak1ULDR->setValue(settings.value("Peak1ULD1",4000).toInt());
    ui->sbPeak2ULDR->setValue(settings.value("Peak2ULD1",9900).toInt());

    ui->dSBBmax0m->setValue(settings.value("Bmax0m",-1).toDouble());
    ui->dSBBmax1m->setValue(settings.value("Bmax1m",-1).toDouble());
    ui->dSBBmin0m->setValue(settings.value("Bmin0m",-1).toDouble());
    ui->dSBBmin1m->setValue(settings.value("Bmin1m",-1).toDouble());
    ui->sbBmax0e->setValue(settings.value("Bmax0e",8).toInt());
    ui->sbBmax1e->setValue(settings.value("Bmax1e",8).toInt());
    ui->sbBmin0e->setValue(settings.value("Bmin0e",8).toInt());
    ui->sbBmin1e->setValue(settings.value("Bmin1e",8).toInt());
}

void CalibDialog::saveSettings()
{
    settings.setValue("Peak1E0",ui->dsbPeak1EL->value());
    settings.setValue("Peak2E0",ui->dsbPeak2EL->value());
    settings.setValue("Peak1LLD0",ui->sbPeak1LLDL->value());
    settings.setValue("Peak2LLD0",ui->sbPeak2LLDL->value());
    settings.setValue("Peak1ULD0",ui->sbPeak1ULDL->value());
    settings.setValue("Peak2ULD0",ui->sbPeak2ULDL->value());
    settings.setValue("Peak1LLD2",ui->sbPeak1LLDL->value());
    settings.setValue("Peak2LLD2",ui->sbPeak2LLDL->value());
    settings.setValue("Peak1ULD2",ui->sbPeak1ULDL->value());
    settings.setValue("Peak2ULD2",ui->sbPeak2ULDL->value());

    settings.setValue("Peak1E1",ui->dsbPeak1ER->value());
    settings.setValue("Peak2E1",ui->dsbPeak2ER->value());


    settings.setValue("Peak1LLD1",ui->sbPeak1LLDR->value());
    settings.setValue("Peak2LLD1",ui->sbPeak2LLDR->value());
    settings.setValue("Peak1ULD1",ui->sbPeak1ULDR->value());
    settings.setValue("Peak2ULD1",ui->sbPeak2ULDR->value());
    settings.setValue("Peak1LLD3",ui->sbPeak1LLDR->value());
    settings.setValue("Peak2LLD3",ui->sbPeak2LLDR->value());
    settings.setValue("Peak1ULD3",ui->sbPeak1ULDR->value());
    settings.setValue("Peak2ULD3",ui->sbPeak2ULDR->value());


    settings.setValue("Bmin0",ui->dSBBmin0m->value()*exp(log(10.0)*ui->sbBmin0e->value()));
    settings.setValue("Bmax0",ui->dSBBmax0m->value()*exp(log(10.0)*ui->sbBmax0e->value()));
    settings.setValue("Bmin1",ui->dSBBmin1m->value()*exp(log(10.0)*ui->sbBmin1e->value()));
    settings.setValue("Bmax1",ui->dSBBmax1m->value()*exp(log(10.0)*ui->sbBmax1e->value()));
    settings.setValue("Bmax0m",ui->dSBBmax0m->value());
    settings.setValue("Bmax1m",ui->dSBBmax1m->value());
    settings.setValue("Bmin0m",ui->dSBBmin0m->value());
    settings.setValue("Bmin1m",ui->dSBBmin1m->value());
    settings.setValue("Bmax0e",ui->sbBmax0e->value());
    settings.setValue("Bmax1e",ui->sbBmax1e->value());
    settings.setValue("Bmin0e",ui->sbBmin0e->value());
    settings.setValue("Bmin1e",ui->sbBmin1e->value());



}

void CalibDialog::on_buttonBox_accepted()
{
    saveSettings();
}

void CalibDialog::changePeak1L()
{

    emit peak1L(ui->sbPeak1LLDL->value(),ui->sbPeak1ULDL->value());
}

void CalibDialog::changePeak1R()
{
    emit peak1R(ui->sbPeak1LLDR->value(),ui->sbPeak1ULDR->value());
}

void CalibDialog::changePeak2L()
{
    emit peak2L(ui->sbPeak2LLDL->value(),ui->sbPeak2ULDL->value());
}

void CalibDialog::changePeak2R()
{
    emit peak2R(ui->sbPeak2LLDR->value(),ui->sbPeak2ULDR->value());
}

void CalibDialog::changeBLeft()
{   
    double min=ui->dSBBmin0m->value()*exp(log(10.0)*ui->sbBmin0e->value());
    double max=ui->dSBBmax0m->value()*exp(log(10.0)*ui->sbBmax0e->value());
    if(min>max)max=min;
    qDebug()<<"左侧范围从"<<min<<"到"<<max;
    emit bL(min,max);
}

void CalibDialog::changeBRight()
{
    double min=ui->dSBBmin1m->value()*exp(log(10.0)*ui->sbBmin1e->value());
    double max=ui->dSBBmax1m->value()*exp(log(10.0)*ui->sbBmax1e->value());
    qDebug()<<"右侧范围从"<<min<<"到"<<max;
    emit bR(min,max);
}

