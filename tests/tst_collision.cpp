#include <QtTest>

#include "domain/Letter.h"
#include "domain/Mailbox.h"
#include "domain/StaticObstacle.h"

class CollisionTest : public QObject
{
    Q_OBJECT

private slots:
    void mailboxMatchesOnlyItsAddress();
    void mailboxContainsCrossingPaths();
    void mailboxReceivesOnce();
    void contactSideDetectsEachSide();
    void contactSidePrefersTopOnTies();
    void obstacleContainsPoints();
};

void CollisionTest::mailboxMatchesOnlyItsAddress()
{
    const Mailbox mailboxA(QStringLiteral("A"), QRectF(100.0, 100.0, 48.0, 36.0));
    const Mailbox mailboxB(QStringLiteral("B"), QRectF(200.0, 100.0, 48.0, 36.0));
    const Letter letterForA(QStringLiteral("letter-id-1"), QStringLiteral("A"));
    const Letter letterForB(QStringLiteral("letter-id-2"), QStringLiteral("B"));

    QVERIFY(mailboxA.matches(letterForA));
    QVERIFY(!mailboxA.matches(letterForB));
    QVERIFY(mailboxB.matches(letterForB));
    QVERIFY(!mailboxB.matches(letterForA));
}

void CollisionTest::mailboxContainsCrossingPaths()
{
    const Mailbox mailbox(QStringLiteral("A"), QRectF(100.0, 100.0, 48.0, 36.0));

    QVERIFY(mailbox.containsPath(QPointF(0.0, 118.0), QPointF(200.0, 118.0)));
    QVERIFY(mailbox.containsPath(QPointF(0.0, 118.0), QPointF(400.0, 118.0)));
    QVERIFY(mailbox.containsPath(QPointF(120.0, 0.0), QPointF(120.0, 300.0)));
    QVERIFY(!mailbox.containsPath(QPointF(0.0, 0.0), QPointF(50.0, 50.0)));

    // The 48x36 receive area is widened to cover the enlarged mailbox art and
    // the letter's half-size (10 x 7). Delivery box: x 60..188, y -7..151.
    QVERIFY(mailbox.containsPath(QPointF(0.0, -7.0), QPointF(200.0, -7.0)));
    QVERIFY(!mailbox.containsPath(QPointF(0.0, -8.0), QPointF(200.0, -8.0)));
    QVERIFY(mailbox.containsPath(QPointF(0.0, 151.0), QPointF(200.0, 151.0)));
    QVERIFY(!mailbox.containsPath(QPointF(0.0, 152.0), QPointF(200.0, 152.0)));
    QVERIFY(mailbox.containsPath(QPointF(60.0, 200.0), QPointF(60.0, 0.0)));
    QVERIFY(!mailbox.containsPath(QPointF(59.0, 200.0), QPointF(59.0, 0.0)));
    QVERIFY(mailbox.containsPath(QPointF(188.0, 200.0), QPointF(188.0, 0.0)));
    QVERIFY(!mailbox.containsPath(QPointF(189.0, 200.0), QPointF(189.0, 0.0)));
}

void CollisionTest::mailboxReceivesOnce()
{
    Mailbox mailbox(QStringLiteral("A"), QRectF(100.0, 100.0, 48.0, 36.0));

    QVERIFY(!mailbox.isReceived());
    QVERIFY(mailbox.receive(QStringLiteral("A")));
    QVERIFY(mailbox.isReceived());
    QCOMPARE(mailbox.receivedLetterId(), QStringLiteral("A"));
    QVERIFY(!mailbox.receive(QStringLiteral("A")));

    mailbox.reset();
    QVERIFY(!mailbox.isReceived());
    QVERIFY(mailbox.receivedLetterId().isEmpty());
    QVERIFY(mailbox.receive(QStringLiteral("A")));
}

void CollisionTest::contactSideDetectsEachSide()
{
    const StaticObstacle obstacle(QStringLiteral("stone"),
                                 QRectF(100.0, 100.0, 64.0, 64.0));

    QVERIFY(obstacle.contactSide(QRectF(110.0, 84.0, 24.0, 18.0)) == ContactSide::Top);
    QVERIFY(obstacle.contactSide(QRectF(80.0, 110.0, 24.0, 18.0)) == ContactSide::Left);
    QVERIFY(obstacle.contactSide(QRectF(160.0, 110.0, 24.0, 18.0)) == ContactSide::Right);
    QVERIFY(obstacle.contactSide(QRectF(110.0, 160.0, 24.0, 18.0)) == ContactSide::Bottom);
    QVERIFY(obstacle.contactSide(QRectF(0.0, 0.0, 24.0, 18.0)) == ContactSide::None);
}

void CollisionTest::contactSidePrefersTopOnTies()
{
    const StaticObstacle obstacle(QStringLiteral("tie"), QRectF(0.0, 0.0, 20.0, 20.0));
    QVERIFY(obstacle.contactSide(QRectF(0.0, 0.0, 20.0, 20.0)) == ContactSide::Top);
}

void CollisionTest::obstacleContainsPoints()
{
    const StaticObstacle obstacle(QStringLiteral("stone"),
                                 QRectF(100.0, 100.0, 64.0, 64.0));

    QVERIFY(obstacle.contains(QPointF(120.0, 120.0)));
    QVERIFY(!obstacle.contains(QPointF(99.0, 100.0)));
    QCOMPARE(obstacle.id(), QStringLiteral("stone"));
    QVERIFY(obstacle.bounds() == QRectF(100.0, 100.0, 64.0, 64.0));
    QVERIFY(!obstacle.topSafe());
    QVERIFY(obstacle.recoveryPointId().isEmpty());
}

QTEST_GUILESS_MAIN(CollisionTest)
#include "tst_collision.moc"
