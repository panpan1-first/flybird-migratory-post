#pragma once

#include "types.h"
#include <QElapsedTimer>

namespace fb {

// 真实时间帧间隔：限制最大 dt，暂停/恢复时通过 restart() 避免时间跳变
class GameClock {
public:
    GameClock() { m_timer.start(); }

    qreal frameDt()
    {
        // QElapsedTimer::restart() 返回毫秒；这里用纳秒计算以便保持亚毫秒精度。
        const qint64 ns = m_timer.nsecsElapsed();
        m_timer.restart();
        const qreal dt = static_cast<qreal>(ns) / 1000000000.0;
        return qBound(0.0, dt, kMaxFrameDt);
    }

    void restart() { m_timer.restart(); }

private:
    QElapsedTimer m_timer;
};

} // namespace fb
