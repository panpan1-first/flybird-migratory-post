#pragma once

#include "types.h"
#include <QtGlobal>

namespace fb {

// 彩蛋展示状态与计数（DR-02）：
// - 同一挑战局内每条彩蛋最多展示一次；
// - EG-15/16 按“本次程序会话 × 关卡”只展示一次，重试/返回主页不清零；
// - 两条彩蛋开始展示之间至少间隔 8 秒（独立于游戏运动）。
class EasterEggManager {
public:
    EasterEggManager();

    // 进入本关新的挑战局（初始装载页）：清空本挑战局相关的展示标记，
    // 但保留 EG-15/16 的会话计数与展示标记。
    void beginChallenge(int levelIndex);

    void countManualPause(int levelIndex);
    void countRetry(int levelIndex);

    int pauseCount(int levelIndex) const;
    int retryCount(int levelIndex) const;

    bool isShown(EggId id) const;

    // 条件成立时调用。若已被展示、处于展示冷却中或编号无效则返回 false，
    // 不标记已展示、不排队，后续独立事件可再次尝试。
    bool request(EggId id);

    qint64 lastShownMs() const { return m_lastShownMs; }

    static constexpr qint64 kMinGapMs = 8000;

private:
    bool isSessionEgg(EggId id) const;
    int levelForArray() const;
    static qint64 nowMs();

    int m_levelIndex = 0;
    bool m_shown[19] = {};
    bool m_sessionShown15[3] = {false, false, false};
    bool m_sessionShown16[3] = {false, false, false};
    int m_pauseCounts[3] = {0, 0, 0};
    int m_retryCounts[3] = {0, 0, 0};
    qint64 m_lastShownMs = -kMinGapMs;
};

} // namespace fb
