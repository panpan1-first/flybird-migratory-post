#include <QtTest>

#include "domain/Bird.h"
#include "domain/GameConstants.h"

namespace {
bool approx(qreal actual, qreal expected, qreal epsilon = 1e-6)
{
    return qAbs(actual - expected) <= epsilon;
}
}

class BirdTest : public QObject
{
    Q_OBJECT

private slots:
    void initialState();
    void applyLoadRecalculatesPhysics();
    void flapAndCooldown();
    void flapRiseDecreasesWithLoad();
    void horizontalInputTurnsTheBird();
    void maxFallSpeedIsCapped();
    void collisionRectIsCentered();
    void standingOnSafeTopAndWorldClamps();
    void penetrationResolutionMovesOutOfTheObstacle();
    void windStorageAndWindForce();
    void resetRestoresDefaults();
};

void BirdTest::initialState()
{
    Bird bird;

    QVERIFY(approx(bird.position().x(), 140.0));
    QVERIFY(approx(bird.position().y(), 980.0));
    QVERIFY(approx(bird.velocity().x(), 0.0));
    QVERIFY(approx(bird.velocity().y(), 0.0));
    QVERIFY(approx(bird.gravity(), 900.0));
    QVERIFY(approx(bird.flapStrength(), -420.0));
    QVERIFY(approx(bird.maxFallSpeed(), 420.0));
    QVERIFY(approx(bird.horizontalSpeed(), 160.0));
    QVERIFY(!bird.hasStoredWind());
    QCOMPARE(bird.carriedCount(), 0);
    QCOMPARE(bird.direction(), 1);
}

void BirdTest::applyLoadRecalculatesPhysics()
{
    Bird bird;
    bird.applyLoad(3);

    QCOMPARE(bird.carriedCount(), 3);
    QVERIFY(approx(bird.gravity(), 900.0 + 3.0 * 120.0));
    QVERIFY(approx(bird.flapStrength(), -420.0 + 3.0 * 30.0));
    QVERIFY(approx(bird.maxFallSpeed(), 420.0 + 3.0 * 30.0));

    bird.applyLoad(9);
    QCOMPARE(bird.carriedCount(), GameConstants::MaxLetters);

    bird.applyLoad(-1);
    QCOMPARE(bird.carriedCount(), 0);
}

void BirdTest::flapAndCooldown()
{
    Bird bird;

    QVERIFY(bird.flap());
    QVERIFY(approx(bird.velocity().y(), -420.0));
    QVERIFY(!bird.flap());

    bird.updatePosition(0.2);
    QVERIFY(bird.flap());
    QVERIFY(approx(bird.velocity().y(), -420.0));
}

void BirdTest::flapRiseDecreasesWithLoad()
{
    auto apexRise = [](int load) {
        Bird bird;
        bird.applyLoad(load);
        bird.flap();
        const qreal startY = bird.position().y();
        qreal highest = startY;
        const qreal dt = GameConstants::FixedStepSeconds;
        for (int i = 0; i < 120; ++i) {
            bird.updatePosition(dt);
            highest = qMin(highest, bird.position().y());
            if (bird.velocity().y() > 0.0) {
                break;
            }
        }
        return startY - highest;
    };

    const qreal emptyRise = apexRise(0);
    const qreal loadedRise = apexRise(3);
    QVERIFY2(emptyRise > 90.0, qPrintable(QStringLiteral("empty rise: %1").arg(emptyRise)));
    QVERIFY2(loadedRise < emptyRise, qPrintable(QStringLiteral("loaded rise: %1").arg(loadedRise)));
    QVERIFY(loadedRise > 35.0);
}

void BirdTest::horizontalInputTurnsTheBird()
{
    const qreal dt = GameConstants::FixedStepSeconds;
    Bird bird;

    bird.setHorizontalInput(-1);
    bird.updatePosition(dt);
    QVERIFY(approx(bird.velocity().x(), -160.0));
    QVERIFY(bird.position().x() < 140.0);
    QCOMPARE(bird.direction(), -1);

    bird.setHorizontalInput(0);
    bird.updatePosition(dt);
    QVERIFY(approx(bird.velocity().x(), 0.0));
    QCOMPARE(bird.direction(), -1);

    bird.setHorizontalInput(1);
    bird.updatePosition(dt);
    QVERIFY(approx(bird.velocity().x(), 160.0));
    QCOMPARE(bird.direction(), 1);
}

void BirdTest::maxFallSpeedIsCapped()
{
    Bird bird;
    bird.applyLoad(GameConstants::MaxLetters);

    for (int i = 0; i < 300; ++i) {
        bird.updatePosition(GameConstants::FixedStepSeconds);
    }

    QVERIFY(bird.velocity().y() <= bird.maxFallSpeed() + 1e-6);
    QVERIFY(approx(bird.velocity().y(), 510.0));
}

void BirdTest::collisionRectIsCentered()
{
    Bird bird(QPointF(100.0, 200.0));
    const QRectF rect = bird.collisionRect();

    QVERIFY(approx(rect.left(), 88.0));
    QVERIFY(approx(rect.top(), 191.0));
    QVERIFY(approx(rect.width(), 24.0));
    QVERIFY(approx(rect.height(), 18.0));
}

void BirdTest::standingOnSafeTopAndWorldClamps()
{
    Bird bird(QPointF(100.0, 100.0));

    bird.standOn(200.0);
    QVERIFY(approx(bird.position().y(), 191.0));
    QVERIFY(approx(bird.velocity().y(), 0.0));
    QVERIFY(approx(bird.collisionRect().bottom(), 200.0));

    bird.clampTop(0.0);
    QVERIFY(approx(bird.collisionRect().top(), 0.0));
    QVERIFY(approx(bird.velocity().y(), 0.0));

    bird.clampBottom(GameConstants::WorldHeight);
    QVERIFY(approx(bird.collisionRect().bottom(), GameConstants::WorldHeight));
    QVERIFY(approx(bird.velocity().y(), 0.0));

    Bird leftBird(QPointF(1.0, 500.0));
    leftBird.clampHorizontally(GameConstants::WorldWidth);
    QVERIFY(approx(leftBird.collisionRect().left(), 0.0));

    Bird rightBird(QPointF(GameConstants::WorldWidth - 1.0, 500.0));
    rightBird.clampHorizontally(GameConstants::WorldWidth);
    QVERIFY(approx(rightBird.collisionRect().right(), GameConstants::WorldWidth));
}

void BirdTest::penetrationResolutionMovesOutOfTheObstacle()
{
    const QRectF obstacle(100.0, 100.0, 64.0, 64.0);

    Bird topBird;
    topBird.resolvePenetration(obstacle, ContactSide::Top);
    QVERIFY(approx(topBird.position().y(), 91.0));

    Bird leftBird;
    leftBird.resolvePenetration(obstacle, ContactSide::Left);
    QVERIFY(approx(leftBird.position().x(), 88.0));

    Bird rightBird;
    rightBird.resolvePenetration(obstacle, ContactSide::Right);
    QVERIFY(approx(rightBird.position().x(), 176.0));

    Bird bottomBird;
    bottomBird.resolvePenetration(obstacle, ContactSide::Bottom);
    QVERIFY(approx(bottomBird.position().y(), 173.0));

    Bird unchanged;
    unchanged.resolvePenetration(obstacle, ContactSide::None);
    QVERIFY(approx(unchanged.position().x(), 140.0));
    QVERIFY(approx(unchanged.position().y(), 980.0));
}

void BirdTest::windStorageAndWindForce()
{
    Bird bird;

    bird.storeWind();
    QVERIFY(bird.hasStoredWind());
    QVERIFY(bird.consumeWind());
    QVERIFY(!bird.hasStoredWind());
    QVERIFY(!bird.consumeWind());

    for (int i = 0; i < 20; ++i) {
        bird.windForce(1800.0, 300.0, 0.1);
    }
    QVERIFY(approx(bird.velocity().y(), -300.0));
}

void BirdTest::resetRestoresDefaults()
{
    Bird bird;
    bird.setHorizontalInput(1);
    bird.flap();
    bird.applyLoad(2);
    bird.storeWind();

    bird.reset(QPointF(5.0, 6.0));

    QVERIFY(approx(bird.position().x(), 5.0));
    QVERIFY(approx(bird.position().y(), 6.0));
    QVERIFY(approx(bird.velocity().x(), 0.0));
    QVERIFY(approx(bird.velocity().y(), 0.0));
    QCOMPARE(bird.carriedCount(), 0);
    QVERIFY(!bird.hasStoredWind());
    QCOMPARE(bird.direction(), 1);
    QVERIFY(approx(bird.flapCooldown(), 0.0));
    QVERIFY(approx(bird.gravity(), 900.0));
}

QTEST_GUILESS_MAIN(BirdTest)
#include "tst_bird.moc"
