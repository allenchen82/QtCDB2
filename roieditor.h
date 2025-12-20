// based on qwt6.1 itemeditor example

#ifndef ROIEDITOR_H
#define ROIEDITOR_H
#include <QObject>
#include <QRegion>
#include <QPointer>
#include <qwt_widget_overlay.h>

class QwtPlot;
class QwtPlotZoneItem;
class QPainter;
class QPoint;

class ROIeditor : public QObject
{
    Q_OBJECT
public:
    enum Mode
       {
           NoMask,
           Mask,
           AlphaMask,
           AlphaMaskRedraw,
           AlphaMaskCopyMask
       };

    ROIeditor(QwtPlot *);
    virtual ~ROIeditor();

    const QwtPlot *plot() const;
    QwtPlot *plot();

    virtual void setEnabled(bool on);
    bool isEnabled() const;

    void drawOverlay( QPainter *) const;
    QRegion maskHint() const;

    virtual bool eventFilter(QObject *, QEvent *);

    void setMode(Mode mode);
    Mode mode() const;
private:
    bool pressed( const QPoint &);
    bool moved(const QPoint &);
    void released( const QPoint &);
    QwtPlotZoneItem* itemAt(const QPoint& ) const;
    void raiseItem( QwtPlotZoneItem *);
    QRegion maskHint( QwtPlotZoneItem *) const;
    void setItemVisible(QwtPlotZoneItem *item, bool on);

    bool d_isEnabled;
    QPointer<QwtWidgetOverlay> d_overlay;

    //Mouse positions
    QPointF d_currentPos;
    QwtPlotZoneItem* d_editedItem;
    Mode d_mode;

};

#endif // ROIEDITOR_H
