#include "Bird.h"

namespace fb {

namespace {
constexpr qreal kHorizontalSpeed = 160.0;

QRectF centeredRect(const QPointF &c, qreal w, qreal h)
{
    return QRectF(c.x() - w / 2.0, c.y() - h / 2.0, w, h);
}
} // namespace

Bird::Bird() = default;

QRectF Bird::rect() const
{
    return centeredRect(pos, kBirdColW, kBirdColH);
}

void Bird::reset(const QPointF &spawn)
{
    pos = spawn;
    velocity = QPointF(0.0, 0.0);
    facingRight = true;
    grounded = false;
    carryCount = 0;
}

void Bird::flap()
{
    velocity.setY(flapSpeed());
    grounded = false;
}

void Bird::step(qreal dt, bool leftKey, bool rightKey, bool inWind)
{
    // 水平速度不累积；朝左/右仅由 A/D 控制，同时按下时互相抵消
    const bool hasLeft = leftKey;
    const bool hasRight = rightKey;
    if (hasLeft && !hasRight)
        facingRight = false;
    else if (hasRight && !hasLeft)
        facingRight = true;

    if (hasLeft && !hasRight)
        velocity.setX(-kHorizontalSpeed);
    else if (hasRight && !hasLeft)
        velocity.setX(kHorizontalSpeed);
    else
        velocity.setX(0.0);

    // 半隐式欧拉：先积分速度，再积分位置
    velocity.ry() += gravity() * dt;
    if (inWind) {
        // 风场只对鸟额外施加一次向上的加速度（需求 FR-06 / 4.2）
        velocity.ry() -= 1800.0 * dt;
        if (velocity.y() < -300.0)
            velocity.setY(-300.0);
    }
    if (velocity.y() > maxFallSpeed())
        velocity.setY(maxFallSpeed());

    pos.rx() += velocity.x() * dt;
    pos.ry() += velocity.y() * dt;
}

} // namespace fb
