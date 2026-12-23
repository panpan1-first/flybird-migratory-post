#ifndef GAME_H
#define GAME_H

#include <QGraphicsView>
#include <QHash>
#include <QPointF>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

#include <memory>
#include <optional>

#include "EasterEggManager.h"
#include "GameClock.h"
#include "GameState.h"
#include "SaveData.h"
#include "ScoreCounter.h"
#include "presentation/AudioManager.h"
#include "presentation/ResourceManager.h"
#include "storage/JsonFileStorage.h"

class Bird;
class DeliveryTask;
class GameUi;
class Level;
class Letter;
class Mailbox;
class StaticObstacle;
class WindField;
class QFocusEvent;
class QCloseEvent;
class QKeyEvent;
class QResizeEvent;
class QTimer;
class QGraphicsScene;

class Game : public QGraphicsView
{
    Q_OBJECT

public:
    explicit Game(QWidget *parent = nullptr,
                  const QString &savePath = QString(),
                  const QStringList &additionalResourcePaths = QStringList());
    ~Game() override;

    GameState state() const;
    QString startupError() const;

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private slots:
    void gameLoop();
    void onLevelSelected(int levelId);
    void onLoadoutSubmitted(const QStringList &ids);
    void onLoadoutCancelled();
    void onLoadoutSelectionChanged(int count);
    void onLetterSelected(const QString &id);
    void onPickupRequested();
    void onNextLevelRequested();
    void onResume();
    void onRetry();
    void onMainMenu();
    void onQuit();
    void onHelpRequested();
    void onHelpClosed();
    void onSoundToggleRequested();

private:
    void enterMainMenu();
    bool startLevel(int levelId, bool isRetry = false);
    void enterLoadout();
    void startFlying();
    void togglePause(bool manual);
    void showPausePage();
    void requestDrop();
    void requestSelectLetter(const QString &id);
    void requestReleaseWind();
    void applyWindForces(qreal dt);
    void updateWindTimers(qreal dt);
    void processWind(qreal dt);
    void restartGame();
    void settle(bool success, const QString &reason);
    void updateRunning(qreal dt);
    bool resolveCollisions();
    void processLetters();
    void processRecovery();
    void processPostOffice();
    void updateEggTimers(qreal dt);
    void updateCamera();
    void syncUi();
    void preloadResources();
    void preloadAudio();
    void clearInput();
    void updateHorizontalInput();
    bool hasPendingLetters() const;

    bool tryEgg(int eggId, const QString &customLine = QString());
    void resetEggState();
    QRectF letterRect(const Letter *letter) const;
    bool mailboxTouchesLetter(const Mailbox *mailbox, const Letter *letter) const;
    void handleWrongMailbox(const Letter *letter, const Mailbox *mailbox, bool insideNow);
    void clearWrongInsideFor(const QString &letterId);
    void moveLetterToRecovery(Letter *letter, const StaticObstacle *obstacle);
    void tryAutoPickup(Letter *letter);
    std::optional<QPointF> nearestRecoveryPoint(const QPointF &from) const;

    QGraphicsScene *m_scene = nullptr;
    ResourceManager m_resources;
    AudioManager m_audio;
    std::unique_ptr<GameUi> m_ui;
    JsonFileStorage m_storage;
    SaveData m_saveData;

    std::unique_ptr<Level> m_level;
    std::unique_ptr<DeliveryTask> m_task;
    std::unique_ptr<Bird> m_bird;
    std::unique_ptr<WindField> m_tempWindField;
    GameClock m_clock;
    ScoreCounter m_score;
    EasterEggManager m_eggs;

    QTimer *m_timer = nullptr;
    QSet<QString> m_contacting;

    GameState m_state = GameState::MainMenu;
    GameState m_stateBeforeHelp = GameState::MainMenu;
    QString m_startupMessage;
    int m_currentLevel = 1;
    qreal m_accumulator = 0.0;
    bool m_keyA = false;
    bool m_keyD = false;
    bool m_birdWasInPostOffice = false;
    bool m_settled = false;

    qreal m_runTime = 0.0;
    qreal m_launchCooldown = 0.0;
    qreal m_officeOutsideTime = 0.0;
    qreal m_allDeliveredTime = 0.0;
    qreal m_standTime = 0.0;
    qreal m_oppositeHold = 0.0;
    qreal m_spaceHold = 0.0;
    qreal m_edgeHold = 0.0;
    QVector<qreal> m_emptyQTimes;
    QVector<qreal> m_emptyETimes;
    QVector<qreal> m_bagFullTimes;
    QVector<qreal> m_contactTimes;
    QSet<QString> m_windInside;
    QSet<QString> m_wrongInside;
    QSet<QString> m_wrongFirstSeen;
    QSet<QString> m_awaitingRecover;
    QHash<QString, int> m_wrongVisits;
    QHash<QString, int> m_recoverCycles;
    int m_officeReentries = 0;
    int m_collisions = 0;
    int m_loadoutSelectionCount = 0;
    bool m_lowTimeWarned = false;
    bool m_allDeliveredEggTried = false;
    bool m_standTriggered = false;
    bool m_oppositeTriggered = false;
    bool m_spaceDown = false;
    bool m_spaceTriggered = false;
    bool m_edgeTriggered = false;
    bool m_pickupAvailable = false;
    bool m_pauseTeaVisible = false;
    qint64 m_recoveryArrowUntilMs = 0;
    QPointF m_recoveryArrowPoint;
    QStringList m_additionalResourcePaths;
    QString m_startupError;
};

#endif // GAME_H
