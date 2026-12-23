#include "Letter.h"

#include "GameConstants.h"

#include <QLineF>
#include <QtGlobal>

Letter::Letter(const QString &id, const QString &targetAddress, const QPointF &initialPosition)
    : m_id(id)
    , m_targetAddress(targetAddress)
    , m_position(initialPosition)
    , m_lastPosition(initialPosition)
{
}

bool Letter::pickUp()
{
    if (m_state != LetterState::PendingPickup) {
        return false;
    }
    m_state = LetterState::Carried;
    return true;
}

bool Letter::launch(const QPointF &position, const QPointF &velocity)
{
    if (m_state != LetterState::Carried) {
        return false;
    }
    m_state = LetterState::InFlight;
    m_position = position;
    m_lastPosition = position;
    m_velocity = velocity;
    m_landedDuration = 0.0;
    return true;
}

void Letter::updatePosition(qreal dt)
{
    if (dt <= 0.0) {
        return;
    }

    if (m_state == LetterState::InFlight) {
        m_lastPosition = m_position;
        m_velocity.setY(m_velocity.y() + GameConstants::LetterGravity * dt);
        if (m_velocity.y() > GameConstants::LetterMaxFallSpeed) {
            m_velocity.setY(GameConstants::LetterMaxFallSpeed);
        }
        m_position += m_velocity * dt;
    } else if (m_state == LetterState::Landed) {
        m_landedDuration += dt;
    }
}

void Letter::windForce(qreal liftAcceleration, qreal maxUpwardSpeed, qreal dt)
{
    if (m_state != LetterState::InFlight
        || dt <= 0.0
        || liftAcceleration <= 0.0
        || maxUpwardSpeed <= 0.0) {
        return;
    }
    const qreal lifted = m_velocity.y() - liftAcceleration * dt;
    m_velocity.setY(qMax(lifted, -maxUpwardSpeed));
}

bool Letter::land(const QPointF &position)
{
    if (m_state != LetterState::InFlight) {
        return false;
    }
    m_state = LetterState::Landed;
    m_position = position;
    m_lastPosition = position;
    m_velocity = QPointF(0.0, 0.0);
    m_landedDuration = 0.0;
    return true;
}

bool Letter::recover()
{
    if (m_state != LetterState::Landed) {
        return false;
    }
    m_state = LetterState::Carried;
    m_velocity = QPointF(0.0, 0.0);
    m_landedDuration = 0.0;
    return true;
}

void Letter::relocate(const QPointF &position)
{
    if (m_state != LetterState::Landed) {
        return;
    }
    m_position = position;
    m_lastPosition = position;
    m_velocity = QPointF(0.0, 0.0);
    m_landedDuration = 0.0;
}

bool Letter::markDelivered()
{
    if (m_state != LetterState::InFlight && m_state != LetterState::Landed) {
        return false;
    }
    m_state = LetterState::Delivered;
    m_velocity = QPointF(0.0, 0.0);
    return true;
}

bool Letter::canRecover(const QPointF &birdPosition) const
{
    if (m_state != LetterState::Landed) {
        return false;
    }
    if (m_landedDuration < GameConstants::RecoverDelaySeconds) {
        return false;
    }
    return QLineF(m_position, birdPosition).length() <= GameConstants::RecoverDistance;
}

void Letter::reset()
{
    m_state = LetterState::PendingPickup;
    m_position = QPointF();
    m_lastPosition = QPointF();
    m_velocity = QPointF(0.0, 0.0);
    m_landedDuration = 0.0;
}

QString Letter::id() const
{
    return m_id;
}

QString Letter::targetAddress() const
{
    return m_targetAddress;
}

LetterState Letter::state() const
{
    return m_state;
}

QPointF Letter::position() const
{
    return m_position;
}

QPointF Letter::lastPosition() const
{
    return m_lastPosition;
}

QPointF Letter::velocity() const
{
    return m_velocity;
}

qreal Letter::landedDuration() const
{
    return m_landedDuration;
}
