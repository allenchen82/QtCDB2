#ifndef HIST1DZOOMDIALOG_H
#define HIST1DZOOMDIALOG_H

#include <QDialog>
#include <QVBoxLayout>
#include "hist1dplot.h"

class Hist1dZoomDialog : public QDialog
{
    Q_OBJECT

public:
    explicit Hist1dZoomDialog(QWidget *parent = nullptr);
    ~Hist1dZoomDialog();
    
    void setData(QVector<double>* data);
    void setTitle(const QString& title);
    
    // 获取内部的 plot 指针，用于信号-槽连接
    Hist1dplot* getPlot() const { return m_plot; }

private:
    Hist1dplot *m_plot;
    QVBoxLayout *m_layout;
    QString m_title;
};

#endif // HIST1DZOOMDIALOG_H

