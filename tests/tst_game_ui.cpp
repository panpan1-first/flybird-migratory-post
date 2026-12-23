#include <QApplication>
#include <QCheckBox>
#include <QCoreApplication>
#include <QDir>
#include <QFocusEvent>
#include <QLabel>
#include <QPushButton>
#include <QStringList>
#include <QTemporaryDir>
#include <QWidget>
#include <QtTest>

#include "game_test_harness.h"

namespace {

QPushButton *findVisibleButton(Game &game, const QString &text)
{
    const QList<QPushButton *> buttons = game.findChildren<QPushButton *>();
    for (QPushButton *button : buttons) {
        if (button->isVisible() && button->text() == text) {
            return button;
        }
    }
    return nullptr;
}

QPushButton *findLevelButton(Game &game, int levelId)
{
    return game.findChild<QPushButton *>(QStringLiteral("levelButton%1").arg(levelId));
}

QList<QCheckBox *> findVisibleLoadChecks(Game &game)
{
    QList<QCheckBox *> result;
    const QList<QCheckBox *> checks = game.findChildren<QCheckBox *>();
    for (QCheckBox *check : checks) {
        if (check->isVisible() && check->text() == QStringLiteral("装载")) {
            result.append(check);
        }
    }
    return result;
}

void saveScreenshot(QWidget &widget, const QString &name)
{
    const QString directory = qEnvironmentVariable("FLYBIRD_SHOT_DIR");
    if (directory.isEmpty()) {
        return;
    }
    QDir().mkpath(directory);
    widget.grab().save(QDir(directory).filePath(name));
}

} // namespace

class GameUiTest : public QObject
{
    Q_OBJECT

private slots:
    void menuLoadoutRunningPauseRetryFlow();
    void focusOutPausesRunningGame();
    void loadoutRequiresASelection();
    void helpFromMenuAndPauseReturns();
    void allUnlockedLevelsLoadFromMenu();
    void allLevelsRunningPreview();
    void easterEggBubbleAppearsAndExpires();
    void missingRequiredResourceProducesStartupError();
};

void GameUiTest::menuLoadoutRunningPauseRetryFlow()
{
    GameHarness harness;
    Game &game = harness.game();
    game.show();
    QTest::qWait(120);

    QVERIFY(game.state() == GameState::MainMenu);
    saveScreenshot(game, QStringLiteral("01-main-menu.png"));

    QPushButton *startButton = findLevelButton(game, 1);
    QVERIFY(startButton != nullptr);
    QVERIFY(startButton->isEnabled());
    QPushButton *level2Button = findLevelButton(game, 2);
    QPushButton *level3Button = findLevelButton(game, 3);
    QVERIFY(level2Button != nullptr);
    QVERIFY(level3Button != nullptr);
    QVERIFY(!level2Button->isEnabled());
    QVERIFY(!level3Button->isEnabled());
    startButton->click();
    QTest::qWait(80);

    QVERIFY(game.state() == GameState::Loadout);
    saveScreenshot(game, QStringLiteral("02-loadout.png"));

    QPushButton *goButton = findVisibleButton(game, QStringLiteral("出发"));
    QVERIFY(goButton != nullptr);
    QVERIFY(!goButton->isEnabled());

    const QList<QCheckBox *> loadChecks = findVisibleLoadChecks(game);
    QCOMPARE(loadChecks.size(), 3);
    loadChecks.at(0)->setChecked(true);
    loadChecks.at(1)->setChecked(true);
    QVERIFY(goButton->isEnabled());

    goButton->click();
    QTest::qWait(80);
    QVERIFY(game.state() == GameState::Running);
    saveScreenshot(game, QStringLiteral("03-running.png"));

    // The real keyboard focus must be on Game, not on the overlay or viewport.
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(&game));
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Escape);
    QVERIFY(game.state() == GameState::Paused);
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Escape);
    QVERIFY(game.state() == GameState::Running);

    QTest::keyClick(&game, Qt::Key_Escape);
    QVERIFY(game.state() == GameState::Paused);
    saveScreenshot(game, QStringLiteral("04-paused.png"));

    QPushButton *resumeButton = findVisibleButton(game, QStringLiteral("继续游戏"));
    QVERIFY(resumeButton != nullptr);
    resumeButton->click();
    QTest::qWait(80);
    QVERIFY(game.state() == GameState::Running);

    QTest::keyClick(&game, Qt::Key_Escape);
    QVERIFY(game.state() == GameState::Paused);

    QPushButton *retryButton = findVisibleButton(game, QStringLiteral("重试本关"));
    QVERIFY(retryButton != nullptr);
    retryButton->click();
    QTest::qWait(80);
    QVERIFY(game.state() == GameState::Loadout);
    saveScreenshot(game, QStringLiteral("05-loadout-after-retry.png"));

    QPushButton *backButton = findVisibleButton(game, QStringLiteral("返回主菜单"));
    QVERIFY(backButton != nullptr);
    backButton->click();
    QTest::qWait(80);
    QVERIFY(game.state() == GameState::MainMenu);
    saveScreenshot(game, QStringLiteral("06-main-menu-after-return.png"));
}

void GameUiTest::focusOutPausesRunningGame()
{
    GameHarness harness;
    Game &game = harness.game();
    game.show();
    QTest::qWait(120);

    QPushButton *startButton = findLevelButton(game, 1);
    QVERIFY(startButton != nullptr);
    QVERIFY(startButton->isEnabled());
    startButton->click();
    QTest::qWait(80);

    const QList<QCheckBox *> loadChecks = findVisibleLoadChecks(game);
    QCOMPARE(loadChecks.size(), 3);
    loadChecks.at(0)->setChecked(true);

    QPushButton *goButton = findVisibleButton(game, QStringLiteral("出发"));
    QVERIFY(goButton != nullptr);
    goButton->click();
    QTest::qWait(80);
    QVERIFY(game.state() == GameState::Running);

    QFocusEvent focusOut(QEvent::FocusOut, Qt::ActiveWindowFocusReason);
    QCoreApplication::sendEvent(&game, &focusOut);
    QVERIFY(game.state() == GameState::Paused);
}

void GameUiTest::loadoutRequiresASelection()
{
    GameHarness harness;
    Game &game = harness.game();
    game.show();
    QTest::qWait(120);

    QPushButton *startButton = findLevelButton(game, 1);
    QVERIFY(startButton != nullptr);
    QVERIFY(startButton->isEnabled());
    startButton->click();
    QTest::qWait(80);
    QVERIFY(game.state() == GameState::Loadout);

    QPushButton *goButton = findVisibleButton(game, QStringLiteral("出发"));
    QVERIFY(goButton != nullptr);
    QVERIFY(!goButton->isEnabled());

    const QList<QCheckBox *> loadChecks = findVisibleLoadChecks(game);
    QCOMPARE(loadChecks.size(), 3);
    loadChecks.at(0)->setChecked(true);
    QVERIFY(goButton->isEnabled());
    loadChecks.at(0)->setChecked(false);
    QVERIFY(!goButton->isEnabled());
}

void GameUiTest::helpFromMenuAndPauseReturns()
{
    GameHarness harness;
    Game &game = harness.game();
    game.show();
    QTest::qWait(120);

    QPushButton *menuHelp = findVisibleButton(game, QStringLiteral("查看玩法"));
    QVERIFY(menuHelp != nullptr);
    menuHelp->click();
    QTRY_VERIFY_WITH_TIMEOUT(game.state() == GameState::Help, 1000);
    saveScreenshot(game, QStringLiteral("07-help.png"));

    QPushButton *back = findVisibleButton(game, QStringLiteral("返回"));
    QVERIFY(back != nullptr);
    back->click();
    QTRY_VERIFY_WITH_TIMEOUT(game.state() == GameState::MainMenu, 1000);

    QPushButton *levelButton = findLevelButton(game, 1);
    QVERIFY(levelButton != nullptr);
    levelButton->click();
    QTRY_VERIFY_WITH_TIMEOUT(game.state() == GameState::Loadout, 1000);

    const QList<QCheckBox *> loadChecks = findVisibleLoadChecks(game);
    QCOMPARE(loadChecks.size(), 3);
    loadChecks.at(0)->setChecked(true);

    QPushButton *goButton = findVisibleButton(game, QStringLiteral("出发"));
    QVERIFY(goButton != nullptr);
    goButton->click();
    QTRY_VERIFY_WITH_TIMEOUT(game.state() == GameState::Running, 1000);

    QTest::keyClick(&game, Qt::Key_Escape);
    QVERIFY(game.state() == GameState::Paused);

    QPushButton *pauseHelp = findVisibleButton(game, QStringLiteral("查看玩法"));
    QVERIFY(pauseHelp != nullptr);
    pauseHelp->click();
    QTRY_VERIFY_WITH_TIMEOUT(game.state() == GameState::Help, 1000);

    QTest::keyClick(&game, Qt::Key_Escape);
    QTRY_VERIFY_WITH_TIMEOUT(game.state() == GameState::Paused, 1000);
    QVERIFY(findVisibleButton(game, QStringLiteral("继续游戏")) != nullptr);
}

void GameUiTest::allUnlockedLevelsLoadFromMenu()
{
    GameHarness harness(3, std::array<int, 3>{420, 0, 0}, false);
    Game &game = harness.game();
    game.show();
    QTest::qWait(120);

    QPushButton *level1Button = findLevelButton(game, 1);
    QPushButton *level2Button = findLevelButton(game, 2);
    QPushButton *level3Button = findLevelButton(game, 3);
    QVERIFY(level1Button != nullptr);
    QVERIFY(level2Button != nullptr);
    QVERIFY(level3Button != nullptr);
    QVERIFY(level1Button->isEnabled());
    QVERIFY(level2Button->isEnabled());
    QVERIFY(level3Button->isEnabled());
    QVERIFY(level1Button->text().contains(QStringLiteral("最高 420")));

    level2Button->click();
    QTRY_VERIFY_WITH_TIMEOUT(game.state() == GameState::Loadout, 1000);
    saveScreenshot(game, QStringLiteral("08-level2-loadout.png"));

    QPushButton *backButton = findVisibleButton(game, QStringLiteral("返回主菜单"));
    QVERIFY(backButton != nullptr);
    backButton->click();
    QTRY_VERIFY_WITH_TIMEOUT(game.state() == GameState::MainMenu, 1000);

    level3Button->click();
    QTRY_VERIFY_WITH_TIMEOUT(game.state() == GameState::Loadout, 1000);
    saveScreenshot(game, QStringLiteral("09-level3-loadout.png"));
}

void GameUiTest::allLevelsRunningPreview()
{
    GameHarness harness(3, std::array<int, 3>{420, 0, 0}, false);
    Game &game = harness.game();
    game.show();
    QTest::qWait(120);

    for (int levelId = 1; levelId <= 3; ++levelId) {
        QPushButton *levelButton = findLevelButton(game, levelId);
        QVERIFY(levelButton != nullptr);
        QVERIFY(levelButton->isEnabled());
        levelButton->click();
        QTRY_VERIFY_WITH_TIMEOUT(game.state() == GameState::Loadout, 1000);

        const QList<QCheckBox *> checks = findVisibleLoadChecks(game);
        QVERIFY(!checks.isEmpty());
        checks.at(0)->setChecked(true);

        QPushButton *goButton = findVisibleButton(game, QStringLiteral("出发"));
        QVERIFY(goButton != nullptr);
        QVERIFY(goButton->isEnabled());
        goButton->click();
        QTRY_VERIFY_WITH_TIMEOUT(game.state() == GameState::Running, 1000);
        QTest::qWait(350);
        saveScreenshot(game, QStringLiteral("15-level%1-running.png").arg(levelId));

        QTest::keyClick(&game, Qt::Key_Escape);
        QTRY_VERIFY_WITH_TIMEOUT(game.state() == GameState::Paused, 1000);
        QPushButton *backButton = findVisibleButton(game, QStringLiteral("返回主菜单"));
        QVERIFY(backButton != nullptr);
        backButton->click();
        QTRY_VERIFY_WITH_TIMEOUT(game.state() == GameState::MainMenu, 1000);
    }
}

void GameUiTest::easterEggBubbleAppearsAndExpires()
{
    GameHarness harness;
    Game &game = harness.game();
    game.show();
    QTest::qWait(120);

    QPushButton *levelButton = findLevelButton(game, 1);
    QVERIFY(levelButton != nullptr);
    levelButton->click();
    QTRY_VERIFY_WITH_TIMEOUT(game.state() == GameState::Loadout, 1000);

    // Official EG-05: the loadout selection goes from >= 1 back to zero.
    const QList<QCheckBox *> checks = findVisibleLoadChecks(game);
    QCOMPARE(checks.size(), 3);
    checks.at(0)->setChecked(true);
    QTest::qWait(100);
    checks.at(0)->setChecked(false);

    QLabel *bubble = game.findChild<QLabel *>(QStringLiteral("easterBubble"));
    QVERIFY(bubble != nullptr);
    QTRY_VERIFY_WITH_TIMEOUT(bubble->isVisible(), 1500);
    QCOMPARE(bubble->property("eggCode").toString(), QStringLiteral("EG-05"));
    QCOMPARE(bubble->text(), QStringLiteral("信一封不带，你是准备出去兜风？"));
    saveScreenshot(game, QStringLiteral("10-easter-bubble.png"));

    QTRY_VERIFY_WITH_TIMEOUT(!bubble->isVisible(), 3000);
}

void GameUiTest::missingRequiredResourceProducesStartupError()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());
    const QString missing = QStringLiteral(":/assets/tests/definitely_missing.png");

    Game game(nullptr, temporaryDirectory.filePath(QStringLiteral("save.json")),
              QStringList{missing});

    QVERIFY(!game.startupError().isEmpty());
    QVERIFY(game.startupError().contains(QStringLiteral("必要图像资源加载失败")));
    QVERIFY(game.startupError().contains(missing));
    // The main window must not be built when a required image is unavailable.
    QVERIFY(game.findChild<QWidget *>(QStringLiteral("gameOverlay")) == nullptr);
}

QTEST_MAIN(GameUiTest)
#include "tst_game_ui.moc"
