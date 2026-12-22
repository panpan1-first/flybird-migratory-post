#pragma once

#include <QHash>
#include <QList>
#include <QPixmap>
#include <QSizeF>
#include <QString>
#include <QStringList>

namespace fb {

struct ResourceAsset {
    QString key;
    QString path;
    QSizeF logicalSize;
    QSizeF collisionSize;
    bool required = false;
    bool audio = false;
};

// 读取 resource_manifest.json 并校验图像资源；运行时按资源键取图。
class ResourceManager {
public:
    bool load(QString *error = nullptr);

    const ResourceAsset *asset(const QString &key) const;
    QPixmap pixmap(const QString &key) const;
    QSizeF logicalSize(const QString &key) const;

private:
    QHash<QString, ResourceAsset> m_assets;
    mutable QHash<QString, QPixmap> m_cache;
};

} // namespace fb
