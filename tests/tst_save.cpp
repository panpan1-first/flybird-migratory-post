#include <QDir>
#include <QFile>
#include <array>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include "control/SaveData.h"
#include "storage/JsonFileStorage.h"

namespace {

bool writeText(const QString &path, const QByteArray &content)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    return file.write(content) == content.size();
}

QByteArray readText(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return QByteArray();
    }
    return file.readAll();
}

QByteArray validJson(int schemaVersion, int unlockedLevel, const QJsonArray &scores, bool sound)
{
    QJsonObject root;
    root.insert(QStringLiteral("schema_version"), schemaVersion);
    root.insert(QStringLiteral("unlocked_level"), unlockedLevel);
    root.insert(QStringLiteral("best_scores"), scores);
    root.insert(QStringLiteral("sound_enabled"), sound);
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

} // namespace

class SaveDataTest : public QObject
{
    Q_OBJECT

private slots:
    void missingFileUsesDefaultsAndCanSave();
    void roundTripBestScoresUnlockAndSound();
    void corruptFileIsPreservedAndBlocksWrites();
    void incompatibleVersionBlocksWrites();
    void invalidFieldsAreRejected();
    void readFailureBlocksWrites();
};

void SaveDataTest::missingFileUsesDefaultsAndCanSave()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("save.json"));
    JsonFileStorage storage(path);
    SaveData data;

    QVERIFY(data.load(&storage) == SaveResult::Missing);
    QCOMPARE(data.unlockedLevel(), 1);
    QCOMPARE(data.bestScore(1), 0);
    QCOMPARE(data.bestScore(2), 0);
    QCOMPARE(data.bestScore(3), 0);
    QVERIFY(data.isSoundEnabled());
    QVERIFY(!data.isWriteBlocked());

    QVERIFY(!storage.exists());
    QVERIFY(data.save(&storage));
    QVERIFY(storage.exists());

    SaveData reloaded;
    QVERIFY(reloaded.load(&storage) == SaveResult::Normal);
    QCOMPARE(reloaded.unlockedLevel(), 1);
    QVERIFY(reloaded.bestScores() == data.bestScores());
    QVERIFY(reloaded.isSoundEnabled());
}

void SaveDataTest::roundTripBestScoresUnlockAndSound()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("save.json"));
    JsonFileStorage storage(path);
    SaveData data;

    QVERIFY(data.load(&storage) == SaveResult::Missing);
    QCOMPARE(data.updateBest(1, 420), 420);
    QCOMPARE(data.updateBest(1, 350), 420);
    QCOMPARE(data.updateBest(1, 500), 420);
    QCOMPARE(data.bestScore(1), 420);

    data.unlockNext(1);
    QCOMPARE(data.unlockedLevel(), 2);
    QCOMPARE(data.updateBest(2, 450), 450);
    data.unlockNext(2);
    QCOMPARE(data.unlockedLevel(), 3);
    data.unlockNext(3);
    QCOMPARE(data.unlockedLevel(), 3);
    data.setSoundEnabled(false);

    QVERIFY(data.save(&storage));

    SaveData reloaded;
    QVERIFY(reloaded.load(&storage) == SaveResult::Normal);
    QCOMPARE(reloaded.unlockedLevel(), 3);
    QCOMPARE(reloaded.bestScore(1), 420);
    QCOMPARE(reloaded.bestScore(2), 450);
    QCOMPARE(reloaded.bestScore(3), 0);
    QVERIFY(!reloaded.isSoundEnabled());
    QVERIFY(!reloaded.isWriteBlocked());
}

void SaveDataTest::corruptFileIsPreservedAndBlocksWrites()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("save.json"));
    const QByteArray original = "{ not valid json";
    QVERIFY(writeText(path, original));

    JsonFileStorage storage(path);
    SaveData data;
    QVERIFY(data.load(&storage) == SaveResult::Corrupt);
    QVERIFY(data.isWriteBlocked());
    QVERIFY(!data.lastError().isEmpty());
    QVERIFY(!data.save(&storage));
    QCOMPARE(readText(path), original);

    bool backupFound = false;
    for (const QString &name : QDir(directory.path()).entryList(QDir::Files)) {
        if (name.contains(QStringLiteral(".corrupt-"))) {
            backupFound = true;
            break;
        }
    }
    QVERIFY(backupFound);
}

void SaveDataTest::incompatibleVersionBlocksWrites()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("save.json"));
    const QByteArray original = validJson(99, 2, QJsonArray{0, 400, 0}, true);
    QVERIFY(writeText(path, original));

    JsonFileStorage storage(path);
    SaveData data;
    QVERIFY(data.load(&storage) == SaveResult::Incompatible);
    QVERIFY(data.isWriteBlocked());
    QVERIFY(!data.save(&storage));
    QCOMPARE(readText(path), original);
}

void SaveDataTest::invalidFieldsAreRejected()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    struct Case {
        const char *name;
        QByteArray content;
        int expectedUnlocked;
        QJsonArray expectedScores;
        bool expectedSound;
    };

    const QList<Case> cases = {
        {"unlocked-out-of-range", validJson(1, 4, QJsonArray{0, 0, 0}, true), 1, QJsonArray{0, 0, 0}, true},
        {"wrong-score-count", validJson(1, 1, QJsonArray{0, 0}, true), 1, QJsonArray{0, 0, 0}, true},
        {"invalid-score", validJson(1, 1, QJsonArray{250, 0, 0}, true), 1, QJsonArray{0, 0, 0}, true},
        {"wrong-sound-type", validJson(1, 1, QJsonArray{0, 0, 0}, true).replace("\"sound_enabled\":true", "\"sound_enabled\":\"yes\""), 1, QJsonArray{0, 0, 0}, true},
        {"schema-type", QByteArray("{\"schema_version\":\"1\",\"unlocked_level\":1,\"best_scores\":[0,0,0],\"sound_enabled\":true}"), 1, QJsonArray{0, 0, 0}, true},
        {"unlock-consistency", validJson(1, 1, QJsonArray{420, 0, 0}, true), 2, QJsonArray{420, 0, 0}, true},
    };

    for (const Case &testCase : cases) {
        const QString path = directory.filePath(QStringLiteral("%1.json").arg(QString::fromLatin1(testCase.name)));
        QVERIFY(writeText(path, testCase.content));
        JsonFileStorage storage(path);
        SaveData data;
        const SaveResult result = data.load(&storage);
        if (result != SaveResult::Normal) {
            qWarning() << "case" << testCase.name << "returned" << static_cast<int>(result);
        }
        QVERIFY(result == SaveResult::Normal);
        QVERIFY(!data.isWriteBlocked());
        QCOMPARE(data.unlockedLevel(), testCase.expectedUnlocked);
        const std::array<int, 3> expectedScores = {testCase.expectedScores.at(0).toInt(),
                                                   testCase.expectedScores.at(1).toInt(),
                                                   testCase.expectedScores.at(2).toInt()};
        QVERIFY(data.bestScores() == expectedScores);
        QCOMPARE(data.isSoundEnabled(), testCase.expectedSound);
    }
}

void SaveDataTest::readFailureBlocksWrites()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("save.json"));
    QVERIFY(QDir().mkpath(path));

    JsonFileStorage storage(path);
    SaveData data;
    QVERIFY(data.load(&storage) == SaveResult::ReadWriteError);
    QVERIFY(data.isWriteBlocked());
    QVERIFY(!data.lastError().isEmpty());
    QVERIFY(!data.save(&storage));
}

QTEST_GUILESS_MAIN(SaveDataTest)
#include "tst_save.moc"
