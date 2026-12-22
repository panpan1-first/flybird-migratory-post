#pragma once

#include "types.h"
#include <QSizeF>

namespace fb {

class WindSource {
public:
    QPointF pos;
    qreal radius = kWindRadius;
    bool available = true;
    qreal cooldown = 0.0;

    bool contains(const QPointF &p) const;

    void reset()
    {
        available = true;
        cooldown = 0.0;
    }

    void step(qreal dt)
    {
        if (!available) {
            cooldown -= dt;
            if (cooldown <= 1e-9) {
                cooldown = 0.0;
                available = true;
            }
        }
    }
};

class WindField {
public:
    QPointF center;
    QSizeF size{160.0, 240.0};
    bool temporary = false;
    bool active = true;
    qreal life = 0.0;

    QRectF rect() const
    {
        return QRectF(center.x() - size.width() / 2.0, center.y() - size.height() / 2.0,
                      size.width(), size.height());
    }

    bool contains(const QPointF &p) const
    {
        return active && rect().contains(p);
    }
};

} // namespace fb
