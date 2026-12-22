#include "ScoreCounter.h"
#include <cmath>

namespace fb {

int ScoreCounter::successScore(qreal remainingTime)
{
    const qreal clamped = qBound(0.0, remainingTime, kTimeLimit);
    const int score = 300 + static_cast<int>(std::floor(clamped));
    return qBound(300, score, 480);
}

} // namespace fb
