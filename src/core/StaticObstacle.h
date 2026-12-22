#pragma once

#include "types.h"

namespace fb {

class StaticObstacle {
public:
    QString id;
    QRectF rect;
    bool safeTop = false;
    QString recoveryPointId;

    ContactSide contactSide(const QRectF &other) const;
    static void pushOut(ContactSide side, const QRectF &obstacle, QPointF &center,
                        QPointF &velocity, qreal halfW, qreal halfH);
};

} // namespace fb
