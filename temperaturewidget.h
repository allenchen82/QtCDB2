#ifndef TEMPERATUREWIDGET_H
#define TEMPERATUREWIDGET_H

#include <QWidget>
#include <qwt_plot.h>
#include <qwt_plot_marker.h>
#include <qwt_plot_zoomer.h>
#include <qwt_plot_picker.h>
#include <qwt_plot_curve.h>


#include <QBoxLayout>
class temperatureWidget : public QWidget
{
    Q_OBJECT
public:
    explicit temperatureWidget(QWidget *parent = 0);
    ~temperatureWidget();
    int addCurve(QString name);
signals:
    
public slots:
protected slots:

  void OnSelect(const QPointF &pos );
private:
    double Round(double val);
    QwtPlot *m_plot;
    QwtPlotMarker*  m_Marker;
    QwtPlotPicker*  m_Picker;
    QwtPlotZoomer*  m_Zoomer;
    QVector<QwtPlotCurve*> m_curves;
    int curveCount;
};

#endif // TEMPERATUREWIDGET_H
