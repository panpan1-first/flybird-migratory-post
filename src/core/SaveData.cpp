#include "SaveData.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QStandardPaths>
#include <cmath>

namespace fb {

namespace {
const QString kUnreadableNotice = QStringLiteral("记录无法读取，本次使用默认进度");
}

void SaveData::sanitize()
{
    if (bestScores.size() != 3)
        bestScores = QVector<int>{0, 0, 0};
    for (int &score : bestScores) {
        if (score < 300 || score > 480)
            score = 0;
    }
    if (unlockedLevel < 1 || unlockedLevel > 3)
        unlockedLevel = 1;
    schemaVersion = 1;
}

void SaveData::reconcileUnlock()
{
    sanitize();
    // 解锁进度以最高分可推导的结果为准
    int derived = 1;
    for (int i = 0; i < 3; ++i) {
        if (bestScores[i] > 0)
            derived = qMax(derived, qMin(3, i + 2));
    }
    unlockedLevel = derived;
}

QString SaveStore::defaultFilePath()
{
    QString base = qEnvironmentVariable("LOCALAPPDATA");
    if (base.isEmpty()) {
        base = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    }
    if (base.isEmpty())
        base = QDir::homePath();
    return QDir(base).filePath(QStringLiteral("MigratoryPost/save.json"));
}

SaveStore::SaveStore()
    : m_filePath(defaultFilePath())
{
}

SaveStore::SaveStore(const QString &filePath)
    : m_filePath(filePath)
{
}

SaveLoadResult SaveStore::load() const
{
    SaveLoadResult result;
    result.data = SaveData();

    QFile file(m_filePath);
    if (!file.exists())
        return result;

    if (!file.open(QIODevice::ReadOnly)) {
        result.preserveOriginal = true;
        result.notice = kUnreadableNotice;
        return result;
    }
    const QByteArray bytes = file.readAll();
    file.close();

    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        result.preserveOriginal = true;
        result.notice = kUnreadableNotice;
        return result;
    }

    const QJsonObject root = doc.object();
    const QJsonValue schemaValue = root.value(QStringLiteral("schema_version"));
    if (!schemaValue.isDouble() || schemaValue.toInt(-1) != 1 || schemaValue.toDouble() != schemaValue.toInt()) {
        result.preserveOriginal = true;
        result.notice = kUnreadableNotice;
        return result;
    }

    SaveData data;
    // 单个字段损坏时使用该字段默认值，其余字段继续读取
    const QJsonValue unlockedValue = root.value(QStringLiteral("unlocked_level"));
    if (unlockedValue.isDouble()) {
        const int v = unlockedValue.toInt();
        data.unlockedLevel = (v >= 1 && v <= 3) ? v : 1;
    }

    const QJsonValue scoresValue = root.value(QStringLiteral("best_scores"));
    if (scoresValue.isArray()) {
        const QJsonArray arr = scoresValue.toArray();
        for (int i = 0; i < 3; ++i) {
            const QJsonValue v = arr.at(i);
            if (!v.isDouble())
                continue;
            const qreal d = v.toDouble();
            if (std::floor(d) != d)
                continue;
            const int score = static_cast<int>(d);
            if (score >= 300 && score <= 480)
                data.bestScores[i] = score;
        }
    }

    const QJsonValue soundValue = root.value(QStringLiteral("sound_enabled"));
    if (soundValue.isBool())
        data.soundEnabled = soundValue.toBool();

    data.reconcileUnlock();
    result.data = data;
    return result;
}

bool SaveStore::save(const SaveData &data, QString *error) const
{
    SaveData clean = data;
    clean.schemaVersion = 1;
    clean.sanitize();

    QJsonObject root;
    root.insert(QStringLiteral("schema_version"), clean.schemaVersion);
    root.insert(QStringLiteral("unlocked_level"), clean.unlockedLevel);
    QJsonArray scores;
    for (int score : clean.bestScores)
        scores.append(score);
    root.insert(QStringLiteral("best_scores"), scores);
    root.insert(QStringLiteral("sound_enabled"), clean.soundEnabled);

    const QString dirPath = QFileInfo(m_filePath).absolutePath();
    if (!QDir().mkpath(dirPath)) {
        if (error)
            *error = QStringLiteral("无法创建存档目录");
        return false;
    }

    QSaveFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}

} // namespace fb
