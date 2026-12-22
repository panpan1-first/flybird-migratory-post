#include "DeliveryTask.h"

namespace fb {

void DeliveryTask::reset(const Level &level)
{
    letters.clear();
    for (const LetterDef &d : level.letters)
        letters.append(Letter(d.id, d.address));
    timeLimit = level.timeLimit;
    remainingTime = level.timeLimit;
    selectedId.clear();
}

bool DeliveryTask::loadLetters(const QStringList &ids)
{
    if (ids.isEmpty() || ids.size() > 3)
        return false;
    for (const QString &id : ids) {
        if (ids.count(id) > 1)
            return false;
        Letter *l = letter(id);
        if (!l || l->state != LetterState::PendingPickup)
            return false;
    }
    for (const QString &id : ids) {
        Letter *l = letter(id);
        if (l)
            l->state = LetterState::Carried;
    }
    autoSelectFirstCarried();
    return true;
}

int DeliveryTask::deliveredCount() const
{
    int n = 0;
    for (const Letter &l : letters) {
        if (l.state == LetterState::Delivered)
            ++n;
    }
    return n;
}

int DeliveryTask::carryCount() const
{
    int n = 0;
    for (const Letter &l : letters) {
        if (l.state == LetterState::Carried)
            ++n;
    }
    return n;
}

int DeliveryTask::pendingCount() const
{
    int n = 0;
    for (const Letter &l : letters) {
        if (l.state == LetterState::PendingPickup)
            ++n;
    }
    return n;
}

bool DeliveryTask::allDelivered() const
{
    return deliveredCount() == letters.size() && !letters.isEmpty();
}

Letter *DeliveryTask::letter(const QString &id)
{
    for (Letter &l : letters) {
        if (l.id == id)
            return &l;
    }
    return nullptr;
}

const Letter *DeliveryTask::letter(const QString &id) const
{
    for (const Letter &l : letters) {
        if (l.id == id)
            return &l;
    }
    return nullptr;
}

Letter *DeliveryTask::selectedLetter()
{
    Letter *l = letter(selectedId);
    if (!l || l->state != LetterState::Carried)
        return nullptr;
    return l;
}

const Letter *DeliveryTask::selectedLetter() const
{
    const Letter *l = letter(selectedId);
    if (!l || l->state != LetterState::Carried)
        return nullptr;
    return l;
}

void DeliveryTask::autoSelectFirstCarried()
{
    const Letter *cur = letter(selectedId);
    if (cur && cur->state == LetterState::Carried)
        return;
    selectedId.clear();
    for (const Letter &l : letters) {
        if (l.state == LetterState::Carried) {
            selectedId = l.id;
            return;
        }
    }
}

bool DeliveryTask::select(const QString &id)
{
    Letter *l = letter(id);
    if (!l || l->state != LetterState::Carried)
        return false;
    selectedId = id;
    return true;
}

Letter *DeliveryTask::launchSelected(const QPointF &from, qreal birdVx, bool facingRight)
{
    Letter *l = selectedLetter();
    if (!l)
        return nullptr;
    l->launch(from, birdVx, facingRight);
    selectedId.clear();
    autoSelectFirstCarried();
    return l;
}

bool DeliveryTask::recover(Letter *l)
{
    if (!l || l->state != LetterState::Landed)
        return false;
    if (carryCount() >= 3)
        return false;
    l->state = LetterState::Carried;
    l->velocity = QPointF();
    l->landedTime = 0.0;
    if (!selectedLetter())
        selectedId = l->id;
    return true;
}

bool DeliveryTask::deliver(Letter *l)
{
    if (!l || l->state == LetterState::Delivered)
        return false;
    l->deliver();
    if (selectedId == l->id)
        selectedId.clear();
    autoSelectFirstCarried();
    return true;
}

} // namespace fb
