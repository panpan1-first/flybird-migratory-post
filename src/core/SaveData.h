#pragma once

#include "types.h"
#include <QVector>

namespace fb {

struct SaveData {
    int schemaVersion = 1;
    int unlockedLevel = 1;
    QVector<int> bestScores{0, 0, 0};
    bool soundEnabled = true;

    void sanitize();
    void reconcileUnlock();
};

struct SaveLoadResult {
    SaveData data;
    QString notice;
    bool preserveOriginal = false;
};

class SaveStore {
public:
    static QString defaultFilePath();

    SaveStore();
    explicit SaveStore(const QString &filePath);

    SaveLoadResult load() const;
    bool save(const SaveData &data, QString *error = nullptr) const;
    QString filePath() const { return m_filePath; }

private:
    QString m_filePath;
};

} // namespace fb
