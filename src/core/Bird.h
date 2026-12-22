#pragma once

#include "types.h"

namespace fb {

class Bird {
public:
    QPointF pos;
    QPointF velocity;
    bool facingRight = true;
    bool grounded = false;
    int carryCount = 0;

    Bird();

    qreal gravity() const { return 900.0 + 120.0 * carryCount; }
    qreal flapSpeed() const { return -300.0 + 30.0 * carryCount; }
    qreal maxFallSpeed() const { return 420.0 + 30.0 * carryCount; }

    QRectF rect() const;
    QPointF center() const { return pos; }

    void reset(const QPointF &spawn);
    void flap();
    void step(qreal dt, bool leftKey, bool rightKey, bool inWind);
};

} // namespace fb
