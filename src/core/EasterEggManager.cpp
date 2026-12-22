#include "EasterEggManager.h"
#include <QDateTime>

namespace fb {

EasterEggManager::EasterEggManager() = default;

bool EasterEggManager::isSessionEgg(EggId id) const
{
    return id == EggId::RepeatPause || id == EggId::TryAgain;
}

int EasterEggManager::levelForArray() const
{
    return qBound(0, m_levelIndex, 2);
}

qint64 EasterEggManager::nowMs()
{
    return QDateTime::currentMSecsSinceEpoch();
}

void EasterEggManager::beginChallenge(int levelIndex)
{
    m_levelIndex = qBound(0, levelIndex, 2);
    for (int i = 0; i < 19; ++i) {
        if (i == static_cast<int>(EggId::RepeatPause) || i == static_cast<int>(EggId::TryAgain))
            continue;
        m_shown[i] = false;
    }
}

void EasterEggManager::countManualPause(int levelIndex)
{
    const int idx = qBound(0, levelIndex, 2);
    ++m_pauseCounts[idx];
}

void EasterEggManager::countRetry(int levelIndex)
{
    const int idx = qBound(0, levelIndex, 2);
    ++m_retryCounts[idx];
}

int EasterEggManager::pauseCount(int levelIndex) const
{
    return m_pauseCounts[qBound(0, levelIndex, 2)];
}

int EasterEggManager::retryCount(int levelIndex) const
{
    return m_retryCounts[qBound(0, levelIndex, 2)];
}

bool EasterEggManager::isShown(EggId id) const
{
    const int n = static_cast<int>(id);
    if (n < 1 || n > 18)
        return false;
    if (id == EggId::RepeatPause)
        return m_sessionShown15[levelForArray()];
    if (id == EggId::TryAgain)
        return m_sessionShown16[levelForArray()];
    return m_shown[n];
}

bool EasterEggManager::request(EggId id)
{
    const int n = static_cast<int>(id);
    if (n < 1 || n > 18)
        return false;
    if (isShown(id))
        return false;

    const qint64 now = nowMs();
    if (now - m_lastShownMs < kMinGapMs)
        return false;

    if (id == EggId::RepeatPause) {
        m_sessionShown15[levelForArray()] = true;
    } else if (id == EggId::TryAgain) {
        m_sessionShown16[levelForArray()] = true;
    } else {
        m_shown[n] = true;
    }
    m_lastShownMs = now;
    return true;
}

} // namespace fb
