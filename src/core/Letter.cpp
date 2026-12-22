#include "Letter.h"

namespace fb {

Letter::Letter(const QString &letterId, const QString &mailboxAddress)
    : id(letterId), address(mailboxAddress)
{
}

QRectF Letter::rect() const
{
    return QRectF(pos.x() - kLetterW / 2.0, pos.y() - kLetterH / 2.0, kLetterW, kLetterH);
}

void Letter::reset()
{
    state = LetterState::PendingPickup;
    pos = QPointF();
    velocity = QPointF();
    landedTime = 0.0;
}

void Letter::launch(const QPointF &from, qreal birdVx, bool facingRight)
{
    state = LetterState::InFlight;
    pos = from;
    landedTime = 0.0;
    velocity = QPointF(birdVx + (facingRight ? 120.0 : -120.0), -60.0);
}

void Letter::step(qreal dt, bool fixedWind, bool tempWind)
{
    if (state != LetterState::InFlight)
        return;

    velocity.ry() += 600.0 * dt;
    if (fixedWind || tempWind) {
        velocity.ry() -= 1400.0 * dt;
        if (velocity.y() < -260.0)
            velocity.setY(-260.0);
    }
    if (velocity.y() > 360.0)
        velocity.setY(360.0);

    pos.rx() += velocity.x() * dt;
    pos.ry() += velocity.y() * dt;
}

void Letter::stop()
{
    state = LetterState::Landed;
    velocity = QPointF();
    landedTime = 0.0;
}

void Letter::deliver()
{
    state = LetterState::Delivered;
    velocity = QPointF();
    landedTime = 0.0;
}

} // namespace fb
