#pragma once

#include "types.h"

namespace fb {

class ScoreCounter {
public:
    // 成功：300 + floor(剩余时间)，理论区间 [300, 480]
    static int successScore(qreal remainingTime);
    static int failedScore() { return 0; }
};

} // namespace fb
