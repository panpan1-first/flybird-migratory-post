#include <QtTest>

#include "control/EasterEggManager.h"

class EasterEggTest : public QObject
{
    Q_OBJECT

private slots:
    void catalogContainsOfficialRules();
    void roundAndSessionScopes();
    void requestCooldownBlocksAndExpires();
    void sessionCountersPersistAcrossRounds();
    void candidatePriorityPrefersElevenOverTen();
};

void EasterEggTest::catalogContainsOfficialRules()
{
    EasterEggManager eggs;
    QCOMPARE(eggs.catalog().count(), 18);

    QSet<int> ids;
    for (const EasterEggRule &rule : eggs.catalog().rules()) {
        QVERIFY(rule.id >= 1 && rule.id <= 18);
        QVERIFY(!ids.contains(rule.id));
        ids.insert(rule.id);
        QCOMPARE(rule.code, QStringLiteral("EG-%1").arg(rule.id, 2, 10, QLatin1Char('0')));
        QVERIFY(!rule.line.isEmpty());
        QVERIFY(!rule.audioId.isEmpty());
    }
    QCOMPARE(ids.size(), 18);

    QCOMPARE(eggs.catalog().rule(1)->line, QStringLiteral("空气快递，包邮到家。"));
    QCOMPARE(eggs.catalog().rule(3)->line, QStringLiteral("上一阵风还没下班呢。"));
    QCOMPARE(eggs.catalog().rule(5)->line, QStringLiteral("信一封不带，你是准备出去兜风？"));
    QCOMPARE(eggs.catalog().rule(10)->line, QStringLiteral("这封写着 %1，我可不敢拆。"));
    QCOMPARE(eggs.catalog().rule(15)->line, QStringLiteral("又到茶歇时间了？"));
    QCOMPARE(eggs.catalog().rule(18)->line, QStringLiteral("邮袋空了，今天的任务圆满了。"));
    QVERIFY(eggs.catalog().rule(15)->crossRetry);
    QVERIFY(eggs.catalog().rule(16)->crossRetry);
    QVERIFY(!eggs.catalog().rule(1)->crossRetry);
}

void EasterEggTest::roundAndSessionScopes()
{
    EasterEggManager eggs;
    eggs.startRound(1, false);
    eggs.recordShown(1);
    eggs.recordShown(15);
    QVERIFY(eggs.isShown(1));
    QVERIFY(eggs.isShown(15));

    // A retry starts a new challenge round: per-round eggs are available
    // again, while EG-15/16 remember their session scope.
    eggs.startRound(1, true);
    QVERIFY(!eggs.isShown(1));
    QVERIFY(eggs.isShown(15));

    // Session eggs are tracked per level, not globally.
    eggs.startRound(2, false);
    QVERIFY(!eggs.isShown(15));
    QVERIFY(!eggs.isShown(16));
}

void EasterEggTest::requestCooldownBlocksAndExpires()
{
    EasterEggManager eggs;
    eggs.startRound(1, false);

    QVERIFY(eggs.request(2));
    QVERIFY(eggs.isShown(2));
    QVERIFY(eggs.uiCooldown() > 0.0);

    // The display interval is global and real-time. A blocked egg is neither
    // queued nor marked as shown.
    QVERIFY(!eggs.request(3));
    QVERIFY(!eggs.isShown(3));
    eggs.startRound(1, true);
    QVERIFY(eggs.uiCooldown() > 0.0);

    QTRY_VERIFY_WITH_TIMEOUT(eggs.uiCooldown() == 0.0, 5000);
    QVERIFY(eggs.request(3));
    QVERIFY(eggs.isShown(3));
}

void EasterEggTest::sessionCountersPersistAcrossRounds()
{
    EasterEggManager eggs;
    for (int i = 1; i <= 5; ++i) {
        QCOMPARE(eggs.noteManualPause(1), i);
        QCOMPARE(eggs.noteRetry(1), i);
    }
    QCOMPARE(eggs.pauseCount(1), 5);
    QCOMPARE(eggs.retryCount(1), 5);

    eggs.startRound(1, true);
    QCOMPARE(eggs.pauseCount(1), 5);
    QCOMPARE(eggs.retryCount(1), 5);

    eggs.startRound(2, false);
    QCOMPARE(eggs.pauseCount(2), 0);
    QCOMPARE(eggs.retryCount(2), 0);

    QCOMPARE(eggs.noteManualPause(2), 1);
    QCOMPARE(eggs.pauseCount(1), 5);
}

void EasterEggTest::candidatePriorityPrefersElevenOverTen()
{
    EasterEggRule ten;
    ten.id = 10;
    EasterEggRule eleven;
    eleven.id = 11;
    EasterEggRule twelve;
    twelve.id = 12;

    QCOMPARE(EasterEggManager::selectCandidate({}), -1);
    QCOMPARE(EasterEggManager::selectCandidate({&ten, &eleven}), 11);
    QCOMPARE(EasterEggManager::selectCandidate({&eleven, &ten}), 11);
    QCOMPARE(EasterEggManager::selectCandidate({&ten, &twelve}), 10);
    QCOMPARE(EasterEggManager::selectCandidate({&eleven, &twelve}), 11);
}

QTEST_GUILESS_MAIN(EasterEggTest)
#include "tst_easter.moc"
