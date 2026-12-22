#include "LevelRepository.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSet>

namespace fb {

namespace {

bool readNumber(const QJsonObject &o, const QString &key, qreal &out)
{
    const QJsonValue v = o.value(key);
    if (!v.isDouble())
        return false;
    out = v.toDouble();
    return true;
}

bool readRect(const QJsonObject &o, QRectF &out)
{
    qreal x = 0, y = 0, w = 0, h = 0;
    if (!readNumber(o, QStringLiteral("x"), x) || !readNumber(o, QStringLiteral("y"), y)
        || !readNumber(o, QStringLiteral("w"), w) || !readNumber(o, QStringLiteral("h"), h))
        return false;
    if (w <= 0 || h <= 0)
        return false;
    out = QRectF(x, y, w, h);
    return true;
}

void setError(QString *error, const QString &message)
{
    if (error)
        *error = message;
}

bool parseLevel(const QJsonObject &o, Level &level, QString *error)
{
    level.id = o.value(QStringLiteral("id")).toInt(-1);
    level.name = o.value(QStringLiteral("name")).toString();
    level.subtitle = o.value(QStringLiteral("subtitle")).toString();
    level.description = o.value(QStringLiteral("description")).toString();
    if (level.id <= 0 || level.name.isEmpty()) {
        setError(error, QStringLiteral("关卡配置无效：缺少 id 或 name"));
        return false;
    }
    const QString prefix = QStringLiteral("关卡配置无效（第 %1 关）：").arg(level.id);

    const QJsonValue worldValue = o.value(QStringLiteral("world"));
    if (worldValue.isArray() && worldValue.toArray().size() == 2) {
        const QJsonArray w = worldValue.toArray();
        if (w[0].isDouble() && w[1].isDouble() && w[0].toDouble() > 0 && w[1].toDouble() > 0)
            level.world = QSizeF(w[0].toDouble(), w[1].toDouble());
        else {
            setError(error, prefix + QStringLiteral("世界尺寸无效"));
            return false;
        }
    } else {
        setError(error, prefix + QStringLiteral("缺少世界尺寸"));
        return false;
    }

    if (!readNumber(o, QStringLiteral("time_limit"), level.timeLimit) || level.timeLimit <= 0) {
        setError(error, prefix + QStringLiteral("时间限制无效"));
        return false;
    }

    const QJsonObject postOffice = o.value(QStringLiteral("post_office")).toObject();
    if (!readRect(postOffice, level.postOffice)) {
        setError(error, prefix + QStringLiteral("邮局区域无效"));
        return false;
    }

    const QJsonObject spawn = o.value(QStringLiteral("bird_spawn")).toObject();
    if (!readNumber(spawn, QStringLiteral("x"), level.spawn.rx())
        || !readNumber(spawn, QStringLiteral("y"), level.spawn.ry())) {
        setError(error, prefix + QStringLiteral("小鸟出生点无效"));
        return false;
    }

    // 邮箱
    const QJsonArray mailboxes = o.value(QStringLiteral("mailboxes")).toArray();
    if (mailboxes.size() != 3) {
        setError(error, prefix + QStringLiteral("必须配置 3 个收件邮箱"));
        return false;
    }
    QSet<QString> mailboxAddresses;
    for (const QJsonValue &v : mailboxes) {
        const QJsonObject mo = v.toObject();
        Mailbox m;
        m.address = mo.value(QStringLiteral("address")).toString();
        m.hint = mo.value(QStringLiteral("hint")).toString();
        if (m.address.isEmpty() || mailboxAddresses.contains(m.address) || !readRect(mo, m.zone)) {
            setError(error, prefix + QStringLiteral("邮箱地址重复或收件区无效"));
            return false;
        }
        mailboxAddresses.insert(m.address);
        level.mailboxes.append(m);
    }

    // 信件
    const QJsonArray letters = o.value(QStringLiteral("letters")).toArray();
    if (letters.size() != 3) {
        setError(error, prefix + QStringLiteral("必须配置 3 封信件"));
        return false;
    }
    QSet<QString> letterIds;
    for (const QJsonValue &v : letters) {
        const QJsonObject lo = v.toObject();
        LetterDef d;
        d.id = lo.value(QStringLiteral("id")).toString();
        d.address = lo.value(QStringLiteral("address")).toString();
        if (d.id.isEmpty() || d.address.isEmpty() || letterIds.contains(d.id)
            || !mailboxAddresses.contains(d.address)) {
            setError(error, prefix + QStringLiteral("信件 id/收件地址无效或重复"));
            return false;
        }
        letterIds.insert(d.id);
        level.letters.append(d);
    }

    // 风源
    const QJsonArray sources = o.value(QStringLiteral("wind_sources")).toArray();
    for (const QJsonValue &v : sources) {
        const QJsonObject wo = v.toObject();
        WindSource s;
        if (!readNumber(wo, QStringLiteral("x"), s.pos.rx())
            || !readNumber(wo, QStringLiteral("y"), s.pos.ry())) {
            setError(error, prefix + QStringLiteral("风源坐标无效"));
            return false;
        }
        if (!readNumber(wo, QStringLiteral("radius"), s.radius) || s.radius <= 0)
            s.radius = kWindRadius;
        level.windSources.append(s);
    }

    // 固定风场
    const QJsonArray fields = o.value(QStringLiteral("wind_fields")).toArray();
    for (const QJsonValue &v : fields) {
        const QJsonObject fo = v.toObject();
        WindField f;
        QRectF r;
        if (!readRect(fo, r)) {
            setError(error, prefix + QStringLiteral("固定风场区域无效"));
            return false;
        }
        f.center = r.center();
        f.size = r.size();
        f.temporary = false;
        f.active = true;
        level.fixedFields.append(f);
    }

    // 回收台
    const QJsonArray recoveries = o.value(QStringLiteral("recovery_points")).toArray();
    QSet<QString> recoveryIds;
    for (const QJsonValue &v : recoveries) {
        const QJsonObject ro = v.toObject();
        RecoveryPoint r;
        r.id = ro.value(QStringLiteral("id")).toString();
        qreal x = 0, y = 0;
        if (r.id.isEmpty() || recoveryIds.contains(r.id)
            || !readNumber(ro, QStringLiteral("x"), x) || !readNumber(ro, QStringLiteral("y"), y)) {
            setError(error, prefix + QStringLiteral("回收台配置无效或 id 重复"));
            return false;
        }
        recoveryIds.insert(r.id);
        r.surface = QPointF(x, y);
        level.recoveryPoints.append(r);
    }

    // 静态障碍
    const QJsonArray obstacles = o.value(QStringLiteral("obstacles")).toArray();
    QSet<QString> obstacleIds;
    for (const QJsonValue &v : obstacles) {
        const QJsonObject oo = v.toObject();
        StaticObstacle ob;
        ob.id = oo.value(QStringLiteral("id")).toString();
        ob.safeTop = oo.value(QStringLiteral("safe_top")).toBool(false);
        ob.recoveryPointId = oo.value(QStringLiteral("recovery_point")).toString();
        if (ob.id.isEmpty() || obstacleIds.contains(ob.id) || !readRect(oo, ob.rect)) {
            setError(error, prefix + QStringLiteral("障碍配置无效或 id 重复"));
            return false;
        }
        if (!ob.recoveryPointId.isEmpty() && !recoveryIds.contains(ob.recoveryPointId)) {
            setError(error, prefix + QStringLiteral("障碍 %1 引用了不存在的回收台 %2")
                                    .arg(ob.id, ob.recoveryPointId));
            return false;
        }
        obstacleIds.insert(ob.id);
        level.obstacles.append(ob);
    }

    // 窄道区域
    const QJsonArray narrows = o.value(QStringLiteral("narrow_zones")).toArray();
    for (const QJsonValue &v : narrows) {
        NarrowZone z;
        if (!readRect(v.toObject(), z.rect)) {
            setError(error, prefix + QStringLiteral("窄道区域无效"));
            return false;
        }
        level.narrowZones.append(z);
    }

    level.backgroundKey = QStringLiteral("level/bg_%1").arg(level.id);
    return true;
}

} // namespace

bool LevelRepository::loadFromJson(const QByteArray &bytes, QList<Level> &levels, QString *error)
{
    levels.clear();
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        setError(error, QStringLiteral("无法解析关卡配置 JSON：%1").arg(parseError.errorString()));
        return false;
    }
    const QJsonObject root = doc.object();
    if (root.value(QStringLiteral("schema_version")).toInt(-1) != 1) {
        setError(error, QStringLiteral("关卡配置版本不受支持"));
        return false;
    }
    const QJsonArray levelArray = root.value(QStringLiteral("levels")).toArray();
    if (levelArray.isEmpty()) {
        setError(error, QStringLiteral("关卡配置中没有任何关卡"));
        return false;
    }

    QSet<int> ids;
    for (const QJsonValue &v : levelArray) {
        Level level;
        if (!parseLevel(v.toObject(), level, error))
            return false;
        if (ids.contains(level.id)) {
            setError(error, QStringLiteral("关卡 id %1 重复").arg(level.id));
            return false;
        }
        ids.insert(level.id);
        levels.append(level);
    }
    return true;
}

bool LevelRepository::loadFromFile(const QString &path, QList<Level> &levels, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(error, QStringLiteral("无法读取关卡配置文件：%1").arg(file.errorString()));
        return false;
    }
    return loadFromJson(file.readAll(), levels, error);
}

} // namespace fb
