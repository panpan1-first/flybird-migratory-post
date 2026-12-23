#ifndef LEVEL_H
#define LEVEL_H

#include <QHash>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QString>

#include <memory>
#include <optional>
#include <vector>

#include "Mailbox.h"
#include "StaticObstacle.h"
#include "WindSource.h"

class Level
{
public:
    Level(int levelId,
          const QString &name,
          const QSizeF &worldSize,
          const QRectF &postOfficeArea,
          const QPointF &birdStart);

    int levelId() const;
    QString name() const;
    QString subtitle() const;
    QString description() const;
    QSizeF worldSize() const;
    qreal groundY() const;
    void setSubtitle(const QString &subtitle);
    void setDescription(const QString &description);
    void setGroundY(qreal groundY);
    qreal worldWidth() const;
    qreal worldHeight() const;
    QRectF postOfficeArea() const;
    QPointF birdStart() const;

    void addMailbox(std::unique_ptr<Mailbox> mailbox);
    void addObstacle(std::unique_ptr<StaticObstacle> obstacle);
    void addWindSource(std::unique_ptr<WindSource> source);
    void addRecoveryPoint(const QString &id, const QPointF &position);
    void addNarrowPassage(const QRectF &area);

    const std::vector<std::unique_ptr<Mailbox>> &mailboxes() const;
    const std::vector<std::unique_ptr<StaticObstacle>> &obstacles() const;
    const std::vector<std::unique_ptr<WindSource>> &windSources() const;
    Mailbox *mailbox(const QString &address) const;
    std::optional<QPointF> recoveryPoint(const QString &id) const;
    const QHash<QString, QPointF> &recoveryPoints() const;

    bool isPostOffice(const QPointF &position) const;
    bool isNarrowPassage(const QPointF &position) const;
    void reset();

private:
    int m_levelId = 1;
    QString m_name;
    QString m_subtitle;
    QString m_description;
    QSizeF m_worldSize;
    qreal m_groundY = 0.0;
    QRectF m_postOfficeArea;
    QPointF m_birdStart;
    std::vector<std::unique_ptr<Mailbox>> m_mailboxes;
    std::vector<std::unique_ptr<StaticObstacle>> m_obstacles;
    std::vector<std::unique_ptr<WindSource>> m_windSources;
    QHash<QString, QPointF> m_recoveryPoints;
    std::vector<QRectF> m_narrowPassages;
};

#endif // LEVEL_H
