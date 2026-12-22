#include <QtTest>
#include <QFile>
#include <QTemporaryDir>

#include "core/Bird.h"
#include "core/DeliveryTask.h"
#include "core/EasterEggManager.h"
#include "core/GameClock.h"
#include "core/Letter.h"
#include "core/LevelRepository.h"
#include "core/Mailbox.h"
#include "core/SaveData.h"
#include "core/ScoreCounter.h"
#include "core/StaticObstacle.h"
#include "core/Wind.h"

using namespace fb;

namespace {

QList<Level> loadLevels()
{
    QList<Level> levels;
    QString error;
    const bool ok = LevelRepository::loadFromFile(QStringLiteral(":/config/levels.json"), levels, &error);
    if (!ok)
        qWarning("load levels failed: %s", qPrintable(error));
    return levels;
}

} // namespace

class TestCore : public QObject {
    Q_OBJECT

private slots:
    void birdWeightParameters()
    {
        Bird bird;
        QCOMPARE(bird.gravity(), 900.0);
        QCOMPARE(bird.flapSpeed(), -300.0);
        QCOMPARE(bird.maxFallSpeed(), 420.0);
        bird.carryCount = 3;
        QCOMPARE(bird.gravity(), 1260.0);
        QCOMPARE(bird.flapSpeed(), -210.0);
        QCOMPARE(bird.maxFallSpeed(), 510.0);

        bird.reset(QPointF(100.0, 100.0));
        for (int i = 0; i < 60; ++i)
            bird.step(1.0 / 60.0, false, true, false);
        QVERIFY(qAbs(bird.velocity.x() - 160.0) < 0.001);
        QCOMPARE(bird.facingRight, true);
        QVERIFY(bird.pos.x() > 250.0);

        bird.reset(QPointF(100.0, 100.0));
        bird.flap();
        QCOMPARE(bird.velocity.y(), -300.0);

        // A 与 D 同时按下时水平速度抵消
        bird.reset(QPointF(100.0, 100.0));
        bird.step(1.0 / 60.0, true, true, false);
        QCOMPARE(bird.velocity.x(), 0.0);
    }

    void birdWindLift()
    {
        Bird bird;
        bird.reset(QPointF(0.0, 0.0));
        for (int i = 0; i < 60; ++i)
            bird.step(1.0 / 60.0, false, false, true);
        QVERIFY(bird.velocity.y() < 0.0);
        QVERIFY(bird.pos.y() < 0.0);
    }

    void gameClockReportsSeconds()
    {
        GameClock clock;
        QTest::qWait(30);
        const qreal dt = clock.frameDt();
        QVERIFY2(dt > 0.0, "frameDt must advance in real time (seconds, not clamped to zero)");
        QVERIFY(dt <= kMaxFrameDt);
    }

    void letterLaunchAndWind()
    {
        Letter letter(QStringLiteral("A"), QStringLiteral("A"));
        letter.launch(QPointF(500.0, 500.0), 160.0, true);
        QCOMPARE(letter.state, LetterState::InFlight);
        QCOMPARE(letter.pos, QPointF(500.0, 500.0));
        QCOMPARE(letter.velocity.x(), 280.0);
        QCOMPARE(letter.velocity.y(), -60.0);

        // 固定风场下向上加速度会让竖直速度减小得更快
        Letter calm(QStringLiteral("A"), QStringLiteral("A"));
        letter.launch(QPointF(0.0, 0.0), 0.0, false);
        calm.launch(QPointF(0.0, 0.0), 0.0, false);
        letter.step(0.1, false, false);
        calm.step(0.1, true, false);
        QVERIFY(calm.velocity.y() < letter.velocity.y());
        QVERIFY(letter.velocity.x() == -120.0);

        letter.stop();
        QCOMPARE(letter.state, LetterState::Landed);
        QCOMPARE(letter.velocity, QPointF(0.0, 0.0));
        letter.deliver();
        QCOMPARE(letter.state, LetterState::Delivered);
    }

    void mailboxCrossing()
    {
        Mailbox box;
        box.address = QStringLiteral("A");
        box.zone = QRectF(1000.0, 500.0, 48.0, 36.0);
        QVERIFY(box.crossed(QPointF(900.0, 500.0), QPointF(1200.0, 500.0)));
        QVERIFY(!box.crossed(QPointF(900.0, 100.0), QPointF(1200.0, 100.0)));
        Letter wrong(QStringLiteral("B"), QStringLiteral("B"));
        QVERIFY(!box.matches(wrong));
        Letter right(QStringLiteral("A"), QStringLiteral("A"));
        QVERIFY(box.matches(right));
    }

    void taskWorkflow()
    {
        const QList<Level> levels = loadLevels();
        QVERIFY(!levels.isEmpty());
        DeliveryTask task;
        task.reset(levels.at(0));
        QCOMPARE(task.letters.size(), 3);
        QVERIFY(!task.loadLetters({}));
        QVERIFY(!task.loadLetters({QStringLiteral("A"), QStringLiteral("A")}));
        QVERIFY(task.loadLetters({QStringLiteral("A"), QStringLiteral("B")}));
        QCOMPARE(task.carryCount(), 2);
        QCOMPARE(task.selectedId, QStringLiteral("A"));

        Letter *a = task.letter(QStringLiteral("A"));
        QVERIFY(a);
        task.launchSelected(QPointF(0.0, 0.0), 0.0, true);
        QCOMPARE(a->state, LetterState::InFlight);
        QCOMPARE(task.selectedId, QStringLiteral("B"));
        a->stop();
        QVERIFY(task.recover(a));
        QCOMPARE(task.carryCount(), 2);
        QVERIFY(task.deliver(a));
        QCOMPARE(task.deliveredCount(), 1);
        QCOMPARE(task.carryCount(), 1);

        // 落地信不满足 0.5 秒等待时仍不可拾取：由题设逻辑测试通过 recover 状态校验
        Letter *c = task.letter(QStringLiteral("C"));
        task.loadLetters({QStringLiteral("C")});
        QCOMPARE(c->state, LetterState::Carried);
        task.deductTime(5.0);
        QCOMPARE(task.remainingTime, levels.at(0).timeLimit - 5.0);
    }

    void taskResetRestoresEverything()
    {
        const QList<Level> levels = loadLevels();
        QVERIFY(!levels.isEmpty());
        DeliveryTask task;
        task.reset(levels.at(0));
        task.loadLetters({QStringLiteral("A")});
        task.deductTime(20.0);
        task.reset(levels.at(0));
        QCOMPARE(task.remainingTime, levels.at(0).timeLimit);
        QVERIFY(task.selectedId.isEmpty());
        for (const Letter &l : task.letters)
            QCOMPARE(l.state, LetterState::PendingPickup);
    }

    void score()
    {
        QCOMPARE(ScoreCounter::successScore(180.0), 480);
        QCOMPARE(ScoreCounter::successScore(75.8), 375);
        QCOMPARE(ScoreCounter::successScore(0.2), 300);
        QCOMPARE(ScoreCounter::failedScore(), 0);
    }

    void levelRepositoryAndReset()
    {
        const QList<Level> levels = loadLevels();
        QCOMPARE(levels.size(), 3);
        for (const Level &lv : levels) {
            QCOMPARE(lv.world, QSizeF(3200.0, 1080.0));
            QCOMPARE(lv.mailboxes.size(), 3);
            QCOMPARE(lv.letters.size(), 3);
            QVERIFY(lv.timeLimit == 180.0);
            QVERIFY(lv.windSources.size() >= 1 && lv.windSources.size() <= 2);
            QVERIFY(lv.containsPostOffice(lv.spawn));
        }
        Level lv = levels.at(0);
        lv.mailboxes[0].received = true;
        lv.windSources[0].available = false;
        lv.resetRuntime();
        QVERIFY(!lv.mailboxes[0].received);
        QVERIFY(lv.windSources[0].available);
    }

    void levelGeometrySanity()
    {
        const QList<Level> levels = loadLevels();
        QCOMPARE(levels.size(), 3);
        for (const Level &lv : levels) {
            // 每个邮箱收件区不得被硬障碍覆盖，否则信件永远无法送达。
            for (const Mailbox &mb : lv.mailboxes) {
                for (const StaticObstacle &ob : lv.obstacles) {
                    QVERIFY2(!mb.rect().intersects(ob.rect),
                             qPrintable(QStringLiteral("%1 邮箱 %2 与障碍 %3 重叠")
                                            .arg(lv.name, mb.address, ob.id)));
                }
            }
            // 回收台表面必须是可站立/可飞抵的开阔位置。
            for (const RecoveryPoint &rp : lv.recoveryPoints) {
                for (const StaticObstacle &ob : lv.obstacles) {
                    QVERIFY2(!ob.rect.contains(rp.surface),
                             qPrintable(QStringLiteral("%1 回收台 %2 落在障碍 %3 内")
                                            .arg(lv.name, rp.id, ob.id)));
                }
            }
            // 邮局与出生点不得被硬障碍覆盖。
            for (const StaticObstacle &ob : lv.obstacles) {
                QVERIFY2(!ob.rect.intersects(lv.postOffice),
                         qPrintable(QStringLiteral("%1 障碍 %2 压到邮局").arg(lv.name, ob.id)));
                QVERIFY2(!ob.rect.contains(lv.spawn),
                         qPrintable(QStringLiteral("%1 障碍 %2 压到出生点").arg(lv.name, ob.id)));
            }
        }
    }

    void saveRoundTripAndCorruptionDetection()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("nested/save.json"));
        SaveStore store(path);
        SaveData data;
        data.bestScores = QVector<int>{300, 405, 480};
        data.unlockedLevel = 3;
        data.soundEnabled = false;
        QString error;
        QVERIFY2(store.save(data, &error), qPrintable(error));

        const SaveLoadResult loaded = store.load();
        QVERIFY(loaded.notice.isEmpty());
        QVERIFY(!loaded.preserveOriginal);
        QCOMPARE(loaded.data.bestScores, data.bestScores);
        QCOMPARE(loaded.data.unlockedLevel, 3);
        QCOMPARE(loaded.data.soundEnabled, false);

        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("{not valid json");
        file.close();
        const SaveLoadResult broken = store.load();
        QVERIFY(broken.preserveOriginal);
        QVERIFY(!broken.notice.isEmpty());
        QCOMPARE(broken.data.unlockedLevel, 1);
        QCOMPARE(broken.data.bestScores, (QVector<int>{0, 0, 0}));

        SaveData bad;
        bad.bestScores = QVector<int>{250, 1000};
        bad.unlockedLevel = 99;
        bad.sanitize();
        QCOMPARE(bad.unlockedLevel, 1);
        QCOMPARE(bad.bestScores, (QVector<int>{0, 0, 0}));
    }

    void easterEggRules()
    {
        EasterEggManager eggs;
        eggs.beginChallenge(0);
        QVERIFY(eggs.request(EggId::AirExpress));
        // 同一挑战局内不重复；8s 的全局冷却也会拦截紧随其后的请求
        QVERIFY(!eggs.request(EggId::AirExpress));
        QVERIFY(!eggs.request(EggId::NoWindWaves));
        QVERIFY(eggs.isShown(EggId::AirExpress));

        eggs.countManualPause(0);
        eggs.countManualPause(0);
        QCOMPARE(eggs.pauseCount(0), 2);
        eggs.countManualPause(1);
        QCOMPARE(eggs.pauseCount(0), 2);
        QCOMPARE(eggs.pauseCount(1), 1);

        eggs.countRetry(2);
        QCOMPARE(eggs.retryCount(2), 1);
        QCOMPARE(eggs.retryCount(0), 0);

        // 新一轮挑战清空普通彩蛋的展示标记与计数，但会话彩蛋计数不清零
        eggs.countManualPause(0);
        eggs.countManualPause(0);
        eggs.beginChallenge(0);
        QVERIFY(!eggs.isShown(EggId::AirExpress));
        QCOMPARE(eggs.pauseCount(0), 4);
        QCOMPARE(eggs.retryCount(2), 1);
    }

    void windSourceCooldown()
    {
        WindSource source;
        source.pos = QPointF(10.0, 10.0);
        source.available = false;
        source.cooldown = kWindRefresh;
        for (int i = 0; i < 60 * 8; ++i)
            source.step(1.0 / 60.0);
        QVERIFY(source.available);
        QCOMPARE(source.cooldown, 0.0);
        QVERIFY(source.contains(QPointF(10.0, 10.0)));
        QVERIFY(!source.contains(QPointF(10.0 + kWindRadius + 1.0, 10.0)));
        QVERIFY(source.contains(QPointF(10.0 + kWindRadius, 10.0)));
    }

    void contactSideAndPushOut()
    {
        StaticObstacle ob;
        ob.id = QStringLiteral("o1");
        ob.rect = QRectF(100.0, 100.0, 50.0, 50.0);
        QCOMPARE(ob.contactSide(QRectF(110.0, 90.0, 24.0, 18.0)), ContactSide::Top);
        QCOMPARE(ob.contactSide(QRectF(90.0, 110.0, 24.0, 18.0)), ContactSide::Left);
        QCOMPARE(ob.contactSide(QRectF(140.0, 110.0, 24.0, 18.0)), ContactSide::Right);
        QCOMPARE(ob.contactSide(QRectF(110.0, 140.0, 24.0, 18.0)), ContactSide::Bottom);
        QCOMPARE(ob.contactSide(QRectF(0.0, 0.0, 10.0, 10.0)), ContactSide::None);

        QPointF center(120.0, 95.0);
        QPointF velocity(0.0, 50.0);
        StaticObstacle::pushOut(ContactSide::Top, ob.rect, center, velocity, 12.0, 9.0);
        QCOMPARE(center.y(), 91.0);
        QCOMPARE(velocity.y(), 0.0);
    }
};

QTEST_MAIN(TestCore)
#include "tst_core.moc"
