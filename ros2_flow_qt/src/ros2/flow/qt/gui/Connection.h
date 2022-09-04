#pragma once

#include <memory>
#include <iostream>
#include <QtCore/QObject>
#include <QVariant>
#include <memory>
#include <QtWidgets/QGraphicsObject>
#include <QStyleOptionGraphicsItem>
#include <QPainter>
#include <QVector2D>
#include <limits>


#include <ros2/flow/qt/gui/StyleCollection.h>
#include <ros2/flow/qt/gui/Component.h>

namespace ros2::flow::qt::gui {

class Connection : public QGraphicsObject {
    Q_OBJECT
public:

    typedef ros2::flow::gui::FlowObject FlowObject;
    typedef ros2::flow::gui::FlowData FlowData;
    typedef ros2::flow::gui::FlowContext FlowContext;

//    FlowData * din,FlowData * dout
    Connection(FlowData * src,FlowData * dst)
    : m_src(src)
    , m_dst(dst) {
        setFlag(QGraphicsItem::ItemIsMovable, false);
        setFlag(QGraphicsItem::ItemIsFocusable, false);
        setFlag(QGraphicsItem::ItemIsSelectable, true);

        setCacheMode( QGraphicsItem::DeviceCoordinateCache );

//        setZValue(-1.0);
//        dout->getData()->addInput(din->getData());
//        dout->getData()->setLink(din->getData());

        setVisible(true);

//        m_inputData->addConnection(this);
//        m_outputData->addConnection(this);


    }

    QPointF getInPos() const {
        auto v = m_src->getObject()->getPos() + m_src->getInPos();
        return QPointF(v[0],v[1]);
    }

    QPointF getOutPos() const {
        auto v = m_dst->getObject()->getPos() + m_dst->getOutPos();
        return QPointF(v[0],v[1]);
    }

    QRectF boundingRect() const override {
        return cubicPath(getInPos(),getOutPos()).boundingRect();
    }

    static QPainterPath cubicPath(const QPointF & src,const QPointF & dst) {
        double xDistance = src.x() - dst.x();
        //  double ratio1 = 0.5;

        double defaultOffset = 200;
        double minimumx = qMin(defaultOffset, std::abs(xDistance));
        minimumx = qMax(100.0, minimumx);
        //  if (xDistance<0) minimumx*=-1.0;

        //  double yDistance = source().y() - sink().y();
        //  double ratio2 = 0.125;

        //  double minimumy = qMin(defaultOffset, std::abs(yDistance));
        //  if (yDistance<0) minimumy*=-1.0;

        //  c1 = source();
        //  c2 = sink();

        QPointF c1=QPointF (src.x() - minimumx,src.y());
//        else c1=QPointF (src.x() + minimumx,src.y());

        QPointF c2=QPointF (dst.x() + minimumx,dst.y());
//        else c2=QPointF (dst.x() + minimumx,dst.y());

        // cubic spline
        QPainterPath cubic(src);
        cubic.cubicTo(c1,c2,dst);
//        cubic.lineTo(m_dst);

        return cubic;
    }

    void paint(QPainter* painter,QStyleOptionGraphicsItem const* option, QWidget* /*widget*/ = 0) override {
//        if (m_handler->getInput()->hidden() || m_handler->getOutput()->hidden()) return;

        painter->setClipRect(option->exposedRect);
        QPainterPath cubic = cubicPath(getInPos(),getOutPos());

        QPen p;
        if (isSelected()) {
            p.setWidth(2 * ConnectionStyle::LineWidth);
            p.setColor(ConnectionStyle::SelectedHaloColor);
        } else {
            p.setWidth(ConnectionStyle::LineWidth);
            p.setColor(ConnectionStyle::NormalColor);
        }

        painter->setPen(p);
        painter->setBrush(Qt::NoBrush);
        painter->drawPath(cubic);

//        std::cout <<  "<" << std::this_thread::get_id() << " connection paint " << std::endl;
    }

    void mousePressEvent(QGraphicsSceneMouseEvent *event) override {
        double dist = closestDistOnPath(event->pos(),cubicPath(getInPos(),getOutPos()));

        if (dist < 300.0) event->accept();
        else event->ignore();
    }

    double closestDistOnPath(const QPointF &point, const QPainterPath &path)
    {
        double d, minDist = std::numeric_limits<double>::max();

        if (path.isEmpty()) return minDist;

        auto vec = QVector2D(point);
        auto poly = path.toFillPolygon();
        QVector2D p, q, v, u, minVec;

        for (int k=0; k < poly.count() - 1; k++)
        {
            p = QVector2D(poly.at(k));
            if (k == poly.count() - 1)
                k = -1;
            q = QVector2D(poly.at(k+1));
            v = q - p;
            u = v.normalized();
            d = QVector2D::dotProduct(u, vec - p);

            if (d < 0.0f) {
                d = (vec - p).lengthSquared();

                if (d < minDist)
                {
                    minDist = d;
                    minVec = p;
                }
            }
            else if (d*d > v.lengthSquared())
            {
                d = (vec - q).lengthSquared();

                if (d < minDist)
                {
                    minDist = d;
                    minVec = q;
                }
            }
            else {
                u *= d;
                u += p;
                d = (vec - u).lengthSquared();

                if (d < minDist)
                {
                    minDist = d;
                    minVec = u;
                }
            }
        }

        return minDist;
    }

    FlowData * getInput() { return m_src; }

    FlowData * getOutput() { return m_dst; }

private :
    FlowData * m_src;
    FlowData * m_dst;

};

}
