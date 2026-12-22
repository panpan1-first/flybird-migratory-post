#pragma once

#include "types.h"

namespace fb {

class Letter {
public:
    QString id;
    QString address;
    LetterState state = LetterState::PendingPickup;
    QPointF pos;
    QPointF velocity;
    qreal landedTime = 0.0;

    Letter() = default;
    Letter(const QString &letterId, const QString &mailboxAddress);

    QRectF rect() const;
    QPointF center() const { return pos; }

    void reset();
    void launch(const QPointF &from, qreal birdVx, bool facingRight);
    void step(qreal dt, bool fixedWind, bool tempWind);
    void stop();
    void deliver();
};

} // namespace fb
