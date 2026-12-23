#include "DeliveryTask.h"

#include "GameConstants.h"

#include <QSet>
#include <QtGlobal>

DeliveryTask::DeliveryTask(int levelId)
{
    resetRound(levelId);
}

bool DeliveryTask::resetRound(int levelId)
{
    if (levelId < 1 || levelId > GameConstants::LevelCount) {
        return false;
    }

    m_levelId = levelId;
    m_remainingTime = GameConstants::TimeLimitSeconds;
    m_currentLetterId.clear();
    m_started = false;
    m_returned = false;
    m_settled = false;

    m_letters.clear();
    m_letters.reserve(GameConstants::MaxLetters);
    for (const QString &id : {QStringLiteral("A"), QStringLiteral("B"), QStringLiteral("C")}) {
        m_letters.push_back(std::make_unique<Letter>(id, id));
    }
    return true;
}

bool DeliveryTask::load(const QStringList &ids)
{
    if (m_settled || ids.isEmpty() || ids.size() > GameConstants::MaxLetters) {
        return false;
    }

    QSet<QString> seen;
    std::vector<Letter *> selected;
    selected.reserve(static_cast<std::size_t>(ids.size()));
    for (const QString &id : ids) {
        if (seen.contains(id)) {
            return false;
        }
        seen.insert(id);

        Letter *candidate = letter(id);
        if (candidate == nullptr || candidate->state() != LetterState::PendingPickup) {
            return false;
        }
        selected.push_back(candidate);
    }

    if (carriedCount() + static_cast<int>(selected.size()) > GameConstants::MaxLetters) {
        return false;
    }

    for (Letter *candidate : selected) {
        if (!candidate->pickUp()) {
            return false;
        }
    }

    if (m_currentLetterId.isEmpty() && !selected.empty()) {
        m_currentLetterId = selected.front()->id();
    }
    return true;
}

void DeliveryTask::startRound()
{
    if (!m_settled) {
        m_started = true;
    }
}

bool DeliveryTask::selectLetter(const QString &id)
{
    Letter *candidate = letter(id);
    if (candidate == nullptr || candidate->state() != LetterState::Carried) {
        return false;
    }
    m_currentLetterId = id;
    return true;
}

Letter *DeliveryTask::launchCurrent(const QPointF &origin, const QPointF &velocity)
{
    if (!m_started || m_settled || m_remainingTime <= 0.0) {
        return nullptr;
    }

    Letter *current = currentLetter();
    if (current == nullptr || current->state() != LetterState::Carried) {
        return nullptr;
    }
    if (!current->launch(origin, velocity)) {
        return nullptr;
    }

    m_currentLetterId = firstCarriedId();
    return current;
}

bool DeliveryTask::recoverLetter(const QString &id)
{
    Letter *candidate = letter(id);
    if (candidate == nullptr || candidate->state() != LetterState::Landed) {
        return false;
    }
    if (carriedCount() >= GameConstants::MaxLetters) {
        return false;
    }
    if (!candidate->recover()) {
        return false;
    }

    if (m_currentLetterId.isEmpty()) {
        m_currentLetterId = id;
    }
    return true;
}

bool DeliveryTask::markDelivered(const QString &id)
{
    Letter *candidate = letter(id);
    if (candidate == nullptr || !candidate->markDelivered()) {
        return false;
    }

    if (m_currentLetterId == id) {
        m_currentLetterId = firstCarriedId();
    }
    return true;
}

bool DeliveryTask::advanceTime(qreal seconds)
{
    if (m_settled) {
        return false;
    }
    if (seconds > 0.0) {
        m_remainingTime = qMax(0.0, m_remainingTime - seconds);
    }
    return m_remainingTime > 0.0;
}

bool DeliveryTask::applyPenalty(qreal seconds)
{
    if (m_settled) {
        return false;
    }
    if (seconds > 0.0) {
        m_remainingTime = qMax(0.0, m_remainingTime - seconds);
    }
    return m_remainingTime > 0.0;
}

bool DeliveryTask::markReturned()
{
    if (m_settled || deliveredCount() != GameConstants::MaxLetters) {
        return false;
    }
    m_returned = true;
    return true;
}

bool DeliveryTask::markSettled()
{
    if (m_settled) {
        return false;
    }
    m_settled = true;
    return true;
}

const std::vector<std::unique_ptr<Letter>> &DeliveryTask::letters() const
{
    return m_letters;
}

const Letter *DeliveryTask::letter(const QString &id) const
{
    for (const auto &candidate : m_letters) {
        if (candidate->id() == id) {
            return candidate.get();
        }
    }
    return nullptr;
}

Letter *DeliveryTask::letter(const QString &id)
{
    for (auto &candidate : m_letters) {
        if (candidate->id() == id) {
            return candidate.get();
        }
    }
    return nullptr;
}

const Letter *DeliveryTask::currentLetter() const
{
    return m_currentLetterId.isEmpty() ? nullptr : letter(m_currentLetterId);
}

Letter *DeliveryTask::currentLetter()
{
    return m_currentLetterId.isEmpty() ? nullptr : letter(m_currentLetterId);
}

QString DeliveryTask::currentLetterId() const
{
    return m_currentLetterId;
}

qreal DeliveryTask::remainingTime() const
{
    return m_remainingTime;
}

int DeliveryTask::carriedCount() const
{
    int count = 0;
    for (const auto &candidate : m_letters) {
        if (candidate->state() == LetterState::Carried) {
            ++count;
        }
    }
    return count;
}

int DeliveryTask::deliveredCount() const
{
    int count = 0;
    for (const auto &candidate : m_letters) {
        if (candidate->state() == LetterState::Delivered) {
            ++count;
        }
    }
    return count;
}

int DeliveryTask::letterCount() const
{
    return static_cast<int>(m_letters.size());
}

int DeliveryTask::levelId() const
{
    return m_levelId;
}

bool DeliveryTask::started() const
{
    return m_started;
}

bool DeliveryTask::returned() const
{
    return m_returned;
}

bool DeliveryTask::settled() const
{
    return m_settled;
}

bool DeliveryTask::timeExpired() const
{
    return m_remainingTime <= 0.0;
}

bool DeliveryTask::canSucceed() const
{
    return m_started
        && !m_settled
        && deliveredCount() == GameConstants::MaxLetters
        && m_returned;
}

QString DeliveryTask::firstCarriedId() const
{
    for (const auto &candidate : m_letters) {
        if (candidate->state() == LetterState::Carried) {
            return candidate->id();
        }
    }
    return QString();
}
