#include "temperaturewidget.h"
#include <qwt_plot_grid.h>
#include <qwt_picker_machine.h>
#include <QGroupBox>
#include <QRandomGenerator>
#include <qwt_symbol.h>
#include <qwt_text.h>
temperatureWidget::temperatureWidget(QWidget *parent) :
    QWidget(parent)
{
    QBoxLayout *layout = new QVBoxLayout(this);

    m_plot=new QwtPlot(this);
    m_plot->setTitle("Temperature");
    QwtPlotGrid *grid = new QwtPlotGrid;
    grid->enableYMin(true);
    grid->setMajorPen(QPen(Qt::black, 0, Qt::DotLine));
    grid->setMinorPen(QPen(Qt::gray, 0 , Qt::DotLine));
    grid->attach(m_plot);
    layout->addWidget(m_plot);
    m_Picker = new QwtPlotPicker(QwtPlot::xBottom, QwtPlot::yLeft,
        QwtPlotPicker::NoRubberBand, QwtPicker::AlwaysOn,
        m_plot->canvas());
    curveCount=0;
    connect(m_Picker, SIGNAL(selected(QPointF)),
            SLOT(OnSelect(const QPointF &)));
}

temperatureWidget::~temperatureWidget()
{
    for(int i=0;i<m_curves.size();i++)
        delete m_curves.at(i);
}

int temperatureWidget::addCurve(QString name)
{
    QwtPlotCurve *ncurve;
    ncurve=new QwtPlotCurve(name);

    QColor bg( QColor::fromHsv(curveCount,200,QRandomGenerator::global()->generate() % 100+150));
    QPen pen;
    pen.setColor(bg);
    ncurve->setPen(pen);
    QwtSymbol *sym;
    sym = new QwtSymbol( QwtSymbol::Ellipse, QBrush(bg),pen, QSize( 4, 4 ) ) ;
    ncurve->setSymbol(sym);
    m_curves<<ncurve;
    curveCount++;
    return curveCount-1;
}

void temperatureWidget::OnSelect( const QPointF& pos )
{
  m_Marker->setXValue( this->Round(pos.x()) );
  QString str = QString( "%1" )
    .arg( (int)(this->Round(pos.x())), 0, 10 );
  QwtText text(str);
  text.setBackgroundBrush(QColor(200,150,0));
  text.setFont(QFont("Helvetica", 14, QFont::Bold));
  m_Marker->setLabel(text);
  m_plot->replot();
}
double temperatureWidget::Round(double val)
{
  double ival = (double)(int)val;
  if( (val - ival) > 0.5)
    return ival+1;
  else
    return ival;
}
