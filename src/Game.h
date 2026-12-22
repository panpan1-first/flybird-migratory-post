#pragma once

#include "core/AudioManager.h"
#include "core/Bird.h"
#include "core/DeliveryTask.h"
#include "core/EasterEggManager.h"
#include "core/GameClock.h"
#include "core/Level.h"
#include "core/LevelRepository.h"
#include "core/ResourceManager.h"
#include "core/SaveData.h"
#include "core/Wind.h"

#include <QGraphicsView>
#include <QHash>
#include <QList>
#include <QPointF>
#include <QSet>
#include <QString>
#include <QVector>

class QCloseEvent;
class QEvent;
class QFocusEvent;
class QGraphicsScene;
class QKeyEvent;
class QPainter;
class QResizeEvent;
class QTimer;

namespace fb {

class BubbleWidget;
class HudWidget;
class Pages;

// 游戏主视图：负责状态机、固定步长更新、碰撞、交付、计分、存档以及自绘世界。
class Game : public QGraphicsView {
    Q_OBJECT
public:
    explicit Game(QWidget *parent = nullptr);
    ~Game() override;

    // 加载资源、关卡和存档；失败时通过 error 返回可读原因。
    bool init(QString *error = nullptr);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void changeEvent(QEvent *event) override;
    void drawBackground(QPainter *painter, const QRectF &rect) override;
    void drawForeground(QPainter *painter, const QRectF &rect) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void onTick();
    void onLevelSelected(int index);
    void onHelpRequested();
    void onHelpBackRequested();
    void onSoundToggled(bool enabled);
    void onQuitRequested();
    void onLoadoutBackRequested();
    void onLoadoutStartRequested();
    void onLoadoutSelectionChanged(int count);
    void onPauseResumeRequested();
    void onPauseRetryRequested();
    void onPauseHomeRequested();
    void onFailureRetryRequested();
    void onFailureHomeRequested();
    void onSuccessNextRequested();
    void onSuccessRetryRequested();
    void onSuccessHomeRequested();
    void onHudLetterClicked(const QString &id);
    void onHudPickupClicked();

private:
    // 页面与状态流转
    void showHome();
    void showHelp();
    void beginLevel(int index, bool retry);
    void enterRunning();
    void enterPause(bool manual);
    void resumeRunning();
    void doRetry();
    void finishSuccess();
    void finishFailure();
    void openSupplementLoadout();
    void applyHomeData();
    void updateOverlayGeometry();
    void updateCamera();
    void updateHud();
    bool saveNow();
    void handleSaveFailure();
    void clearKeys();

    // 每一步固定更新
    void step(qreal dt);
    void stepBird(qreal dt, Level &level);
    void stepLetters(qreal dt, Level &level);
    void stepWindSources(Level &level);
    void releaseWind();
    void launchLetter();
    void moveLetterToRecovery(Letter &letter, Level &level, const StaticObstacle *obstacle);
    void clearWrongInsideFor(const QString &letterId);
    void tryAutoPickup(Letter &letter);
    bool deliverLetter(Letter &letter, Mailbox &mailbox);
    void handleWrongMailbox(const Letter &letter, Mailbox &mailbox, bool insideNow);

    // 彩蛋与提示
    void tryRunningEgg(EggId id, const QString &text);
    void tryPageEgg(EggId id, const QString &text);
    void setNotice(const QString &text, int durationMs = 2000);
    QString currentNotice() const;
    void resetStandTimer();
    void pruneWindow(QVector<qreal> &times, qreal window) const;
    QString hintText() const;

    QGraphicsScene *m_scene = nullptr;
    QTimer *m_tick = nullptr;
    HudWidget *m_hud = nullptr;
    Pages *m_pages = nullptr;
    BubbleWidget *m_runningBubble = nullptr;
    AudioManager *m_audio = nullptr;

    ResourceManager m_resources;
    QList<Level> m_levels;
    SaveStore m_store;
    SaveLoadResult m_saveLoad;
    SaveData m_save;
    GameClock m_clock;
    qreal m_accumulator = 0.0;
    bool m_initialized = false;
    bool m_geometryGuard = false;

    GameState m_state = GameState::Home;
    int m_levelIndex = 0;
    bool m_supplement = false;

    Bird m_bird;
    DeliveryTask m_task;
    WindField m_tempField;
    bool m_hasStoredWind = false;
    EasterEggManager m_eggs;

    qreal m_runTime = 0.0;
    qreal m_flapCooldown = 0.0;
    qreal m_launchCooldown = 0.0;
    qreal m_flapVisual = 0.0;
    bool m_leftDown = false;
    bool m_rightDown = false;
    bool m_spaceDown = false;
    QSet<QString> m_contactObstacles;
    QVector<bool> m_windInside;

    QSet<QString> m_wrongInside;
    QSet<QString> m_wrongFirstSeen;
    QHash<QString, int> m_wrongVisits;
    QSet<QString> m_awaitingRecover;
    QHash<QString, int> m_recoverCycles;

    qreal m_oppositeHold = 0.0;
    bool m_oppositeTriggered = false;
    qreal m_spaceHeld = 0.0;
    bool m_spaceTriggered = false;
    qreal m_standTime = 0.0;
    bool m_standTriggered = false;
    qreal m_edgeHold = 0.0;
    bool m_edgeTriggered = false;

    qreal m_officeOutsideTime = 0.0;
    int m_officeReentries = 0;
    bool m_wasInOffice = true;
    qreal m_allDeliveredTime = 0.0;
    bool m_allDeliveredEggTried = false;
    bool m_lowTimeWarned = false;
    int m_collisions = 0;

    QVector<qreal> m_emptyQTimes;
    QVector<qreal> m_emptyETimes;
    QVector<qreal> m_bagFullTimes;
    QVector<qreal> m_contactTimes;

    QString m_notice;
    qint64 m_noticeUntilMs = 0;
    QString m_pendingHomeNotice;
    qint64 m_recoveryArrowUntilMs = 0;
    QPointF m_recoveryArrowTarget;

    bool m_settingLoadout = false;
    int m_lastLoadoutCount = 0;
};

} // namespace fb
