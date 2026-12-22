#include "Level.h"

namespace fb {

const Mailbox *Level::mailboxFor(const QString &letterId) const
{
    for (const Mailbox &m : mailboxes) {
        if (m.address == letterId)
            return &m;
    }
    return nullptr;
}

Mailbox *Level::mailboxFor(const QString &letterId)
{
    for (Mailbox &m : mailboxes) {
        if (m.address == letterId)
            return &m;
    }
    return nullptr;
}

const RecoveryPoint *Level::recovery(const QString &id) const
{
    for (const RecoveryPoint &r : recoveryPoints) {
        if (r.id == id)
            return &r;
    }
    return nullptr;
}

const RecoveryPoint *Level::nearestRecovery(const QPointF &p) const
{
    const RecoveryPoint *best = nullptr;
    qreal bestDist = -1.0;
    for (const RecoveryPoint &r : recoveryPoints) {
        const qreal dx = r.surface.x() - p.x();
        const qreal dy = r.surface.y() - p.y();
        const qreal d = dx * dx + dy * dy;
        if (bestDist < 0.0 || d < bestDist) {
            bestDist = d;
            best = &r;
        }
    }
    return best;
}

QPointF Level::recoveryParking(const QString &id) const
{
    const RecoveryPoint *r = recovery(id);
    if (!r)
        return QPointF();
    return QPointF(r->surface.x(), r->surface.y() - kLetterH / 2.0);
}

bool Level::containsPostOffice(const QPointF &p) const
{
    return postOffice.contains(p);
}

bool Level::inNarrowZone(const QPointF &p) const
{
    for (const NarrowZone &z : narrowZones) {
        if (z.rect.contains(p))
            return true;
    }
    return false;
}

bool Level::inWind(const QPointF &p, const WindField *tempField) const
{
    for (const WindField &f : fixedFields) {
        if (f.contains(p))
            return true;
    }
    return tempField && tempField->contains(p);
}

void Level::resetRuntime()
{
    for (Mailbox &m : mailboxes)
        m.received = false;
    for (WindSource &w : windSources)
        w.reset();
}

} // namespace fb
