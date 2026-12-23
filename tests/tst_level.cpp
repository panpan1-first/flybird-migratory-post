#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "control/LevelRepository.h"
#include "domain/GameConstants.h"
#include "domain/Level.h"

class LevelTest : public QObject
{
    Q_OBJECT

private slots:
    void loadFirstLevel();
    void loadAllThreeLevels();
    void invalidLevelIdIsRejected();
    void missingOrBrokenConfigIsReported();
    void allRecoveryReferencesResolve();
};

void LevelTest::loadFirstLevel()
{
    LevelRepository repository;
    QVERIFY(repository.levelCount() >= 3);

    QString error;
    std::unique_ptr<Level> level = repository.load(1, &error);

    QVERIFY(level != nullptr);
    QVERIFY(error.isEmpty());
    QCOMPARE(level->levelId(), 1);
    QVERIFY(qAbs(level->worldWidth() - 3200.0) < 1e-6);
    QVERIFY(qAbs(level->worldHeight() - 1080.0) < 1e-6);
    QVERIFY(level->name() == QStringLiteral("林间初投"));
    QVERIFY(qAbs(level->groundY() - 1040.0) < 1e-6);
    QVERIFY(level->isPostOffice(level->birdStart()));

    QCOMPARE(static_cast<int>(level->mailboxes().size()), GameConstants::MaxLetters);
    QVERIFY(level->mailbox(QStringLiteral("A")) != nullptr);
    QVERIFY(level->mailbox(QStringLiteral("B")) != nullptr);
    QVERIFY(level->mailbox(QStringLiteral("C")) != nullptr);
    for (const auto &mailbox : level->mailboxes()) {
        const QRectF area = mailbox->receiveArea();
        QVERIFY(qAbs(area.width() - 48.0) < 1e-6);
        QVERIFY(qAbs(area.height() - 36.0) < 1e-6);
    }

    QVERIFY(!level->obstacles().empty());
    QVERIFY(level->recoveryPoint(QStringLiteral("r1")).has_value());
    QVERIFY(level->windSources().size() >= 1);
    QVERIFY(level->windSources().size() <= 2);
    for (const auto &source : level->windSources()) {
        QVERIFY(!source->id().isEmpty());
        QVERIFY(source->radius() > 0.0);
        QVERIFY(source->refreshSeconds() > 0.0);
        QVERIFY(source->fixedField().range().width() > 0.0);
        QVERIFY(source->fixedField().range().height() > 0.0);
    }
}

void LevelTest::loadAllThreeLevels()
{
    LevelRepository repository;
    QString error;
    const std::vector<std::unique_ptr<Level>> levels = repository.loadAll(&error);

    QVERIFY(error.isEmpty());
    QCOMPARE(static_cast<int>(levels.size()), 3);
    for (int i = 0; i < static_cast<int>(levels.size()); ++i) {
        const Level &level = *levels.at(static_cast<std::size_t>(i));
        QCOMPARE(level.levelId(), i + 1);
        QCOMPARE(static_cast<int>(level.mailboxes().size()), GameConstants::MaxLetters);
        QVERIFY(level.windSources().size() >= 1);
        QVERIFY(level.windSources().size() <= 2);
        QVERIFY(!level.name().isEmpty());
    }
}

void LevelTest::invalidLevelIdIsRejected()
{
    LevelRepository repository;
    QString error;

    QVERIFY(repository.load(0, &error) == nullptr);
    QVERIFY(!error.isEmpty());
    error.clear();
    QVERIFY(repository.load(4, &error) == nullptr);
    QVERIFY(!error.isEmpty());
}

void LevelTest::missingOrBrokenConfigIsReported()
{
    QString error;

    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());
    LevelRepository emptyRepository(temporaryDirectory.path());
    QVERIFY(emptyRepository.load(1, &error) == nullptr);
    QVERIFY(!error.isEmpty());

    const QString path = temporaryDirectory.filePath(QStringLiteral("level1.json"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("{}");
    file.close();

    LevelRepository brokenRepository(temporaryDirectory.path());
    error.clear();
    QVERIFY(brokenRepository.load(1, &error) == nullptr);
    QVERIFY(!error.isEmpty());
}

void LevelTest::allRecoveryReferencesResolve()
{
    LevelRepository repository;
    QString error;
    std::unique_ptr<Level> level = repository.load(1, &error);
    QVERIFY(level != nullptr);

    bool foundRecoveryReference = false;
    for (const auto &obstacle : level->obstacles()) {
        const QString recoveryId = obstacle->recoveryPointId();
        if (recoveryId.isEmpty()) {
            continue;
        }
        foundRecoveryReference = true;
        QVERIFY(level->recoveryPoint(recoveryId).has_value());
    }
    QVERIFY(foundRecoveryReference);
}

QTEST_GUILESS_MAIN(LevelTest)
#include "tst_level.moc"
