#include "Mailbox.h"
#include "geometry.h"

namespace fb {

QRectF Mailbox::expandedZone() const
{
    return zone.adjusted(-kLetterW / 2.0, -kLetterH / 2.0, kLetterW / 2.0, kLetterH / 2.0);
}

bool Mailbox::crossed(const QPointF &from, const QPointF &to) const
{
    return segmentIntersectsRect(from, to, expandedZone());
}

bool Mailbox::overlaps(const QRectF &letterRect) const
{
    return zone.intersects(letterRect);
}

} // namespace fb
