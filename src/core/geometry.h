#pragma once

#include <QPointF>
#include <QRectF>
#include <QtGlobal>
#include <algorithm>

namespace fb {

inline bool segmentIntersectsRect(const QPointF &a, const QPointF &b, const QRectF &r)
{
    // Liang–Barsky 线段裁剪：用于低帧率下信件穿越邮箱的连续检测
    qreal t0 = 0.0;
    qreal t1 = 1.0;
    const qreal dx = b.x() - a.x();
    const qreal dy = b.y() - a.y();

    auto clip = [&t0, &t1](qreal p, qreal q) -> bool {
        if (qAbs(p) < 1e-12)
            return q >= 0.0;
        const qreal t = q / p;
        if (p < 0.0) {
            if (t > t1) return false;
            if (t > t0) t0 = t;
        } else {
            if (t < t0) return false;
            if (t < t1) t1 = t;
        }
        return true;
    };

    if (!clip(-dx, a.x() - r.left())) return false;
    if (!clip(dx, r.right() - a.x())) return false;
    if (!clip(-dy, a.y() - r.top())) return false;
    if (!clip(dy, r.bottom() - a.y())) return false;
    return t0 <= t1;
}

inline bool pointInsideRect(const QPointF &p, const QRectF &r)
{
    return p.x() >= r.left() && p.x() <= r.right()
        && p.y() >= r.top() && p.y() <= r.bottom();
}

} // namespace fb
