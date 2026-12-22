#pragma once

#include "types.h"
#include "Letter.h"

namespace fb {

class Mailbox {
public:
    QString address;
    QString hint;
    QRectF zone;
    bool received = false;

    QRectF rect() const { return zone; }

    bool matches(const Letter &letter) const { return letter.address == address; }

    // 以信件中心点为准的收件区，做信件半尺寸扩张；用于“经过”连续检测
    QRectF expandedZone() const;
    bool crossed(const QPointF &from, const QPointF &to) const;
    bool overlaps(const QRectF &letterRect) const;
    void reset() { received = false; }
};

} // namespace fb
