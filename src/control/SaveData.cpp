#include "SaveData.h"

#include "storage/ISaveStorage.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QtMath>

#include <cmath>
#include <limits>

namespace {

constexpr int kSchemaVersion = 1;

bool readInteger(const QJsonValue &value, int &out)
{
    if (!value.isDouble()) {
        return false;
    }
    const double number = value.toDouble();
    if (!std::isfinite(number)
        || std::floor(number) != number
        || number < static_cast<double>(std::numeric_limits<int>::min())
        || number > static_cast<double>(std::numeric_limits<int>::max())) {
        return false;
    }
    out = static_cast<int>(number);
    return true;
}

} // namespace

SaveData::SaveData() = default;

SaveResult SaveData::load(ISaveStorage *storage)
{
    m_lastError.clear();
    m_writeBlocked = false;

    if (storage == nullptr) {
        m_lastError = QStringLiteral("未提供存档存储");
        return SaveResult::ReadWriteError;
    }

    if (!storage->exists()) {
        resetToDefaults();
        return SaveResult::Missing;
    }

    QByteArray raw;
    if (!storage->readRawBytes(raw)) {
        m_lastError = QStringLiteral("读取存档失败");
        m_writeBlocked = true;
        return SaveResult::ReadWriteError;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(raw, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        m_lastError = QStringLiteral("存档内容不是有效的 JSON 对象");
        m_writeBlocked = true;
        storage->quarantineCorruptFile();
        return SaveResult::Corrupt;
    }

    const QJsonObject root = document.object();

    // 版本字段用于判断兼容性；缺失或类型异常按默认版本 1 处理。
    int schema = kSchemaVersion;
    readInteger(root.value(QStringLiteral("schema_version")), schema);
    if (schema != kSchemaVersion) {
        m_lastError = QStringLiteral("存档版本不兼容：%1").arg(schema);
        m_writeBlocked = true;
        storage->quarantineCorruptFile();
        return SaveResult::Incompatible;
    }

    // DR-03：单个字段缺失、类型或范围异常时只回退该字段默认值，不覆盖原文件。
    int unlockedLevel = 1;
    int parsedUnlocked = 0;
    if (readInteger(root.value(QStringLiteral("unlocked_level")), parsedUnlocked)
        && parsedUnlocked >= 1 && parsedUnlocked <= 3) {
        unlockedLevel = parsedUnlocked;
    }

    std::array<int, 3> bestScores = {0, 0, 0};
    const QJsonValue scoresValue = root.value(QStringLiteral("best_scores"));
    if (scoresValue.isArray() && scoresValue.toArray().size() == 3) {
        const QJsonArray scoresArray = scoresValue.toArray();
        std::array<int, 3> parsedScores = {0, 0, 0};
        bool scoresValid = true;
        for (int i = 0; i < 3; ++i) {
            int score = 0;
            if (!readInteger(scoresArray.at(i), score) || !isValidScoreValue(score)) {
                scoresValid = false;
                break;
            }
            parsedScores[static_cast<std::size_t>(i)] = score;
        }
        if (scoresValid) {
            bestScores = parsedScores;
        }
    }

    bool soundEnabled = true;
    const QJsonValue soundValue = root.value(QStringLiteral("sound_enabled"));
    if (soundValue.isBool()) {
        soundEnabled = soundValue.toBool();
    }

    // 一致性校正：最高有成绩的已完成关之后的一关应处于解锁范围（上限 3）。
    int highestCompleted = 0;
    for (int i = 0; i < 3; ++i) {
        if (bestScores[static_cast<std::size_t>(i)] > 0) {
            highestCompleted = i + 1;
        }
    }
    if (highestCompleted > 0) {
        unlockedLevel = qMax(unlockedLevel, qMin(3, highestCompleted + 1));
    }

    m_schemaVersion = kSchemaVersion;
    m_unlockedLevel = unlockedLevel;
    m_bestScores = bestScores;
    m_soundEnabled = soundEnabled;
    m_writeBlocked = false;
    m_lastError.clear();
    return SaveResult::Normal;
}

bool SaveData::save(ISaveStorage *storage)
{
    if (storage == nullptr) {
        m_lastError = QStringLiteral("未提供存档存储");
        return false;
    }
    if (m_writeBlocked) {
        m_lastError = QStringLiteral("存档损坏或不兼容，本次会话禁止写回");
        return false;
    }

    QJsonArray scores;
    for (int score : m_bestScores) {
        scores.append(score);
    }

    QJsonObject root;
    root.insert(QStringLiteral("schema_version"), m_schemaVersion);
    root.insert(QStringLiteral("unlocked_level"), m_unlockedLevel);
    root.insert(QStringLiteral("best_scores"), scores);
    root.insert(QStringLiteral("sound_enabled"), m_soundEnabled);

    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (!storage->writeRawBytes(bytes)) {
        m_lastError = QStringLiteral("写入存档失败");
        return false;
    }

    m_lastError.clear();
    return true;
}

int SaveData::updateBest(int level, int score)
{
    if (level < 1 || level > 3) {
        return 0;
    }
    const std::size_t index = static_cast<std::size_t>(level - 1);
    if (score > m_bestScores[index] && isValidScoreValue(score)) {
        m_bestScores[index] = score;
    }
    return m_bestScores[index];
}

int SaveData::bestScore(int level) const
{
    if (level < 1 || level > 3) {
        return 0;
    }
    return m_bestScores[static_cast<std::size_t>(level - 1)];
}

std::array<int, 3> SaveData::bestScores() const
{
    return m_bestScores;
}

void SaveData::unlockNext(int level)
{
    if (level < 1 || level >= 3) {
        return;
    }
    m_unlockedLevel = qBound(1, qMax(m_unlockedLevel, level + 1), 3);
}

int SaveData::unlockedLevel() const
{
    return m_unlockedLevel;
}

bool SaveData::isSoundEnabled() const
{
    return m_soundEnabled;
}

void SaveData::setSoundEnabled(bool enabled)
{
    m_soundEnabled = enabled;
}

bool SaveData::isWriteBlocked() const
{
    return m_writeBlocked;
}

QString SaveData::lastError() const
{
    return m_lastError;
}

void SaveData::resetToDefaults()
{
    m_schemaVersion = kSchemaVersion;
    m_unlockedLevel = 1;
    m_bestScores = {0, 0, 0};
    m_soundEnabled = true;
    m_writeBlocked = false;
    m_lastError.clear();
}

int SaveData::schemaVersion()
{
    return kSchemaVersion;
}

bool SaveData::isValidScoreValue(int score)
{
    return score == 0 || (score >= 300 && score <= 480);
}
