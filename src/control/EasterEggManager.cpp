#include "EasterEggManager.h"

#include <QDateTime>

#include <algorithm>

EasterEggManager::EasterEggManager()
    : m_catalog()
{
}

void EasterEggManager::startRound(int levelId, bool isRetry)
{
    Q_UNUSED(isRetry);
    m_levelId = levelId;
    m_roundActive = true;
    m_roundShown.clear();
}

void EasterEggManager::resetRound(int levelId, bool isRetry)
{
    startRound(levelId, isRetry);
}

qreal EasterEggManager::uiCooldown() const
{
    if (m_lastShownMs <= 0) {
        return 0.0;
    }
    const qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - m_lastShownMs;
    return qMax<qint64>(0, kMinGapMs - elapsed) / 1000.0;
}

bool EasterEggManager::request(int eggId)
{
    const EasterEggRule *rule = m_catalog.rule(eggId);
    if (rule == nullptr || levelId() <= 0) {
        return false;
    }

    if (rule->crossRetry) {
        if (m_sessionShown.value(m_levelId).contains(eggId)) {
            return false;
        }
    } else if (m_roundShown.contains(eggId)) {
        return false;
    }

    if (uiCooldown() > 0.0) {
        return false;
    }

    if (rule->crossRetry) {
        m_sessionShown[m_levelId].insert(eggId);
    } else {
        m_roundShown.insert(eggId);
    }
    m_lastShownMs = QDateTime::currentMSecsSinceEpoch();
    return true;
}

bool EasterEggManager::request(int eggId, const QString &text)
{
    Q_UNUSED(text);
    return request(eggId);
}

void EasterEggManager::recordShown(int eggId)
{
    const EasterEggRule *rule = m_catalog.rule(eggId);
    if (rule == nullptr) {
        return;
    }
    if (rule->crossRetry) {
        m_sessionShown[m_levelId].insert(eggId);
    } else {
        m_roundShown.insert(eggId);
    }
    m_lastShownMs = QDateTime::currentMSecsSinceEpoch();
}

int EasterEggManager::noteManualPause(int levelId)
{
    return ++m_pauseCounts[levelId];
}

int EasterEggManager::noteRetry(int levelId)
{
    return ++m_retryCounts[levelId];
}

int EasterEggManager::pauseCount(int levelId) const
{
    return m_pauseCounts.value(levelId, 0);
}

int EasterEggManager::retryCount(int levelId) const
{
    return m_retryCounts.value(levelId, 0);
}

int EasterEggManager::selectCandidate(const QVector<const EasterEggRule *> &candidates)
{
    if (candidates.isEmpty()) {
        return -1;
    }
    bool hasTen = false;
    bool hasEleven = false;
    int lowestId = candidates.first()->id;
    for (const EasterEggRule *rule : candidates) {
        hasTen = hasTen || rule->id == 10;
        hasEleven = hasEleven || rule->id == 11;
        lowestId = qMin(lowestId, rule->id);
    }
    if (hasTen && hasEleven) {
        return 11;
    }
    return lowestId;
}

const EasterEggCatalog &EasterEggManager::catalog() const
{
    return m_catalog;
}

int EasterEggManager::levelId() const
{
    return m_levelId;
}

bool EasterEggManager::isRoundActive() const
{
    return m_roundActive;
}

qint64 EasterEggManager::lastShownMs() const
{
    return m_lastShownMs;
}

bool EasterEggManager::isShown(int eggId) const
{
    const EasterEggRule *rule = m_catalog.rule(eggId);
    if (rule == nullptr) {
        return false;
    }
    if (rule->crossRetry) {
        return m_sessionShown.value(m_levelId).contains(eggId);
    }
    return m_roundShown.contains(eggId);
}

int EasterEggManager::roundShownCount() const
{
    return m_roundShown.size();
}
