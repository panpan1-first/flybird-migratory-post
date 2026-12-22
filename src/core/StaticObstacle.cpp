#include "StaticObstacle.h"

namespace fb {

ContactSide StaticObstacle::contactSide(const QRectF &other) const
{
    if (!rect.intersects(other))
        return ContactSide::None;

    const qreal leftPen = other.right() - rect.left();
    const qreal rightPen = rect.right() - other.left();
    const qreal topPen = other.bottom() - rect.top();
    const qreal bottomPen = rect.bottom() - other.top();

    const qreal minPen = qMin(qMin(leftPen, rightPen), qMin(topPen, bottomPen));
    const qreal eps = 0.01;

    // 同深度优先级：Top > Left/Right > Bottom
    if (topPen <= minPen + eps)
        return ContactSide::Top;
    if (leftPen <= minPen + eps)
        return ContactSide::Left;
    if (rightPen <= minPen + eps)
        return ContactSide::Right;
    return ContactSide::Bottom;
}

void StaticObstacle::pushOut(ContactSide side, const QRectF &obstacle, QPointF &center,
                             QPointF &velocity, qreal halfW, qreal halfH)
{
    switch (side) {
    case ContactSide::Top:
        center.setY(obstacle.top() - halfH);
        if (velocity.y() > 0.0)
            velocity.setY(0.0);
        break;
    case ContactSide::Bottom:
        center.setY(obstacle.bottom() + halfH);
        if (velocity.y() < 0.0)
            velocity.setY(0.0);
        break;
    case ContactSide::Left:
        center.setX(obstacle.left() - halfW);
        if (velocity.x() > 0.0)
            velocity.setX(0.0);
        break;
    case ContactSide::Right:
        center.setX(obstacle.right() + halfW);
        if (velocity.x() < 0.0)
            velocity.setX(0.0);
        break;
    case ContactSide::None:
        break;
    }
}

} // namespace fb
