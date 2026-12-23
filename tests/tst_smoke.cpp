#include <QFile>
#include <QtTest>

#include "domain/GameConstants.h"

class SmokeTest : public QObject
{
    Q_OBJECT

private slots:
    void resourcesAreAvailable()
    {
        QVERIFY(QFile::exists(QStringLiteral(":/assets/bird/bird_idle.png")));
        QVERIFY(QFile::exists(QStringLiteral(":/assets/level/bg_level_1.png")));
        QVERIFY(QFile::exists(QStringLiteral(":/assets/audio/flap.wav")));
    }

    void birdDisplayIsReadable()
    {
        // Playtest feedback: the bird must read clearly against the 3200x1080
        // scene. Display geometry was raised to 96x72 while the collision box
        // stays 24x18.
        QCOMPARE(GameConstants::BirdDisplayWidth, 96.0);
        QCOMPARE(GameConstants::BirdDisplayHeight, 72.0);
        QCOMPARE(GameConstants::BirdCollisionWidth, 24.0);
        QCOMPARE(GameConstants::BirdCollisionHeight, 18.0);
    }

    void displayAndPickupRangesAreForgiving()
    {
        // Playtest feedback: bigger letter/mailbox art and wider pickup, wind
        // absorb and delivery ranges, while collision boxes stay unchanged.
        QCOMPARE(GameConstants::LetterDisplayWidth, 44.0);
        QCOMPARE(GameConstants::LetterDisplayHeight, 36.0);
        QCOMPARE(GameConstants::LetterCollisionWidth, 20.0);
        QCOMPARE(GameConstants::LetterCollisionHeight, 14.0);
        QCOMPARE(GameConstants::MailboxDisplayWidth, 88.0);
        QCOMPARE(GameConstants::MailboxDisplayHeight, 124.0);
        QCOMPARE(GameConstants::MailboxWidth, 48.0);
        QCOMPARE(GameConstants::MailboxHeight, 36.0);
        QCOMPARE(GameConstants::RecoverDistance, 96.0);
        QCOMPARE(GameConstants::WindSourceCollectRadius, 96.0);
    }
};

QTEST_GUILESS_MAIN(SmokeTest)
#include "tst_smoke.moc"
