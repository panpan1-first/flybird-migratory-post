#include <QtTest>

#include "domain/Letter.h"

namespace {
bool approx(qreal actual, qreal expected, qreal epsilon = 1e-6)
{
    return qAbs(actual - expected) <= epsilon;
}
}

class LetterTest : public QObject
{
    Q_OBJECT

private slots:
    void initialStateAndPickUp();
    void launchAndFlightPhysics();
    void landingAndRecoveryConditions();
    void fallSpeedIsCapped();
    void deliveryIsFinal();
    void relocationMakesALetterRecoverableAgain();
    void resetRestoresPendingState();
};

void LetterTest::initialStateAndPickUp()
{
    Letter letter(QStringLiteral("A"), QStringLiteral("A"));

    QVERIFY(letter.state() == LetterState::PendingPickup);
    QCOMPARE(letter.id(), QStringLiteral("A"));
    QCOMPARE(letter.targetAddress(), QStringLiteral("A"));
    QVERIFY(!letter.launch(QPointF(), QPointF()));
    QVERIFY(!letter.markDelivered());
    QVERIFY(!letter.recover());

    QVERIFY(letter.pickUp());
    QVERIFY(letter.state() == LetterState::Carried);
    QVERIFY(!letter.pickUp());
}

void LetterTest::launchAndFlightPhysics()
{
    Letter letter(QStringLiteral("A"), QStringLiteral("A"));
    QVERIFY(letter.pickUp());
    QVERIFY(letter.launch(QPointF(0.0, 0.0), QPointF(120.0, -60.0)));
    QVERIFY(letter.state() == LetterState::InFlight);

    letter.updatePosition(1.0 / 60.0);

    QVERIFY(approx(letter.velocity().y(), -50.0));
    QVERIFY(approx(letter.position().x(), 2.0));
    QVERIFY(approx(letter.position().y(), -50.0 / 60.0));
    QVERIFY(approx(letter.lastPosition().x(), 0.0));
    QVERIFY(approx(letter.lastPosition().y(), 0.0));
    QVERIFY(!letter.launch(QPointF(), QPointF()));
}

void LetterTest::landingAndRecoveryConditions()
{
    Letter letter(QStringLiteral("A"), QStringLiteral("A"));
    QVERIFY(letter.pickUp());
    QVERIFY(letter.launch(QPointF(0.0, 0.0), QPointF(0.0, 0.0)));
    QVERIFY(letter.land(QPointF(100.0, 100.0)));
    QVERIFY(letter.state() == LetterState::Landed);
    QVERIFY(!letter.land(QPointF(0.0, 0.0)));

    QVERIFY(!letter.canRecover(QPointF(100.0, 100.0)));
    letter.updatePosition(0.49);
    QVERIFY(!letter.canRecover(QPointF(100.0, 100.0)));
    letter.updatePosition(0.02);
    QVERIFY(letter.canRecover(QPointF(100.0, 100.0)));
    // Playtest feedback: recovery range widened from 48px to 96px.
    QVERIFY(letter.canRecover(QPointF(196.0, 100.0)));
    QVERIFY(!letter.canRecover(QPointF(197.0, 100.0)));

    QVERIFY(letter.recover());
    QVERIFY(letter.state() == LetterState::Carried);
    QVERIFY(!letter.recover());
    QVERIFY(!letter.canRecover(QPointF(100.0, 100.0)));
}

void LetterTest::fallSpeedIsCapped()
{
    Letter letter(QStringLiteral("A"), QStringLiteral("A"));
    QVERIFY(letter.pickUp());
    QVERIFY(letter.launch(QPointF(0.0, 0.0), QPointF(0.0, 0.0)));

    // 1 秒自由落体后速度应被限制在最大下落速度 360，而不是无上限地增长。
    letter.updatePosition(1.0);
    QVERIFY(approx(letter.velocity().y(), 360.0));
    QVERIFY(approx(letter.position().y(), 360.0));

    letter.updatePosition(1.0);
    QVERIFY(approx(letter.velocity().y(), 360.0));
    QVERIFY(approx(letter.position().y(), 720.0));
}

void LetterTest::deliveryIsFinal()
{
    Letter letter(QStringLiteral("A"), QStringLiteral("A"));
    QVERIFY(letter.pickUp());
    QVERIFY(letter.launch(QPointF(0.0, 0.0), QPointF(0.0, 0.0)));
    QVERIFY(letter.markDelivered());
    QVERIFY(letter.state() == LetterState::Delivered);

    QVERIFY(!letter.markDelivered());
    QVERIFY(!letter.launch(QPointF(), QPointF()));
    QVERIFY(!letter.recover());
    QVERIFY(!letter.pickUp());
    QVERIFY(!letter.canRecover(QPointF(100.0, 100.0)));

    Letter landed(QStringLiteral("B"), QStringLiteral("B"));
    QVERIFY(landed.pickUp());
    QVERIFY(landed.launch(QPointF(), QPointF()));
    QVERIFY(landed.land(QPointF(200.0, 300.0)));
    QVERIFY(landed.markDelivered());
    QVERIFY(landed.state() == LetterState::Delivered);
}

void LetterTest::relocationMakesALetterRecoverableAgain()
{
    Letter letter(QStringLiteral("C"), QStringLiteral("C"));
    QVERIFY(letter.pickUp());
    QVERIFY(letter.launch(QPointF(), QPointF()));
    QVERIFY(letter.land(QPointF(300.0, 300.0)));
    letter.updatePosition(1.0);

    letter.relocate(QPointF(720.0, 880.0));
    QVERIFY(letter.state() == LetterState::Landed);
    QVERIFY(approx(letter.position().x(), 720.0));
    QVERIFY(approx(letter.position().y(), 880.0));
    QVERIFY(!letter.canRecover(QPointF(720.0, 880.0)));

    letter.updatePosition(0.5);
    QVERIFY(letter.canRecover(QPointF(720.0, 880.0)));

    Letter flying(QStringLiteral("A"), QStringLiteral("A"));
    QVERIFY(flying.pickUp());
    QVERIFY(flying.launch(QPointF(), QPointF()));
    flying.relocate(QPointF(1.0, 1.0));
    QVERIFY(flying.state() == LetterState::InFlight);
}

void LetterTest::resetRestoresPendingState()
{
    Letter letter(QStringLiteral("A"), QStringLiteral("A"));
    QVERIFY(letter.pickUp());
    QVERIFY(letter.launch(QPointF(1.0, 2.0), QPointF(3.0, 4.0)));
    QVERIFY(letter.markDelivered());

    letter.reset();

    QVERIFY(letter.state() == LetterState::PendingPickup);
    QVERIFY(approx(letter.position().x(), 0.0));
    QVERIFY(approx(letter.position().y(), 0.0));
    QVERIFY(approx(letter.velocity().x(), 0.0));
    QVERIFY(approx(letter.velocity().y(), 0.0));
    QVERIFY(approx(letter.landedDuration(), 0.0));
}

QTEST_GUILESS_MAIN(LetterTest)
#include "tst_letter.moc"
