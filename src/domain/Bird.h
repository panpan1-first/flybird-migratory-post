#ifndef BIRD_H
#define BIRD_H

#include <QPointF>
#include <QRectF>

#include "Types.h"

class Bird
{
public:
    explicit Bird(const QPointF &position = QPointF(140.0, 980.0));

    bool flap();
    void updatePosition(qreal dt);
    void reset(const QPointF &position);
    void applyLoad(int count);

    void storeWind();
    bool hasStoredWind() const;
    bool consumeWind();
    void windForce(qreal liftAcceleration, qreal maxUpwardSpeed, qreal dt);

    QRectF collisionRect() const;
    void setHorizontalInput(int input);
    void standOn(qreal topY);
    void resolvePenetration(const QRectF &obstacleBounds, ContactSide side);
    void clampTop(qreal worldTop);
    void clampBottom(qreal worldBottom);
    void clampHorizontally(qreal worldWidth);

    QPointF position() const;
    QPointF velocity() const;
    qreal gravity() const;
    qreal flapStrength() const;
    qreal maxFallSpeed() const;
    qreal horizontalSpeed() const;
    qreal flapCooldown() const;
    int carriedCount() const;
    int direction() const;
    int horizontalInput() const;
    bool grounded() const;

private:
    QPointF m_position;
    QPointF m_velocity;
    qreal m_gravity = 900.0;
    qreal m_flapStrength = -300.0;
    qreal m_maxFallSpeed = 420.0;
    qreal m_horizontalSpeed = 160.0;
    int m_carriedCount = 0;
    bool m_storedWind = false;
    qreal m_flapCooldown = 0.0;
    int m_direction = 1;
    int m_horizontalInput = 0;
    bool m_grounded = false;
};

#endif // BIRD_H
