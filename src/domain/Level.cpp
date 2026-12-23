#include "Level.h"

Level::Level(int levelId,
             const QString &name,
             const QSizeF &worldSize,
             const QRectF &postOfficeArea,
             const QPointF &birdStart)
    : m_levelId(levelId)
    , m_name(name)
    , m_worldSize(worldSize)
    , m_groundY(worldSize.height())
    , m_postOfficeArea(postOfficeArea)
    , m_birdStart(birdStart)
{
}

int Level::levelId() const
{
    return m_levelId;
}

QString Level::name() const
{
    return m_name;
}

QString Level::subtitle() const
{
    return m_subtitle;
}

QString Level::description() const
{
    return m_description;
}

void Level::setSubtitle(const QString &subtitle)
{
    m_subtitle = subtitle;
}

void Level::setDescription(const QString &description)
{
    m_description = description;
}

QSizeF Level::worldSize() const
{
    return m_worldSize;
}

qreal Level::groundY() const
{
    return m_groundY;
}

void Level::setGroundY(qreal groundY)
{
    m_groundY = groundY;
}

qreal Level::worldWidth() const
{
    return m_worldSize.width();
}

qreal Level::worldHeight() const
{
    return m_worldSize.height();
}

QRectF Level::postOfficeArea() const
{
    return m_postOfficeArea;
}

QPointF Level::birdStart() const
{
    return m_birdStart;
}

void Level::addMailbox(std::unique_ptr<Mailbox> mailbox)
{
    m_mailboxes.push_back(std::move(mailbox));
}

void Level::addObstacle(std::unique_ptr<StaticObstacle> obstacle)
{
    m_obstacles.push_back(std::move(obstacle));
}

void Level::addWindSource(std::unique_ptr<WindSource> source)
{
    m_windSources.push_back(std::move(source));
}

void Level::addRecoveryPoint(const QString &id, const QPointF &position)
{
    m_recoveryPoints.insert(id, position);
}

void Level::addNarrowPassage(const QRectF &area)
{
    m_narrowPassages.push_back(area);
}

const std::vector<std::unique_ptr<Mailbox>> &Level::mailboxes() const
{
    return m_mailboxes;
}

const std::vector<std::unique_ptr<StaticObstacle>> &Level::obstacles() const
{
    return m_obstacles;
}

const std::vector<std::unique_ptr<WindSource>> &Level::windSources() const
{
    return m_windSources;
}

Mailbox *Level::mailbox(const QString &address) const
{
    for (const auto &candidate : m_mailboxes) {
        if (candidate->address() == address) {
            return candidate.get();
        }
    }
    return nullptr;
}

std::optional<QPointF> Level::recoveryPoint(const QString &id) const
{
    const auto it = m_recoveryPoints.constFind(id);
    if (it == m_recoveryPoints.constEnd()) {
        return std::nullopt;
    }
    return it.value();
}

const QHash<QString, QPointF> &Level::recoveryPoints() const
{
    return m_recoveryPoints;
}

bool Level::isPostOffice(const QPointF &position) const
{
    return m_postOfficeArea.contains(position);
}

bool Level::isNarrowPassage(const QPointF &position) const
{
    for (const QRectF &area : m_narrowPassages) {
        if (area.contains(position)) {
            return true;
        }
    }
    return false;
}

void Level::reset()
{
    for (auto &mailbox : m_mailboxes) {
        mailbox->reset();
    }
    for (auto &source : m_windSources) {
        source->reset();
    }
}
