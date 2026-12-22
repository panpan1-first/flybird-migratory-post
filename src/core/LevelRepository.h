#pragma once

#include "Level.h"
#include <QByteArray>
#include <QList>
#include <QString>

namespace fb {

class LevelRepository {
public:
    static bool loadFromJson(const QByteArray &bytes, QList<Level> &levels, QString *error = nullptr);
    static bool loadFromFile(const QString &path, QList<Level> &levels, QString *error = nullptr);
};

} // namespace fb
