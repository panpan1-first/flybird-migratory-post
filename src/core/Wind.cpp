#include "Wind.h"

namespace fb {

bool WindSource::contains(const QPointF &p) const
{
    const qreal dx = p.x() - pos.x();
    const qreal dy = p.y() - pos.y();
    return dx * dx + dy * dy <= radius * radius;
}

} // namespace fb
