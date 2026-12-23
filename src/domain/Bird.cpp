#include "Bird.h"

#include "GameConstants.h"

#include <QtGlobal>

Bird::Bird(const QPointF &position)
    : m_position(position)
    , m_velocity(0.0, 0.0)
{
    applyLoad(0);
}

bool Bird::flap()
{
    if (m_flapCooldown > 0.0) {
        return false;
    }
    m_velocity.setY(m_flapStrength);
    m_flapCooldown = GameConstants::BirdFlapCooldown;
    m_grounded = false;
    return true;
}

void Bird::updatePosition(qreal dt)
{
    if (dt <= 0.0) {
        return;
    }

    m_flapCooldown = qMax(0.0, m_flapCooldown - dt);
    m_grounded = false;
    m_velocity.setX(m_horizontalSpeed * m_horizontalInput);
    m_velocity.setY(m_velocity.y() + m_gravity * dt);
    if (m_velocity.y() > m_maxFallSpeed) {
        m_velocity.setY(m_maxFallSpeed);
    }
    m_position += m_velocity * dt;
}

void Bird::reset(const QPointF &position)
{
    m_position = position;
    m_velocity = QPointF(0.0, 0.0);
    m_carriedCount = 0;
    m_storedWind = false;
    m_flapCooldown = 0.0;
    m_direction = 1;
    m_horizontalInput = 0;
    m_grounded = false;
    applyLoad(0);
}

void Bird::applyLoad(int count)
{
    m_carriedCount = qBound(0, count, GameConstants::MaxLetters);
    m_gravity = GameConstants::BirdGravityBase
        + GameConstants::BirdGravityPerLetter * m_carriedCount;
    m_flapStrength = GameConstants::BirdFlapBase
        + GameConstants::BirdFlapPerLetter * m_carriedCount;
    m_maxFallSpeed = GameConstants::BirdMaxFallBase
        + GameConstants::BirdMaxFallPerLetter * m_carriedCount;
    if (m_velocity.y() > m_maxFallSpeed) {
        m_velocity.setY(m_maxFallSpeed);
    }
}

void Bird::storeWind()
{
    m_storedWind = true;
}

bool Bird::hasStoredWind() const
{
    return m_storedWind;
}

bool Bird::consumeWind()
{
    if (!m_storedWind) {
        return false;
    }
    m_storedWind = false;
    return true;
}

void Bird::windForce(qreal liftAcceleration, qreal maxUpwardSpeed, qreal dt)
{
    if (dt <= 0.0 || liftAcceleration <= 0.0 || maxUpwardSpeed <= 0.0) {
        return;
    }
    const qreal lifted = m_velocity.y() - liftAcceleration * dt;
    m_velocity.setY(qMax(lifted, -maxUpwardSpeed));
}

QRectF Bird::collisionRect() const
{
    return QRectF(m_position.x() - GameConstants::BirdCollisionWidth / 2.0,
                  m_position.y() - GameConstants::BirdCollisionHeight / 2.0,
                  GameConstants::BirdCollisionWidth,
                  GameConstants::BirdCollisionHeight);
}

void Bird::setHorizontalInput(int input)
{
    m_horizontalInput = qBound(-1, input, 1);
    if (m_horizontalInput < 0) {
        m_direction = -1;
    } else if (m_horizontalInput > 0) {
        m_direction = 1;
    }
}

void Bird::standOn(qreal topY)
{
    m_position.setY(topY - GameConstants::BirdCollisionHeight / 2.0);
    m_velocity.setY(0.0);
    m_grounded = true;
}

void Bird::resolvePenetration(const QRectF &obstacleBounds, ContactSide side)
{
    m_grounded = false;
    switch (side) {
    case ContactSide::Top:
        m_position.setY(obstacleBounds.top() - GameConstants::BirdCollisionHeight / 2.0);
        m_velocity.setY(0.0);
        break;
    case ContactSide::Bottom:
        m_position.setY(obstacleBounds.bottom() + GameConstants::BirdCollisionHeight / 2.0);
        m_velocity.setY(0.0);
        break;
    case ContactSide::Left:
        m_position.setX(obstacleBounds.left() - GameConstants::BirdCollisionWidth / 2.0);
        m_velocity.setX(0.0);
        break;
    case ContactSide::Right:
        m_position.setX(obstacleBounds.right() + GameConstants::BirdCollisionWidth / 2.0);
        m_velocity.setX(0.0);
        break;
    case ContactSide::None:
        break;
    }
}

void Bird::clampTop(qreal worldTop)
{
    m_position.setY(worldTop + GameConstants::BirdCollisionHeight / 2.0);
    m_velocity.setY(0.0);
    m_grounded = false;
}

void Bird::clampBottom(qreal worldBottom)
{
    m_position.setY(worldBottom - GameConstants::BirdCollisionHeight / 2.0);
    m_velocity.setY(0.0);
    m_grounded = true;
}

void Bird::clampHorizontally(qreal worldWidth)
{
    const qreal halfWidth = GameConstants::BirdCollisionWidth / 2.0;
    const qreal clampedX = qBound(halfWidth, m_position.x(), worldWidth - halfWidth);
    if (!qFuzzyCompare(clampedX, m_position.x())) {
        m_position.setX(clampedX);
        m_velocity.setX(0.0);
    }
}

QPointF Bird::position() const
{
    return m_position;
}

QPointF Bird::velocity() const
{
    return m_velocity;
}

qreal Bird::gravity() const
{
    return m_gravity;
}

qreal Bird::flapStrength() const
{
    return m_flapStrength;
}

qreal Bird::maxFallSpeed() const
{
    return m_maxFallSpeed;
}

qreal Bird::horizontalSpeed() const
{
    return m_horizontalSpeed;
}

qreal Bird::flapCooldown() const
{
    return m_flapCooldown;
}

int Bird::carriedCount() const
{
    return m_carriedCount;
}

int Bird::direction() const
{
    return m_direction;
}

int Bird::horizontalInput() const
{
    return m_horizontalInput;
}

bool Bird::grounded() const
{
    return m_grounded;
}
