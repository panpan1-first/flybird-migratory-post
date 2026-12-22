#pragma once

#include "types.h"
#include "Mailbox.h"
#include "StaticObstacle.h"
#include "Wind.h"
#include <QList>
#include <QSizeF>

namespace fb {

struct RecoveryPoint {
    QString id;
    QPointF surface;
};

struct NarrowZone {
    QRectF rect;
};

struct LetterDef {
    QString id;
    QString address;
};

class Level {
public:
    int id = 0;
    QString name;
    QString subtitle;
    QString description;
    QString backgroundKey;
    QSizeF world{kWorldW, kWorldH};
    QRectF postOffice;
    QPointF spawn;
    qreal timeLimit = kTimeLimit;

    QList<Mailbox> mailboxes;
    QList<LetterDef> letters;
    QList<WindSource> windSources;
    QList<WindField> fixedFields;
    QList<RecoveryPoint> recoveryPoints;
    QList<StaticObstacle> obstacles;
    QList<NarrowZone> narrowZones;

    const Mailbox *mailboxFor(const QString &letterId) const;
    Mailbox *mailboxFor(const QString &letterId);
    const RecoveryPoint *recovery(const QString &id) const;
    const RecoveryPoint *nearestRecovery(const QPointF &p) const;
    QPointF recoveryParking(const QString &id) const;

    bool containsPostOffice(const QPointF &p) const;
    bool inNarrowZone(const QPointF &p) const;
    bool inWind(const QPointF &p, const WindField *tempField) const;

    void resetRuntime();
};

} // namespace fb
