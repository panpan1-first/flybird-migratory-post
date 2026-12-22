#pragma once

#include "types.h"
#include "Letter.h"
#include "Level.h"
#include <QList>
#include <QStringList>

namespace fb {

class DeliveryTask {
public:
    QList<Letter> letters;
    qreal remainingTime = kTimeLimit;
    qreal timeLimit = kTimeLimit;
    QString selectedId;

    void reset(const Level &level);
    bool loadLetters(const QStringList &ids);

    int deliveredCount() const;
    int carryCount() const;
    int pendingCount() const;
    bool allDelivered() const;

    Letter *letter(const QString &id);
    const Letter *letter(const QString &id) const;
    Letter *selectedLetter();
    const Letter *selectedLetter() const;

    void autoSelectFirstCarried();
    bool select(const QString &id);

    // 发射当前选中的携带信件；发射后自动选择下一封携带信件
    Letter *launchSelected(const QPointF &from, qreal birdVx, bool facingRight);
    bool recover(Letter *letter);
    bool deliver(Letter *letter);
    void deductTime(qreal seconds) { remainingTime -= seconds; }
};

} // namespace fb
