#ifndef EASTEREGGMANAGER_H
#define EASTEREGGMANAGER_H

#include <QHash>
#include <QSet>
#include <QVector>
#include <QtGlobal>

#include "EasterEggCatalog.h"

class EasterEggManager
{
public:
    EasterEggManager();

    // Starts a new challenge round (from the initial loadout page).  Round
    // flags are cleared; session counters for EG-15/16 persist per level.
    void startRound(int levelId, bool isRetry = false);
    void resetRound(int levelId, bool isRetry = false);

    // Shows the egg immediately if it is valid, has not been shown in its
    // scope, and the real-time 3 second start interval has elapsed.
    // A blocked egg is not queued and not marked as shown.
    bool request(int eggId);
    bool request(int eggId, const QString &text);

    void recordShown(int eggId);

    int noteManualPause(int levelId);
    int noteRetry(int levelId);
    int pauseCount(int levelId) const;
    int retryCount(int levelId) const;

    static int selectCandidate(const QVector<const EasterEggRule *> &candidates);

    const EasterEggCatalog &catalog() const;
    int levelId() const;
    bool isRoundActive() const;
    qreal uiCooldown() const;
    qint64 lastShownMs() const;
    bool isShown(int eggId) const;
    int roundShownCount() const;

private:
    // 试玩反馈“彩蛋触发太难”：全局展示间隔由 SRS 的 8 秒放宽到 3 秒。
    static constexpr qint64 kMinGapMs = 3000;

    EasterEggCatalog m_catalog;
    int m_levelId = 0;
    bool m_roundActive = false;
    QSet<int> m_roundShown;
    QHash<int, QSet<int>> m_sessionShown;
    QHash<int, int> m_pauseCounts;
    QHash<int, int> m_retryCounts;
    qint64 m_lastShownMs = 0;
};

#endif // EASTEREGGMANAGER_H
