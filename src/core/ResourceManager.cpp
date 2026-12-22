#include "ResourceManager.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

namespace fb {

namespace {
QSizeF parseSize(const QJsonValue &value)
{
    const QJsonArray arr = value.toArray();
    if (arr.size() != 2 || !arr.at(0).isDouble() || !arr.at(1).isDouble())
        return QSizeF();
    return QSizeF(arr.at(0).toDouble(), arr.at(1).toDouble());
}
} // namespace

bool ResourceManager::load(QString *error)
{
    m_assets.clear();
    m_cache.clear();

    QFile file(QStringLiteral(":/resource_manifest.json"));
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QStringLiteral("无法读取资源清单 resource_manifest.json");
        return false;
    }

    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (error)
            *error = QStringLiteral("资源清单 resource_manifest.json 格式无效：%1")
                         .arg(parseError.errorString());
        return false;
    }

    const QJsonObject root = doc.object();
    const QJsonArray assets = root.value(QStringLiteral("assets")).toArray();
    if (assets.isEmpty()) {
        if (error)
            *error = QStringLiteral("资源清单中没有任何图像资源");
        return false;
    }

    QStringList missingImages;
    for (const QJsonValue &value : assets) {
        const QJsonObject obj = value.toObject();
        ResourceAsset a;
        a.key = obj.value(QStringLiteral("key")).toString();
        a.path = obj.value(QStringLiteral("path")).toString();
        a.logicalSize = parseSize(obj.value(QStringLiteral("logical_size")));
        a.collisionSize = parseSize(obj.value(QStringLiteral("collision_size")));
        a.required = obj.value(QStringLiteral("required")).toBool(true);
        if (a.key.isEmpty() || a.path.isEmpty()) {
            if (error)
                *error = QStringLiteral("资源清单存在缺少 key 或 path 的条目");
            return false;
        }
        if (a.required && !QFile::exists(a.path))
            missingImages << QStringLiteral("%1（%2）").arg(a.key, a.path);
        m_assets.insert(a.key, a);
    }

    // 音频缺失允许静音运行（NFR-04），仅登记备用路径，不阻断启动。
    const QJsonArray audioAssets = root.value(QStringLiteral("audio_assets")).toArray();
    for (const QJsonValue &value : audioAssets) {
        const QJsonObject obj = value.toObject();
        ResourceAsset a;
        a.key = obj.value(QStringLiteral("key")).toString();
        a.path = obj.value(QStringLiteral("path")).toString();
        a.audio = true;
        a.required = false;
        if (!a.key.isEmpty() && !a.path.isEmpty())
            m_assets.insert(a.key, a);
    }

    if (!missingImages.isEmpty()) {
        if (error)
            *error = QStringLiteral("以下图像资源缺失：\n%1").arg(missingImages.join('\n'));
        return false;
    }
    return true;
}

const ResourceAsset *ResourceManager::asset(const QString &key) const
{
    const auto it = m_assets.constFind(key);
    return it == m_assets.constEnd() ? nullptr : &it.value();
}

QPixmap ResourceManager::pixmap(const QString &key) const
{
    const auto cached = m_cache.constFind(key);
    if (cached != m_cache.constEnd())
        return cached.value();

    const ResourceAsset *a = asset(key);
    QPixmap pm;
    if (a && !a->audio)
        pm = QPixmap(a->path);
    if (pm.isNull()) {
        const ResourceAsset *missing = asset(QStringLiteral("common/missing"));
        if (missing)
            pm = QPixmap(missing->path);
    }
    m_cache.insert(key, pm);
    return pm;
}

QSizeF ResourceManager::logicalSize(const QString &key) const
{
    const ResourceAsset *a = asset(key);
    return a ? a->logicalSize : QSizeF();
}

} // namespace fb
