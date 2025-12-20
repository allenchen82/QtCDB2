#include "roieditor.h"
#include <qwt_plot.h>
#include <qwt_plot_canvas.h>
#include <qwt_scale_map.h>
#include <qwt_plot_zoneitem.h>
#include <qevent.h>
#include <QPainter>
#include <QDebug>

class Overlay: public QwtWidgetOverlay
{
public:
    Overlay(QWidget *parent, ROIeditor *editor):
        QwtWidgetOverlay(parent),
        d_editor(editor)
    {

        switch(editor->mode())
        {
         case ROIeditor::NoMask:
         {
          setMaskMode(QwtWidgetOverlay::NoMask);
          setRenderMode(QwtWidgetOverlay::AutoRenderMode);
          break;
         }
         case ROIeditor::Mask:
        {
          setMaskMode(QwtWidgetOverlay::MaskHint);
          setRenderMode(QwtWidgetOverlay::AutoRenderMode);
          break;
        }
        case ROIeditor::AlphaMask:
       {
         setMaskMode(QwtWidgetOverlay::AlphaMask);
         setRenderMode(QwtWidgetOverlay::AutoRenderMode);
         break;
       }
        case ROIeditor::AlphaMaskRedraw:
       {
         setMaskMode(QwtWidgetOverlay::AlphaMask);
         setRenderMode(QwtWidgetOverlay::DrawOverlay);
         break;
       }
        case ROIeditor::AlphaMaskCopyMask:
       {
         setMaskMode(QwtWidgetOverlay::AlphaMask);
         setRenderMode(QwtWidgetOverlay::CopyAlphaMask);
         break;
       }
      }
    }
protected:
    virtual void drawOverlay(QPainter *painter) const
    {
        d_editor->drawOverlay(painter);
    }
    virtual QRegion maskHint() const
    {
        return d_editor->maskHint();
    }
private:
    ROIeditor *d_editor;
};



ROIeditor::ROIeditor(QwtPlot * plot) :
    QObject(plot),
    d_isEnabled(false),
    d_overlay(NULL),
    d_mode(Mask)
{
    setEnabled(true);
}

ROIeditor::~ROIeditor()
{
    delete d_overlay;
}

QwtPlot *ROIeditor::plot()
{
    return qobject_cast<QwtPlot *>( parent());
}

const QwtPlot * ROIeditor::plot() const
{
    return qobject_cast<const QwtPlot *> ( parent());
}

void ROIeditor::setMode(Mode mode)
{
    d_mode=mode;
}
ROIeditor::Mode ROIeditor::mode() const
{
    return d_mode;
}

void ROIeditor::setEnabled(bool on)
{
    if(on==d_isEnabled )
        return;

    QwtPlot *plot = qobject_cast<QwtPlot *>( parent());
    if(plot)
    {
        d_isEnabled = on;
        if(on)
        {
            plot->canvas()->installEventFilter( this);
        }
        else
        {
            plot->canvas()->removeEventFilter(this);
            delete d_overlay;
            d_overlay = NULL;
        }
    }
}

bool ROIeditor::isEnabled()const
{
    return d_isEnabled;
}

void ROIeditor::drawOverlay(QPainter * painter) const
{

    const QwtPlot *plot = this->plot();
        if ( plot == NULL || d_editedItem == NULL )
            return;

        const QwtScaleMap xMap = plot->canvasMap( d_editedItem->xAxis() );
        const QwtScaleMap yMap = plot->canvasMap( d_editedItem->yAxis() );

        painter->setRenderHint( QPainter::Antialiasing,
            d_editedItem->testRenderHint( QwtPlotItem::RenderAntialiased ) );
        d_editedItem->draw( painter, xMap, yMap,
            plot->canvas()->contentsRect() );
}

bool ROIeditor::eventFilter(QObject *object, QEvent* event)
{

    QwtPlot *plot = qobject_cast<QwtPlot *>( parent());
    if(plot && object == plot->canvas())
    {

        switch(event->type())
        {
        case QEvent::MouseButtonPress:
        {

            const QMouseEvent* mouseEvent =
                    dynamic_cast<QMouseEvent* >( event );

            if ( d_overlay == NULL &&
                 mouseEvent->button() == Qt::LeftButton )
            {
                const bool accepted = pressed( mouseEvent->pos());
                if(accepted)
                {

                    d_overlay = new Overlay(plot->canvas(), this);
                    d_overlay->updateOverlay();
                    d_overlay->show();
                }

            }
            break;
        }
        case QEvent::MouseMove:
        {
            if(d_overlay)
            {
             const QMouseEvent* mouseEvent=
                     dynamic_cast<QMouseEvent*>( event);
             const bool accepted = moved(mouseEvent->pos());
             if(accepted)
                 d_overlay->updateOverlay();

            }
            break;
        }
        case QEvent::MouseButtonRelease:
        {
            const QMouseEvent* mouseEvent=
                    static_cast<QMouseEvent* >(event);
            if( d_overlay && mouseEvent->button()==Qt::LeftButton)
            {
                released(mouseEvent->pos());
                delete d_overlay;
                d_overlay=NULL;
            }
            break;
        }
        default:
            break;
    }
        return false;
    }
    return QObject::eventFilter(object, event);
}

bool ROIeditor::pressed(const QPoint &pos)
{

    d_editedItem = itemAt(pos);

    if( d_editedItem)
    {
        d_currentPos=pos;
        setItemVisible(d_editedItem, false);
        return true;
    }
    return false;
}

bool ROIeditor::moved(const QPoint &pos)
{
    if (plot()==NULL)
        return false;
    const QwtScaleMap xMap=plot()->canvasMap( d_editedItem->xAxis());
    const QwtScaleMap yMap=plot()->canvasMap(d_editedItem->yAxis());

    const QPointF p1 = QwtScaleMap::invTransform(xMap,yMap,d_currentPos);
    const QPointF p2 = QwtScaleMap::invTransform(xMap,yMap,pos);
    d_editedItem->setInterval(p2.x(),p1.x());//   ->shape().translated( p2 - p1 );
    d_currentPos = pos;

       return true;

}

void ROIeditor::released(const QPoint &pos)
{
    Q_UNUSED( pos );

       if ( d_editedItem  )
       {
           raiseItem( d_editedItem );
           setItemVisible( d_editedItem, true );
       }
}

QwtPlotZoneItem *ROIeditor::itemAt(const QPoint &pos) const
{
    qDebug()<<"call item At"<<pos;
    const QwtPlot *plot = this->plot();
        if ( plot == NULL )
            return NULL;

        // translate pos into the plot coordinates
        double coords[ QwtPlot::axisCnt ];
        coords[ QwtPlot::xBottom ] =
            plot->canvasMap( QwtPlot::xBottom ).invTransform( pos.x() );
        coords[ QwtPlot::xTop ] =
            plot->canvasMap( QwtPlot::xTop ).invTransform( pos.x() );
        coords[ QwtPlot::yLeft ] =
            plot->canvasMap( QwtPlot::yLeft ).invTransform( pos.y() );
        coords[ QwtPlot::yRight ] =
            plot->canvasMap( QwtPlot::yRight ).invTransform( pos.y() );


        qDebug()<<"coords"<<coords[0]<<coords[1]<<coords[2]<<coords[3];

        QwtPlotItemList items = plot->itemList();

        qDebug()<<"num of items"<<items.size();
        for ( int i = items.size() - 1; i >= 0; i-- )
        {

            QwtPlotItem *item = items[ i ];
            //qDebug()<<item->rtti()<<" a chcem"<<QwtPlotItem::Rtti_PlotZone;
            if ( item->isVisible() &&
                item->rtti() == QwtPlotItem::Rtti_PlotZone )
            {
                qDebug()<<"idem";
                QwtPlotZoneItem *zoneItem = static_cast<QwtPlotZoneItem *>( item );
                const QPointF p( coords[ item->xAxis() ], coords[ item->yAxis() ] );

                if ( zoneItem->boundingRect().contains( p ))
                {
                    qDebug()<<"trafil si";
                    return zoneItem;
                }
            }
        }

        return NULL;
}



void ROIeditor::raiseItem(QwtPlotZoneItem *zoneItem)
{
    qDebug()<<"raiseItem";
     const QwtPlot *plot = this->plot();
     if ( plot == NULL || zoneItem == NULL )
         return;

     const QwtPlotItemList items = plot->itemList();
     for ( int i = items.size() - 1; i >= 0; i-- )
     {
         QwtPlotItem *item = items[ i ];
         if ( zoneItem == item )
             return;

         if ( item->isVisible() &&
             item->rtti() == QwtPlotItem::Rtti_PlotShape )
         {
             zoneItem->setZ( item->z() + 1 );
             return;
         }
     }
}

QRegion ROIeditor::maskHint(QwtPlotZoneItem *zoneItem) const
{
    qDebug()<<"maskHint";
    const QwtPlot *plot = this->plot();
        if ( plot == NULL || zoneItem == NULL )
            return QRegion();

        const QwtScaleMap xMap = plot->canvasMap( zoneItem->xAxis() );
        const QwtScaleMap yMap = plot->canvasMap( zoneItem->yAxis() );

        QRect rect = QwtScaleMap::transform( xMap, yMap,
                                             zoneItem->boundingRect()).toRect();//->shape().boundingRect() ).toRect();

        const int m = 5; // some margin for the pen
        return rect.adjusted( -m, -m, m, m );
}

void ROIeditor::setItemVisible(QwtPlotZoneItem *item, bool on)
{
    if ( plot() == NULL || item == NULL || item->isVisible() == on )
            return;

        const bool doAutoReplot = plot()->autoReplot();
        plot()->setAutoReplot( false );

        item->setVisible( on );

        plot()->setAutoReplot( doAutoReplot );

        /*
          Avoid replot with a full repaint of the canvas.
          For special combinations - f.e. using the
          raster paint engine on a remote display -
          this makes a difference.
         */

        QwtPlotCanvas *canvas =
            qobject_cast<QwtPlotCanvas *>( plot()->canvas() );
        if ( canvas )
            canvas->invalidateBackingStore();

        plot()->canvas()->update( maskHint( item ) );
}


QRegion ROIeditor::maskHint() const
{
    return maskHint( d_editedItem );
}
