#include "Game.h"

#include "LevelRepository.h"
#include "presentation/GameUi.h"

#include "domain/Bird.h"
#include "domain/DeliveryTask.h"
#include "domain/GameConstants.h"
#include "domain/Letter.h"
#include "domain/Level.h"
#include "domain/Mailbox.h"
#include "domain/StaticObstacle.h"
#include "domain/WindField.h"
#include "domain/WindSource.h"

#include <QColor>
#include <QDateTime>
#include <QDebug>
#include <QCloseEvent>
#include <QFocusEvent>
#include <QFont>
#include <QFrame>
#include <QGraphicsScene>
#include <QIcon>
#include <QKeyEvent>
#include <QLineF>
#include <QPainter>
#include <QResizeEvent>
#include <QTimer>
#include <QTransform>
#include <QtMath>

#include <utility>

namespace
{
constexpr qreal kLetterHalfWidth = GameConstants::LetterCollisionWidth / 2.0;
constexpr qreal kLetterHalfHeight = GameConstants::LetterCollisionHeight / 2.0;
constexpr qreal kBirdHalfWidth = GameConstants::BirdCollisionWidth / 2.0;
constexpr qreal kBirdHalfHeight = GameConstants::BirdCollisionHeight / 2.0;
}

Game::Game(QWidget *parent,
           const QString &savePath,
           const QStringList &additionalResourcePaths)
    : QGraphicsView(parent)
    , m_storage(savePath)
    , m_additionalResourcePaths(additionalResourcePaths)
{
    setWindowTitle(QStringLiteral("候鸟邮局"));
    setMinimumSize(960, 540);
    resize(1280, 720);

    QFont uiFont;
    uiFont.setFamilies({QStringLiteral("Microsoft YaHei UI"),
                        QStringLiteral("Microsoft YaHei"),
                        QStringLiteral("SimSun"),
                        QStringLiteral("Noto Sans CJK SC")});
    uiFont.setPointSize(10);
    setFont(uiFont);
    viewport()->setFont(uiFont);

    setFocusPolicy(Qt::StrongFocus);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setFrameShape(QFrame::NoFrame);
    setDragMode(QGraphicsView::NoDrag);
    setBackgroundBrush(QColor(QStringLiteral("#d8e8f1")));
    setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    setViewportUpdateMode(QGraphicsView::SmartViewportUpdate);
    setTransformationAnchor(QGraphicsView::AnchorViewCenter);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);

    preloadResources();
    // SRS V1.1 NFR-04: a missing required image is a readable startup error,
    // not a silently downgraded/failed session. main() displays this and exits.
    if (!m_resources.missingKeys().isEmpty()) {
        m_startupError = QStringLiteral("必要图像资源加载失败，游戏无法启动：\n%1")
                             .arg(m_resources.missingKeys().join(QStringLiteral("\n")));
        return;
    }
    setWindowIcon(QIcon(m_resources.pixmap(QStringLiteral(":/assets/bird/bird_idle.png"))));

    const SaveResult saveResult = m_saveData.load(&m_storage);
    if (saveResult == SaveResult::Corrupt
        || saveResult == SaveResult::Incompatible
        || saveResult == SaveResult::ReadWriteError) {
        m_startupMessage = QStringLiteral("记录无法读取，本次使用默认进度");
    }
    m_audio.setEnabled(m_saveData.isSoundEnabled());
    preloadAudio();
    m_score.setBestScores(m_saveData.bestScores());

    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(0.0, 0.0, GameConstants::WorldWidth, GameConstants::WorldHeight);
    setScene(m_scene);

    m_ui = std::make_unique<GameUi>(this, &m_resources, &m_audio);
    m_ui->bind(m_scene);
    m_ui->setSoundEnabled(m_audio.isEnabled());

    {
        QString error;
        const auto levels = LevelRepository().loadAll(&error);
        QStringList names;
        for (const auto &level : levels) {
            if (level != nullptr) {
                names.append(level->name());
            }
        }
        if (!names.isEmpty()) {
            m_ui->setLevelNames(names);
        }
    }

    connect(m_ui.get(), &GameUi::levelSelected, this, &Game::onLevelSelected);
    connect(m_ui.get(), &GameUi::quitRequested, this, &Game::onQuit);
    connect(m_ui.get(), &GameUi::loadoutSubmitted, this, &Game::onLoadoutSubmitted);
    connect(m_ui.get(), &GameUi::loadoutCancelled, this, &Game::onLoadoutCancelled);
    connect(m_ui.get(), &GameUi::loadoutSelectionChanged, this, &Game::onLoadoutSelectionChanged);
    connect(m_ui.get(), &GameUi::letterSelected, this, &Game::onLetterSelected);
    connect(m_ui.get(), &GameUi::pickupRequested, this, &Game::onPickupRequested);
    connect(m_ui.get(), &GameUi::nextLevelRequested, this, &Game::onNextLevelRequested);
    connect(m_ui.get(), &GameUi::resumeRequested, this, &Game::onResume);
    connect(m_ui.get(), &GameUi::retryRequested, this, &Game::onRetry);
    connect(m_ui.get(), &GameUi::mainMenuRequested, this, &Game::onMainMenu);
    connect(m_ui.get(), &GameUi::helpRequested, this, &Game::onHelpRequested);
    connect(m_ui.get(), &GameUi::helpClosed, this, &Game::onHelpClosed);
    connect(m_ui.get(), &GameUi::soundToggleRequested, this, &Game::onSoundToggleRequested);

    m_timer = new QTimer(this);
    m_timer->setTimerType(Qt::PreciseTimer);
    connect(m_timer, &QTimer::timeout, this, &Game::gameLoop);

    enterMainMenu();
    if (!m_startupMessage.isEmpty() && m_ui != nullptr) {
        m_ui->showError(m_startupMessage);
        m_startupMessage.clear();
    }
    m_timer->start(GameConstants::FrameIntervalMs);
}

Game::~Game()
{
    if (m_timer != nullptr) {
        m_timer->stop();
    }
    if (m_ui != nullptr) {
        m_ui->clearWorld();
        m_ui.reset();
    }
}

GameState Game::state() const
{
    return m_state;
}

QString Game::startupError() const
{
    return m_startupError;
}

void Game::preloadResources()
{
    const QStringList paths = {
        QStringLiteral(":/assets/bird/bird_idle.png"),
        QStringLiteral(":/assets/bird/bird_flap_up.png"),
        QStringLiteral(":/assets/bird/bird_flap_down.png"),
        QStringLiteral(":/assets/bird/bird_glide.png"),
        QStringLiteral(":/assets/bird/bird_wind_glow.png"),
        QStringLiteral(":/assets/common/missing_placeholder.png"),
        QStringLiteral(":/assets/letter/letter_a.png"),
        QStringLiteral(":/assets/letter/letter_b.png"),
        QStringLiteral(":/assets/letter/letter_c.png"),
        QStringLiteral(":/assets/level/bg_level_1.png"),
        QStringLiteral(":/assets/level/bg_level_2.png"),
        QStringLiteral(":/assets/level/bg_level_3.png"),
        QStringLiteral(":/assets/level/obstacle_hard_tile.png"),
        QStringLiteral(":/assets/level/obstacle_safe_top.png"),
        QStringLiteral(":/assets/level/post_office_zone.png"),
        QStringLiteral(":/assets/level/recovery_point.png"),
        QStringLiteral(":/assets/mailbox/mailbox_a_empty.png"),
        QStringLiteral(":/assets/mailbox/mailbox_a_received.png"),
        QStringLiteral(":/assets/mailbox/mailbox_b_empty.png"),
        QStringLiteral(":/assets/mailbox/mailbox_b_received.png"),
        QStringLiteral(":/assets/mailbox/mailbox_c_empty.png"),
        QStringLiteral(":/assets/mailbox/mailbox_c_received.png"),
        QStringLiteral(":/assets/ui/bubble_bg.png"),
        QStringLiteral(":/assets/ui/icon_sound_off.png"),
        QStringLiteral(":/assets/ui/icon_sound_on.png"),
        QStringLiteral(":/assets/ui/icon_wind_empty.png"),
        QStringLiteral(":/assets/ui/icon_wind_stored.png"),
        QStringLiteral(":/assets/wind/wind_field_fixed.png"),
        QStringLiteral(":/assets/wind/wind_field_temp.png"),
        QStringLiteral(":/assets/wind/wind_source_available.png"),
        QStringLiteral(":/assets/wind/wind_source_cooldown.png"),
    };

    QStringList allPaths = paths;
    allPaths.append(m_additionalResourcePaths);
    m_resources.preload(allPaths);
    if (!m_resources.missingKeys().isEmpty()) {
        qWarning() << "FlyBird missing resources:" << m_resources.missingKeys();
    }
}

void Game::preloadAudio()
{
    const QStringList names = {
        QStringLiteral("flap"),
        QStringLiteral("letter_launch"),
        QStringLiteral("letter_land"),
        QStringLiteral("letter_recover"),
        QStringLiteral("mailbox_deliver"),
        QStringLiteral("collision_penalty"),
        QStringLiteral("wind_collect"),
        QStringLiteral("wind_release"),
        QStringLiteral("ui_click"),
        QStringLiteral("level_success"),
        QStringLiteral("level_fail"),
        QStringLiteral("easter_egg_chime"),
    };

    m_audio.preload(names);
    if (!m_audio.missingNames().isEmpty()) {
        qWarning() << "FlyBird missing audio resources:" << m_audio.missingNames();
    }
}

void Game::resetEggState()
{
    m_runTime = 0.0;
    m_launchCooldown = 0.0;
    m_officeOutsideTime = 0.0;
    m_allDeliveredTime = 0.0;
    m_standTime = 0.0;
    m_oppositeHold = 0.0;
    m_spaceHold = 0.0;
    m_edgeHold = 0.0;
    m_emptyQTimes.clear();
    m_emptyETimes.clear();
    m_bagFullTimes.clear();
    m_contactTimes.clear();
    m_windInside.clear();
    m_wrongInside.clear();
    m_wrongFirstSeen.clear();
    m_awaitingRecover.clear();
    m_wrongVisits.clear();
    m_recoverCycles.clear();
    m_officeReentries = 0;
    m_collisions = 0;
    m_loadoutSelectionCount = 0;
    m_lowTimeWarned = false;
    m_allDeliveredEggTried = false;
    m_standTriggered = false;
    m_oppositeTriggered = false;
    m_spaceDown = false;
    m_spaceTriggered = false;
    m_edgeTriggered = false;
    m_pickupAvailable = false;
    m_pauseTeaVisible = false;
    m_recoveryArrowUntilMs = 0;
    m_recoveryArrowPoint = QPointF();
}

void Game::enterMainMenu()
{
    clearInput();
    m_clock.reset();
    m_accumulator = 0.0;
    m_contacting.clear();
    m_settled = false;
    m_birdWasInPostOffice = false;
    m_pauseTeaVisible = false;
    m_pickupAvailable = false;
    m_state = GameState::MainMenu;

    if (m_ui != nullptr) {
        m_ui->clearWorld();
        m_ui->clearOverlays();
    }

    m_level.reset();
    m_task.reset();
    m_bird.reset();
    m_tempWindField.reset();
    m_score.resetCurrent();
    resetEggState();

    resetTransform();
    if (m_scene != nullptr) {
        m_scene->setSceneRect(0.0, 0.0, GameConstants::WorldWidth, GameConstants::WorldHeight);
    }

    if (m_ui != nullptr) {
        m_ui->showMainMenu(m_saveData.unlockedLevel(), m_saveData.bestScores());
    }
    setFocus();
}

bool Game::startLevel(int levelId, bool isRetry)
{
    if (levelId < 1 || levelId > 3) {
        if (m_ui != nullptr) {
            m_ui->showHint(QStringLiteral("关卡编号无效。"));
        }
        return false;
    }
    if (levelId > m_saveData.unlockedLevel()) {
        if (m_ui != nullptr) {
            if (m_state == GameState::MainMenu) {
                m_ui->showMainMenu(m_saveData.unlockedLevel(), m_saveData.bestScores());
                m_ui->showError(QStringLiteral("第 %1 关尚未解锁，请先完成前一关。").arg(levelId));
            } else {
                m_ui->showHint(QStringLiteral("第 %1 关尚未解锁。").arg(levelId));
            }
        }
        return false;
    }

    LevelRepository repository;
    QString error;
    std::unique_ptr<Level> newLevel = repository.load(levelId, &error);
    if (newLevel == nullptr) {
        if (m_ui != nullptr) {
            if (m_state == GameState::MainMenu) {
                m_ui->showMainMenu(m_saveData.unlockedLevel(), m_saveData.bestScores());
                m_ui->showError(error);
            } else {
                m_ui->showHint(error);
            }
        }
        return false;
    }

    clearInput();
    m_clock.reset();
    m_accumulator = 0.0;
    m_contacting.clear();
    m_score.resetCurrent();
    m_settled = false;
    resetEggState();

    if (m_ui != nullptr) {
        m_ui->clearWorld();
        m_ui->clearOverlays();
    }

    m_level = std::move(newLevel);
    m_task = std::make_unique<DeliveryTask>(levelId);
    m_bird = std::make_unique<Bird>(m_level->birdStart());
    m_tempWindField.reset();
    m_currentLevel = levelId;
    m_birdWasInPostOffice = m_level->isPostOffice(m_bird->position());
    m_eggs.startRound(levelId, isRetry);

    if (m_scene != nullptr) {
        m_scene->setSceneRect(0.0, 0.0, m_level->worldWidth(), m_level->worldHeight());
    }

    if (m_ui != nullptr) {
        m_ui->syncWorld(m_level.get(), m_task.get(), m_bird.get(), m_tempWindField.get());
    }

    enterLoadout();

    if (isRetry && m_eggs.retryCount(levelId) >= 3) {
        tryEgg(16);
    }
    return true;
}

void Game::enterLoadout()
{
    if (m_level == nullptr || m_task == nullptr || m_bird == nullptr) {
        return;
    }

    m_clock.pause();
    m_accumulator = 0.0;
    clearInput();
    m_state = GameState::Loadout;
    m_birdWasInPostOffice = m_level->isPostOffice(m_bird->position());
    m_loadoutSelectionCount = 0;
    m_pickupAvailable = false;
    m_standTime = 0.0;
    m_standTriggered = false;

    if (m_ui != nullptr) {
        m_ui->hideBubble();
        m_ui->syncWorld(m_level.get(), m_task.get(), m_bird.get(), m_tempWindField.get());
        m_ui->showLoadout(m_level.get(), m_task.get());
    }
    updateCamera();
    setFocus();
}

void Game::startFlying()
{
    if (m_state != GameState::Loadout || m_task == nullptr || m_bird == nullptr) {
        return;
    }

    if (!m_task->started()) {
        if (m_task->carriedCount() == 0) {
            if (m_ui != nullptr) {
                m_ui->showHint(QStringLiteral("请至少装载一封信再出发。"));
            }
            return;
        }
        m_task->startRound();
        m_clock.start();
    } else {
        m_clock.resume();
    }

    m_bird->applyLoad(m_task->carriedCount());
    m_birdWasInPostOffice = m_level->isPostOffice(m_bird->position());
    m_state = GameState::Running;
    m_accumulator = 0.0;
    m_standTime = 0.0;
    m_standTriggered = false;
    clearInput();
    if (m_ui != nullptr) {
        m_ui->hideBubble();
    }
    syncUi();
    setFocus();
}

void Game::togglePause(bool manual)
{
    if (m_state == GameState::Running) {
        m_clock.pause();
        m_accumulator = 0.0;
        clearInput();
        m_pickupAvailable = false;
        m_state = GameState::Paused;
        m_pauseTeaVisible = false;
        if (m_ui != nullptr) {
            m_ui->hideBubble();
        }
        int pauseCount = m_eggs.pauseCount(m_currentLevel);
        if (manual) {
            pauseCount = m_eggs.noteManualPause(m_currentLevel);
        }
        showPausePage();
        if (manual && pauseCount >= 3) {
            if (tryEgg(15)) {
                m_pauseTeaVisible = true;
                if (m_ui != nullptr) {
                    m_ui->setPauseTeaVisible(true);
                }
            }
        }
        return;
    }

    if (m_state == GameState::Paused) {
        m_state = GameState::Running;
        m_accumulator = 0.0;
        m_pauseTeaVisible = false;
        m_clock.resume();
        if (m_ui != nullptr) {
            m_ui->hideBubble();
        }
        syncUi();
        setFocus();
    }
}

void Game::showPausePage()
{
    if (m_ui == nullptr) {
        return;
    }
    m_ui->showPause();
    m_ui->setPauseCount(m_eggs.pauseCount(m_currentLevel));
    m_ui->setPauseTeaVisible(m_pauseTeaVisible);
    m_ui->setPickupAvailable(false);
    m_ui->setArrowTarget(QPointF(), false, false);
}

void Game::requestDrop()
{
    if (m_state != GameState::Running || m_task == nullptr || m_bird == nullptr) {
        return;
    }

    if (m_task->currentLetter() == nullptr) {
        if (m_ui != nullptr) {
            m_ui->showHint(QStringLiteral("没有可投递的信件"));
        }
        // 简化后的 EG-01：8 个运行秒内空手按 Q 两次即可触发。
        const qreal windowStart = m_runTime - 8.0;
        while (!m_emptyQTimes.isEmpty() && m_emptyQTimes.first() < windowStart) {
            m_emptyQTimes.removeFirst();
        }
        m_emptyQTimes.append(m_runTime);
        if (m_emptyQTimes.size() >= 2) {
            m_emptyQTimes.clear();
            tryEgg(1);
        }
        return;
    }

    if (m_launchCooldown > 0.0) {
        return;
    }

    const qreal direction = static_cast<qreal>(m_bird->direction());
    const QPointF origin = m_bird->position()
        + QPointF(direction * (GameConstants::BirdDisplayWidth / 2.0 + 2.0), -4.0);
    const QPointF velocity(m_bird->velocity().x() + direction * GameConstants::LetterLaunchBoost,
                           GameConstants::LetterLaunchVelocityY);

    Letter *launched = m_task->launchCurrent(origin, velocity);
    if (launched == nullptr) {
        if (m_ui != nullptr) {
            m_ui->showHint(QStringLiteral("没有可投递的信件"));
        }
        return;
    }

    m_bird->applyLoad(m_task->carriedCount());
    m_launchCooldown = 0.25;
    m_awaitingRecover.insert(launched->id());
    clearWrongInsideFor(launched->id());
    m_standTime = 0.0;
    m_standTriggered = false;
    m_audio.play(QStringLiteral("letter_launch"));
    syncUi();
}

void Game::requestSelectLetter(const QString &id)
{
    if (m_state != GameState::Running || m_task == nullptr) {
        return;
    }

    if (!m_task->selectLetter(id)) {
        if (m_ui != nullptr) {
            m_ui->showHint(QStringLiteral("只能选择携带中的信件。"));
        }
        return;
    }
    m_standTime = 0.0;
    m_standTriggered = false;
    syncUi();
}

bool Game::hasPendingLetters() const
{
    if (m_task == nullptr) {
        return false;
    }
    for (const auto &letter : m_task->letters()) {
        if (letter->state() == LetterState::PendingPickup) {
            return true;
        }
    }
    return false;
}

void Game::requestReleaseWind()
{
    if (m_state != GameState::Running || m_bird == nullptr) {
        return;
    }
    if (!m_bird->hasStoredWind()) {
        if (m_ui != nullptr) {
            m_ui->showHint(QStringLiteral("没有可释放的风力"));
        }
        // 简化后的 EG-02：8 个运行秒内无风按 E 两次即可触发。
        const qreal windowStart = m_runTime - 8.0;
        while (!m_emptyETimes.isEmpty() && m_emptyETimes.first() < windowStart) {
            m_emptyETimes.removeFirst();
        }
        m_emptyETimes.append(m_runTime);
        if (m_emptyETimes.size() >= 2) {
            m_emptyETimes.clear();
            tryEgg(2);
        }
        return;
    }
    if (m_tempWindField != nullptr && !m_tempWindField->isExpired()) {
        tryEgg(3);
        return;
    }

    const QPointF center = m_bird->position()
        + QPointF(0.0, GameConstants::TemporaryWindFieldOffsetY);
    const QRectF range(center.x() - GameConstants::WindFieldWidth / 2.0,
                       center.y() - GameConstants::WindFieldHeight / 2.0,
                       GameConstants::WindFieldWidth,
                       GameConstants::WindFieldHeight);
    auto field = std::make_unique<WindField>(
        range, true, GameConstants::TemporaryWindFieldLifeSeconds);

    if (!m_bird->consumeWind()) {
        return;
    }
    m_tempWindField = std::move(field);
    m_standTime = 0.0;
    m_standTriggered = false;
    m_audio.play(QStringLiteral("wind_release"));
    syncUi();
}

bool Game::tryEgg(int eggId, const QString &customLine)
{
    if (m_ui == nullptr) {
        return false;
    }
    if (!m_eggs.request(eggId)) {
        return false;
    }
    const EasterEggRule *rule = m_eggs.catalog().rule(eggId);
    if (rule == nullptr) {
        return false;
    }
    QString line = customLine.isEmpty() ? rule->line : customLine;
    m_ui->showFeedback(rule->code, line);
    m_audio.play(rule->audioId.isEmpty() ? QStringLiteral("easter_egg_chime")
                                         : rule->audioId);
    return true;
}

QRectF Game::letterRect(const Letter *letter) const
{
    const QPointF position = letter->position();
    return QRectF(position.x() - kLetterHalfWidth,
                  position.y() - kLetterHalfHeight,
                  GameConstants::LetterCollisionWidth,
                  GameConstants::LetterCollisionHeight);
}

bool Game::mailboxTouchesLetter(const Mailbox *mailbox, const Letter *letter) const
{
    if (mailbox == nullptr || letter == nullptr) {
        return false;
    }
    const QRectF deliveryArea = mailbox->receiveArea().adjusted(
        -GameConstants::MailboxDeliveryMarginX,
        -GameConstants::MailboxDeliveryMarginTop,
        GameConstants::MailboxDeliveryMarginX,
        GameConstants::MailboxDeliveryMarginBottom);
    const QRectF expanded = deliveryArea.adjusted(
        -kLetterHalfWidth, -kLetterHalfHeight, kLetterHalfWidth, kLetterHalfHeight);
    // 判定区边缘恰好接触也算“接触/重叠”。
    const QRectF closedExpanded = expanded.adjusted(-1e-6, -1e-6, 1e-6, 1e-6);
    return closedExpanded.intersects(letterRect(letter));
}

void Game::clearWrongInsideFor(const QString &letterId)
{
    const QString prefix = letterId + QLatin1Char('|');
    auto it = m_wrongInside.begin();
    while (it != m_wrongInside.end()) {
        if (it->startsWith(prefix)) {
            it = m_wrongInside.erase(it);
        } else {
            ++it;
        }
    }
}

void Game::handleWrongMailbox(const Letter *letter, const Mailbox *mailbox, bool insideNow)
{
    if (letter == nullptr || mailbox == nullptr) {
        return;
    }
    const QString key = letter->id() + QLatin1Char('|') + mailbox->address();
    if (!insideNow) {
        m_wrongInside.remove(key);
        return;
    }
    if (m_wrongInside.contains(key)) {
        return;
    }
    m_wrongInside.insert(key);
    if (m_ui != nullptr) {
        m_ui->showHint(QStringLiteral("不匹配，请投到对应邮箱"));
    }
    const int visits = ++m_wrongVisits[key];
    // 简化后的 EG-11：同一封信第二次进入同一个错误邮箱即触发。
    if (visits >= 2) {
        tryEgg(11);
    } else if (!m_wrongFirstSeen.contains(letter->id())) {
        m_wrongFirstSeen.insert(letter->id());
        const EasterEggRule *rule = m_eggs.catalog().rule(10);
        QString line = rule != nullptr ? rule->line : QString();
        line.replace(QStringLiteral("%1"), letter->id());
        tryEgg(10, line);
    }
}

std::optional<QPointF> Game::nearestRecoveryPoint(const QPointF &from) const
{
    if (m_level == nullptr) {
        return std::nullopt;
    }
    std::optional<QPointF> best;
    qreal bestDistance = 0.0;
    const auto &points = m_level->recoveryPoints();
    for (auto it = points.constBegin(); it != points.constEnd(); ++it) {
        const QPointF point = it.value();
        const qreal distance = QLineF(from, point).length();
        if (!best.has_value() || distance < bestDistance) {
            best = point;
            bestDistance = distance;
        }
    }
    return best;
}

void Game::moveLetterToRecovery(Letter *letter, const StaticObstacle *obstacle)
{
    if (m_level == nullptr || letter == nullptr) {
        return;
    }
    std::optional<QPointF> recoveryPoint;
    if (obstacle != nullptr && !obstacle->recoveryPointId().isEmpty()) {
        recoveryPoint = m_level->recoveryPoint(obstacle->recoveryPointId());
    }
    const QPointF from = obstacle != nullptr ? obstacle->bounds().center() : letter->position();
    if (!recoveryPoint.has_value()) {
        recoveryPoint = nearestRecoveryPoint(from);
    }

    if (!recoveryPoint.has_value()) {
        return;
    }

    const QPointF parking(recoveryPoint->x(),
                          recoveryPoint->y() - kLetterHalfHeight);
    if (letter->state() == LetterState::InFlight) {
        letter->land(parking);
    } else {
        letter->relocate(parking);
    }
    m_recoveryArrowPoint = QPointF(recoveryPoint->x(), recoveryPoint->y());
    m_recoveryArrowUntilMs = QDateTime::currentMSecsSinceEpoch() + 3000;
    m_audio.play(QStringLiteral("letter_land"));
    if (m_ui != nullptr) {
        m_ui->showHint(QStringLiteral("信件已移至回收台"));
    }
}

void Game::tryAutoPickup(Letter *letter)
{
    if (m_task == nullptr || m_bird == nullptr || letter == nullptr) {
        return;
    }
    if (letter->state() != LetterState::Landed) {
        return;
    }
    if (m_task->carriedCount() >= GameConstants::MaxLetters) {
        return;
    }
    if (!letter->canRecover(m_bird->position())) {
        return;
    }
    if (!m_task->recoverLetter(letter->id())) {
        return;
    }

    m_bird->applyLoad(m_task->carriedCount());
    m_audio.play(QStringLiteral("letter_recover"));
    clearWrongInsideFor(letter->id());
    m_standTime = 0.0;
    m_standTriggered = false;
    if (m_awaitingRecover.remove(letter->id())) {
        // 简化后的 EG-12：同一封信完成两次“投出→落地→拾回”即触发。
        const int cycles = ++m_recoverCycles[letter->id()];
        if (cycles >= 2) {
            tryEgg(12);
        }
    }
}

void Game::restartGame()
{
    if (m_currentLevel < 1 || m_currentLevel > GameConstants::LevelCount) {
        return;
    }
    m_eggs.noteRetry(m_currentLevel);
    startLevel(m_currentLevel, true);
}

void Game::settle(bool success, const QString &reason)
{
    if (m_settled) {
        return;
    }
    m_settled = true;

    m_clock.pause();
    m_accumulator = 0.0;
    clearInput();
    if (m_ui != nullptr) {
        m_ui->hideBubble();
        m_ui->setPickupAvailable(false);
        m_ui->setArrowTarget(QPointF(), false, false);
    }

    QString finalReason = reason;
    QString details;
    const qreal remaining = m_task != nullptr ? m_task->remainingTime() : 0.0;
    const qreal elapsed = qMax(0.0, GameConstants::TimeLimitSeconds - remaining);
    const int delivered = m_task != nullptr ? m_task->deliveredCount() : 0;

    if (success) {
        const int previousBest = m_score.bestScore(m_currentLevel);
        const int score = m_score.calculate(remaining);
        const int best = m_score.updateBest(m_currentLevel, score);
        m_saveData.updateBest(m_currentLevel, score);
        m_saveData.unlockNext(m_currentLevel);
        const bool saved = m_saveData.save(&m_storage);
        const bool newRecord = score > previousBest;

        details = QStringLiteral("送达：%1/%2 · 有效用时：%3 秒\n碰撞次数：%4 · 剩余有效时间：%5 秒\n历史最高分：%6")
                      .arg(delivered)
                      .arg(GameConstants::MaxLetters)
                      .arg(elapsed, 0, 'f', 1)
                      .arg(m_collisions)
                      .arg(remaining, 0, 'f', 1)
                      .arg(best);
        if (newRecord) {
            details += QStringLiteral("\n新纪录！");
        }
        if (m_currentLevel >= GameConstants::LevelCount) {
            finalReason += QStringLiteral("\n全部完成！");
        }
        if (!saved) {
            finalReason += QStringLiteral("\n记录暂时无法保存");
        }
        m_audio.play(QStringLiteral("level_success"));
        if (m_task != nullptr) {
            m_task->markSettled();
        }
        m_state = GameState::Success;
        if (m_ui != nullptr) {
            m_ui->showResult(true, score, finalReason, details,
                             m_currentLevel < GameConstants::LevelCount);
        }
        if (saved) {
            tryEgg(18);
        }
    } else {
        m_score.resetCurrent();
        m_audio.play(QStringLiteral("level_fail"));
        details = QStringLiteral("送达：%1/%2 · 用时：%3 秒")
                      .arg(delivered)
                      .arg(GameConstants::MaxLetters)
                      .arg(elapsed, 0, 'f', 1);
        if (m_task != nullptr) {
            m_task->markSettled();
        }
        m_state = GameState::Failed;
        if (m_ui != nullptr) {
            m_ui->showResult(false, 0, finalReason, details, false);
        }
    }
    setFocus();
}

void Game::updateWindTimers(qreal dt)
{
    if (m_level == nullptr) {
        return;
    }
    for (const auto &source : m_level->windSources()) {
        source->update(dt);
    }
    if (m_tempWindField != nullptr) {
        m_tempWindField->update(dt);
        if (m_tempWindField->isExpired()) {
            m_tempWindField.reset();
        }
    }
}

void Game::applyWindForces(qreal dt)
{
    if (m_state != GameState::Running || m_level == nullptr
        || m_task == nullptr || m_bird == nullptr) {
        return;
    }

    auto containsPoint = [this](const QPointF &point) {
        for (const auto &source : m_level->windSources()) {
            if (source->fixedField().contains(point)) {
                return true;
            }
        }
        return m_tempWindField != nullptr
            && !m_tempWindField->isExpired()
            && m_tempWindField->contains(point);
    };

    if (containsPoint(m_bird->position())) {
        m_bird->windForce(GameConstants::BirdWindLiftAcceleration,
                          GameConstants::BirdWindMaxUpwardSpeed,
                          dt);
    }

    for (const auto &letter : m_task->letters()) {
        if (letter->state() != LetterState::InFlight) {
            continue;
        }
        if (containsPoint(letter->position())) {
            letter->windForce(GameConstants::LetterWindLiftAcceleration,
                              GameConstants::LetterWindMaxUpwardSpeed,
                              dt);
        }
    }
}

void Game::processWind(qreal dt)
{
    Q_UNUSED(dt);
    if (m_state != GameState::Running || m_level == nullptr
        || m_bird == nullptr) {
        return;
    }

    // 简化后的 EG-04：30 个运行秒内两次带着满风袋跨入可用风团。
    const qreal windowStart = m_runTime - 30.0;
    while (!m_bagFullTimes.isEmpty() && m_bagFullTimes.first() < windowStart) {
        m_bagFullTimes.removeFirst();
    }

    for (const auto &source : m_level->windSources()) {
        const bool inside = QLineF(m_bird->position(), source->markerPosition()).length()
            <= source->radius();
        const bool wasInside = m_windInside.contains(source->id());
        if (inside && !wasInside && m_bird->hasStoredWind()
            && source->isAvailable()) {
            m_bagFullTimes.append(m_runTime);
            if (m_bagFullTimes.size() >= 2) {
                m_bagFullTimes.clear();
                tryEgg(4);
            }
        }
        if (inside) {
            m_windInside.insert(source->id());
        } else {
            m_windInside.remove(source->id());
        }
    }

    if (m_bird->hasStoredWind()) {
        return;
    }
    for (const auto &source : m_level->windSources()) {
        if (!source->isAvailable()) {
            continue;
        }
        if (QLineF(m_bird->position(), source->markerPosition()).length()
            > source->radius()) {
            continue;
        }
        if (source->collect()) {
            m_bird->storeWind();
            m_audio.play(QStringLiteral("wind_collect"));
            break;
        }
    }
}

bool Game::resolveCollisions()
{
    if (m_level == nullptr || m_task == nullptr || m_bird == nullptr) {
        return false;
    }

    QSet<QString> newContacts;
    bool penaltyApplied = false;
    QString firstPenaltyKey;

    // 简化后的 EG-13：不再要求人在窄道里，满载三封时两次硬碰撞即可触发。
    const bool heavy = m_bird->carriedCount() >= GameConstants::MaxLetters;

    for (const auto &obstacle : m_level->obstacles()) {
        const QRectF bounds = obstacle->bounds();
        const QRectF birdRect = m_bird->collisionRect();
        if (!birdRect.intersects(bounds)) {
            continue;
        }

        const ContactSide side = obstacle->contactSide(birdRect);
        if (side == ContactSide::Top && obstacle->topSafe()) {
            m_bird->standOn(bounds.top());
            newContacts.insert(obstacle->id());
            continue;
        }

        m_bird->resolvePenetration(bounds, side);
        newContacts.insert(obstacle->id());
        if (!m_contacting.contains(obstacle->id())) {
            if (!penaltyApplied) {
                m_task->applyPenalty(GameConstants::ContactPenaltySeconds);
                ++m_collisions;
                penaltyApplied = true;
                firstPenaltyKey = obstacle->id();
            }
            if (heavy) {
                m_contactTimes.append(m_runTime);
                const qreal limit = m_runTime - 15.0;
                while (!m_contactTimes.isEmpty() && m_contactTimes.first() < limit) {
                    m_contactTimes.removeFirst();
                }
                if (m_contactTimes.size() >= 2) {
                    m_contactTimes.clear();
                    tryEgg(13);
                }
            }
        }
    }

    m_bird->clampHorizontally(m_level->worldWidth());
    if (m_bird->collisionRect().top() < 0.0) {
        m_bird->clampTop(0.0);
    }
    if (m_bird->collisionRect().bottom() >= m_level->groundY()) {
        m_bird->standOn(m_level->groundY());
    }

    m_contacting = newContacts;
    if (penaltyApplied) {
        m_standTime = 0.0;
        m_standTriggered = false;
        m_audio.play(QStringLiteral("collision_penalty"));
        if (m_ui != nullptr) {
            m_ui->showHint(QStringLiteral("碰到障碍，扣 5 秒"));
        }
    }
    return penaltyApplied;
}

void Game::processLetters()
{
    if (m_level == nullptr || m_task == nullptr) {
        return;
    }

    for (const auto &letterPtr : m_task->letters()) {
        Letter *letter = letterPtr.get();
        if (m_state != GameState::Running) {
            return;
        }

        if (letter->state() == LetterState::InFlight) {
            bool delivered = false;
            for (const auto &mailbox : m_level->mailboxes()) {
                if (mailbox->isReceived() || !mailbox->matches(*letter)) {
                    continue;
                }
                if (mailbox->containsPath(letter->lastPosition(), letter->position())
                    || mailboxTouchesLetter(mailbox.get(), letter)) {
                    if (mailbox->receive(letter->id())) {
                        m_task->markDelivered(letter->id());
                        m_audio.play(QStringLiteral("mailbox_deliver"));
                        m_awaitingRecover.remove(letter->id());
                        clearWrongInsideFor(letter->id());
                    }
                    delivered = true;
                    break;
                }
            }
            if (delivered) {
                continue;
            }

            for (const auto &mailbox : m_level->mailboxes()) {
                if (mailbox->matches(*letter)) {
                    continue;
                }
                const bool touching = mailbox->containsPath(letter->lastPosition(),
                                                             letter->position())
                    || mailboxTouchesLetter(mailbox.get(), letter);
                handleWrongMailbox(letter, mailbox.get(), touching);
            }

            const QPointF position = letter->position();
            if (position.x() < 0.0 || position.x() > m_level->worldWidth()
                || position.y() < 0.0 || position.y() > m_level->worldHeight()) {
                moveLetterToRecovery(letter, nullptr);
                continue;
            }

            const QRectF currentRect = letterRect(letter);
            if (letter->velocity().y() >= 0.0
                && currentRect.bottom() >= m_level->groundY()) {
                const QPointF parking(position.x(),
                                      m_level->groundY() - kLetterHalfHeight);
                if (letter->land(parking)) {
                    m_audio.play(QStringLiteral("letter_land"));
                }
                continue;
            }

            for (const auto &obstacle : m_level->obstacles()) {
                const ContactSide side = obstacle->contactSide(currentRect);
                if (side == ContactSide::None) {
                    continue;
                }
                if (side == ContactSide::Top && obstacle->topSafe()) {
                    const QPointF parking(position.x(),
                                          obstacle->bounds().top() - kLetterHalfHeight);
                    if (letter->land(parking)) {
                        m_audio.play(QStringLiteral("letter_land"));
                    }
                } else {
                    moveLetterToRecovery(letter, obstacle.get());
                }
                break;
            }
        } else if (letter->state() == LetterState::Landed) {
            for (const auto &mailbox : m_level->mailboxes()) {
                if (mailbox->matches(*letter)) {
                    continue;
                }
                handleWrongMailbox(letter, mailbox.get(),
                                   mailboxTouchesLetter(mailbox.get(), letter));
            }
            for (const auto &mailbox : m_level->mailboxes()) {
                if (mailbox->isReceived() || !mailbox->matches(*letter)) {
                    continue;
                }
                if (mailboxTouchesLetter(mailbox.get(), letter)) {
                    if (mailbox->receive(letter->id())) {
                        m_task->markDelivered(letter->id());
                        m_audio.play(QStringLiteral("mailbox_deliver"));
                        m_awaitingRecover.remove(letter->id());
                        clearWrongInsideFor(letter->id());
                    }
                    break;
                }
            }
        }
    }
}

void Game::processRecovery()
{
    if (m_task == nullptr || m_bird == nullptr) {
        return;
    }
    for (const auto &letter : m_task->letters()) {
        if (letter->state() == LetterState::Landed) {
            tryAutoPickup(letter.get());
        }
    }
}

void Game::processPostOffice()
{
    if (m_level == nullptr || m_task == nullptr || m_bird == nullptr) {
        return;
    }

    const bool inside = m_level->isPostOffice(m_bird->position());
    if (m_task->deliveredCount() == GameConstants::MaxLetters && inside) {
        m_task->markReturned();
        if (m_task->canSucceed()) {
            settle(true, QStringLiteral("三封信全部送达，并安全返回邮局。"));
        }
    }
}

void Game::updateEggTimers(qreal dt)
{
    if (m_state != GameState::Running || m_level == nullptr
        || m_task == nullptr || m_bird == nullptr) {
        return;
    }

    if (m_keyA && m_keyD) {
        m_oppositeHold += dt;
        if (!m_oppositeTriggered && m_oppositeHold >= 1.2) {
            m_oppositeTriggered = true;
            tryEgg(6);
        }
    } else {
        m_oppositeHold = 0.0;
        m_oppositeTriggered = false;
    }

    if (m_spaceDown) {
        m_spaceHold += dt;
        if (!m_spaceTriggered && m_spaceHold >= 1.2) {
            m_spaceTriggered = true;
            tryEgg(7);
        }
    } else {
        m_spaceHold = 0.0;
        m_spaceTriggered = false;
    }

    const QRectF birdRect = m_bird->collisionRect();
    const bool atTop = birdRect.top() <= 0.01;
    const bool atLeft = m_keyA && birdRect.left() <= 0.01;
    const bool atRight = m_keyD && birdRect.right() >= m_level->worldWidth() - 0.01;
    if (atTop || atLeft || atRight) {
        m_edgeHold += dt;
        if (!m_edgeTriggered && m_edgeHold >= 1.5) {
            m_edgeTriggered = true;
            tryEgg(9);
        }
    } else {
        m_edgeHold = 0.0;
        m_edgeTriggered = false;
    }

    const bool idleGrounded = m_bird->grounded() && !m_keyA && !m_keyD;
    if (idleGrounded) {
        if (!m_standTriggered) {
            m_standTime += dt;
            if (m_standTime >= 8.0) {
                m_standTriggered = true;
                tryEgg(8);
            }
        }
    } else {
        m_standTime = 0.0;
        m_standTriggered = false;
    }

    const bool insideOffice = m_level->isPostOffice(m_bird->position());
    if (m_task->deliveredCount() == 0) {
        if (!insideOffice) {
            m_officeOutsideTime += dt;
        } else {
            if (!m_birdWasInPostOffice && m_officeOutsideTime >= 0.5) {
                ++m_officeReentries;
                if (m_officeReentries >= 2) {
                    tryEgg(14);
                }
            }
            m_officeOutsideTime = 0.0;
        }
    } else {
        m_officeOutsideTime = 0.0;
    }
    m_birdWasInPostOffice = insideOffice;

    if (m_task->deliveredCount() == GameConstants::MaxLetters) {
        m_allDeliveredTime += dt;
        if (!m_allDeliveredEggTried && m_allDeliveredTime >= 8.0) {
            m_allDeliveredEggTried = true;
            tryEgg(17);
        }
    }
}

void Game::updateRunning(qreal dt)
{
    if (m_state != GameState::Running || m_level == nullptr
        || m_task == nullptr || m_bird == nullptr) {
        return;
    }

    m_runTime += dt;
    if (m_launchCooldown > 0.0) {
        m_launchCooldown = qMax(0.0, m_launchCooldown - dt);
    }

    const bool timeLeft = m_task->advanceTime(dt);
    if (!timeLeft || m_task->timeExpired()) {
        settle(false, QStringLiteral("时间用尽"));
        return;
    }
    if (!m_lowTimeWarned && m_task->remainingTime() <= 30.0) {
        m_lowTimeWarned = true;
        if (m_ui != nullptr) {
            m_ui->showHint(QStringLiteral("剩余时间不足 30 秒"));
        }
        m_audio.play(QStringLiteral("easter_egg_chime"));
    }

    updateWindTimers(dt);
    applyWindForces(dt);

    m_bird->updatePosition(dt);
    for (const auto &letter : m_task->letters()) {
        letter->updatePosition(dt);
    }

    resolveCollisions();
    if (m_task->timeExpired()) {
        settle(false, QStringLiteral("时间用尽"));
        return;
    }

    processWind(dt);
    processLetters();
    if (m_state != GameState::Running) {
        return;
    }
    processRecovery();
    processPostOffice();
    if (m_state != GameState::Running) {
        return;
    }
    updateEggTimers(dt);
}

void Game::updateCamera()
{
    if (m_level == nullptr || m_bird == nullptr || viewport()->height() <= 0) {
        return;
    }

    const qreal scale = static_cast<qreal>(viewport()->height()) / m_level->worldHeight();
    if (scale <= 0.0) {
        return;
    }

    setTransform(QTransform::fromScale(scale, scale));

    const qreal visibleWidth = static_cast<qreal>(viewport()->width()) / scale;
    const qreal maxCenterX = m_level->worldWidth() - visibleWidth / 2.0;
    const qreal centerX = qBound(visibleWidth / 2.0,
                                 m_bird->position().x(),
                                 qMax(visibleWidth / 2.0, maxCenterX));
    centerOn(centerX, m_level->worldHeight() / 2.0);
}

void Game::syncUi()
{
    if (m_ui == nullptr || m_level == nullptr || m_task == nullptr || m_bird == nullptr) {
        return;
    }

    m_ui->syncWorld(m_level.get(), m_task.get(), m_bird.get(), m_tempWindField.get());

    const Letter *current = m_task->currentLetter();
    const QString targetAddress = current != nullptr ? current->targetAddress() : QString();
    m_ui->showStatusBar(m_score.currentScore(),
                        m_task->remainingTime(),
                        m_task->carriedCount(),
                        m_bird->hasStoredWind(),
                        targetAddress,
                        m_task->deliveredCount());

    QStringList ids;
    QList<LetterState> states;
    for (const auto &letter : m_task->letters()) {
        ids.append(letter->id());
        states.append(letter->state());
    }
    m_ui->setLetterBar(ids, states, m_task->currentLetterId());

    const bool insideOffice = m_level->isPostOffice(m_bird->position());
    m_pickupAvailable = m_state == GameState::Running
        && insideOffice
        && hasPendingLetters()
        && m_task->carriedCount() < GameConstants::MaxLetters
        && m_task->deliveredCount() < GameConstants::MaxLetters;
    m_ui->setPickupAvailable(m_pickupAvailable);

    bool arrowVisible = false;
    bool returnHome = false;
    QPointF arrowTarget;
    if (m_state == GameState::Running) {
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        if (now < m_recoveryArrowUntilMs) {
            arrowTarget = m_recoveryArrowPoint;
            arrowVisible = true;
        } else if (m_task->deliveredCount() >= GameConstants::MaxLetters) {
            arrowTarget = m_level->postOfficeArea().center();
            arrowVisible = true;
            returnHome = true;
        } else if (current != nullptr) {
            const Mailbox *mailbox = m_level->mailbox(current->targetAddress());
            if (mailbox != nullptr) {
                arrowTarget = mailbox->receiveArea().center();
                arrowVisible = true;
            }
        }
    }
    m_ui->setArrowTarget(arrowTarget, arrowVisible, returnHome);

    updateCamera();
}

void Game::gameLoop()
{
    if (m_state != GameState::Running) {
        return;
    }

    const qreal rawDt = m_clock.takeDt();
    if (rawDt <= 0.0) {
        return;
    }

    m_accumulator += rawDt;
    int steps = 0;
    while (m_accumulator + 1e-12 >= GameConstants::FixedStepSeconds
           && steps < GameConstants::MaxStepsPerFrame
           && m_state == GameState::Running) {
        updateRunning(GameConstants::FixedStepSeconds);
        m_accumulator -= GameConstants::FixedStepSeconds;
        ++steps;
        if (m_state != GameState::Running) {
            break;
        }
    }

    if (m_state != GameState::Running) {
        m_accumulator = 0.0;
        return;
    }
    if (steps >= GameConstants::MaxStepsPerFrame
        && m_accumulator >= GameConstants::FixedStepSeconds) {
        m_accumulator = 0.0;
    }

    syncUi();
}

void Game::keyPressEvent(QKeyEvent *event)
{
    const int key = event->key();

    if (m_state == GameState::Running) {
        if (key == Qt::Key_A || key == Qt::Key_D) {
            if (key == Qt::Key_A) {
                m_keyA = true;
            } else {
                m_keyD = true;
            }
            updateHorizontalInput();
            event->accept();
            return;
        }
        if (key == Qt::Key_Space) {
            if (!event->isAutoRepeat()) {
                m_spaceDown = true;
                m_spaceHold = 0.0;
                m_spaceTriggered = false;
                if (m_bird != nullptr && m_bird->flap()) {
                    m_audio.play(QStringLiteral("flap"));
                    m_standTime = 0.0;
                    m_standTriggered = false;
                }
            }
            event->accept();
            return;
        }
        if (key == Qt::Key_Q) {
            if (!event->isAutoRepeat()) {
                requestDrop();
            }
            event->accept();
            return;
        }
        if (key == Qt::Key_E) {
            if (!event->isAutoRepeat()) {
                requestReleaseWind();
            }
            event->accept();
            return;
        }
        if (key == Qt::Key_1 || key == Qt::Key_2 || key == Qt::Key_3) {
            if (!event->isAutoRepeat()) {
                const QString id = key == Qt::Key_1 ? QStringLiteral("A")
                    : key == Qt::Key_2 ? QStringLiteral("B")
                                       : QStringLiteral("C");
                requestSelectLetter(id);
            }
            event->accept();
            return;
        }
        if (key == Qt::Key_P || key == Qt::Key_Escape) {
            if (!event->isAutoRepeat()) {
                togglePause(true);
            }
            event->accept();
            return;
        }
        if (key == Qt::Key_R) {
            event->accept();
            return;
        }
    } else if (m_state == GameState::Paused) {
        if (key == Qt::Key_P || key == Qt::Key_Escape) {
            if (!event->isAutoRepeat()) {
                togglePause(false);
            }
            event->accept();
            return;
        }
        if (key == Qt::Key_R) {
            if (!event->isAutoRepeat()) {
                onRetry();
            }
            event->accept();
            return;
        }
    } else if (m_state == GameState::Loadout) {
        if (key == Qt::Key_Escape) {
            if (!event->isAutoRepeat()) {
                if (m_task != nullptr && m_task->started()) {
                    startFlying();
                } else {
                    enterMainMenu();
                }
            }
            event->accept();
            return;
        }
    } else if (m_state == GameState::Help) {
        if (key == Qt::Key_Escape) {
            if (!event->isAutoRepeat()) {
                onHelpClosed();
            }
            event->accept();
            return;
        }
    } else if (m_state == GameState::Success || m_state == GameState::Failed) {
        if (key == Qt::Key_R) {
            if (!event->isAutoRepeat()) {
                onRetry();
            }
            event->accept();
            return;
        }
    }

    QGraphicsView::keyPressEvent(event);
}

void Game::keyReleaseEvent(QKeyEvent *event)
{
    const int key = event->key();
    if (key == Qt::Key_A) {
        m_keyA = false;
        updateHorizontalInput();
        event->accept();
        return;
    }
    if (key == Qt::Key_D) {
        m_keyD = false;
        updateHorizontalInput();
        event->accept();
        return;
    }
    if (key == Qt::Key_Space) {
        m_spaceDown = false;
        m_spaceHold = 0.0;
        m_spaceTriggered = false;
        event->accept();
        return;
    }
    QGraphicsView::keyReleaseEvent(event);
}

void Game::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    if (m_ui != nullptr) {
        m_ui->relayout();
    }
    updateCamera();
}

void Game::focusOutEvent(QFocusEvent *event)
{
    QGraphicsView::focusOutEvent(event);
    if (m_ui != nullptr) {
        m_ui->hideBubble();
    }
    if (m_state == GameState::Running) {
        togglePause(false);
    }
}

void Game::closeEvent(QCloseEvent *event)
{
    // 正常退出（含窗口关闭按钮）时尝试保存当前进度与设置。
    if (!m_saveData.isWriteBlocked()) {
        m_saveData.save(&m_storage);
    }
    QGraphicsView::closeEvent(event);
}

void Game::clearInput()
{
    m_keyA = false;
    m_keyD = false;
    if (m_bird != nullptr) {
        m_bird->setHorizontalInput(0);
    }
    m_spaceDown = false;
    m_spaceHold = 0.0;
    m_spaceTriggered = false;
    m_oppositeHold = 0.0;
    m_oppositeTriggered = false;
    m_edgeHold = 0.0;
    m_edgeTriggered = false;
}

void Game::updateHorizontalInput()
{
    if (m_bird == nullptr) {
        return;
    }
    if (m_state != GameState::Running) {
        m_bird->setHorizontalInput(0);
        return;
    }

    int input = 0;
    if (m_keyD) {
        ++input;
    }
    if (m_keyA) {
        --input;
    }
    m_bird->setHorizontalInput(input);
}

void Game::onLevelSelected(int levelId)
{
    if (m_state == GameState::MainMenu) {
        startLevel(levelId);
    }
}

void Game::onLoadoutSubmitted(const QStringList &ids)
{
    if (m_state != GameState::Loadout || m_task == nullptr) {
        return;
    }
    if (!m_task->load(ids)) {
        if (m_ui != nullptr) {
            m_ui->showHint(QStringLiteral("装载失败：请选择待取出的信件。"));
        }
        return;
    }

    m_bird->applyLoad(m_task->carriedCount());
    startFlying();
}

void Game::onLoadoutCancelled()
{
    if (m_state != GameState::Loadout || m_task == nullptr || !m_task->started()) {
        return;
    }
    startFlying();
}

void Game::onLoadoutSelectionChanged(int count)
{
    if (m_state != GameState::Loadout) {
        m_loadoutSelectionCount = count;
        return;
    }
    if (m_loadoutSelectionCount >= 1 && count == 0) {
        tryEgg(5);
    }
    m_loadoutSelectionCount = count;
}

void Game::onLetterSelected(const QString &id)
{
    if (m_state == GameState::Running) {
        requestSelectLetter(id);
    }
}

void Game::onPickupRequested()
{
    if (m_state != GameState::Running || m_level == nullptr
        || m_task == nullptr || m_bird == nullptr) {
        return;
    }
    const bool insideOffice = m_level->isPostOffice(m_bird->position());
    if (!insideOffice || !hasPendingLetters()
        || m_task->carriedCount() >= GameConstants::MaxLetters
        || m_task->deliveredCount() >= GameConstants::MaxLetters) {
        return;
    }
    enterLoadout();
}

void Game::onNextLevelRequested()
{
    if (m_state != GameState::Success
        || m_currentLevel >= GameConstants::LevelCount) {
        return;
    }
    startLevel(m_currentLevel + 1, false);
}

void Game::onResume()
{
    if (m_state == GameState::Paused) {
        togglePause(false);
    }
}

void Game::onRetry()
{
    if (m_state != GameState::Paused
        && m_state != GameState::Success
        && m_state != GameState::Failed) {
        return;
    }
    restartGame();
}

void Game::onMainMenu()
{
    enterMainMenu();
}

void Game::onQuit()
{
    close();
}

void Game::onHelpRequested()
{
    if (m_state != GameState::MainMenu && m_state != GameState::Paused
        && m_state != GameState::Loadout) {
        return;
    }
    m_stateBeforeHelp = m_state;
    m_state = GameState::Help;
    if (m_ui != nullptr) {
        m_ui->hideBubble();
        m_ui->showHelp();
    }
    setFocus();
}

void Game::onHelpClosed()
{
    if (m_state != GameState::Help) {
        return;
    }

    if (m_stateBeforeHelp == GameState::Paused) {
        m_state = GameState::Paused;
        showPausePage();
    } else if (m_stateBeforeHelp == GameState::Loadout) {
        m_state = GameState::Loadout;
        m_loadoutSelectionCount = 0;
        if (m_ui != nullptr && m_level != nullptr && m_task != nullptr) {
            m_ui->showLoadout(m_level.get(), m_task.get());
            m_ui->syncWorld(m_level.get(), m_task.get(), m_bird.get(), m_tempWindField.get());
            updateCamera();
        }
    } else {
        m_state = GameState::MainMenu;
        if (m_ui != nullptr) {
            m_ui->showMainMenu(m_saveData.unlockedLevel(), m_saveData.bestScores());
        }
    }
    setFocus();
}

void Game::onSoundToggleRequested()
{
    const bool enabled = !m_audio.isEnabled();
    m_audio.setEnabled(enabled);
    m_saveData.setSoundEnabled(enabled);
    const bool saved = m_saveData.save(&m_storage);

    if (m_ui != nullptr) {
        m_ui->setSoundEnabled(enabled);
        if (!saved) {
            m_ui->showHint(QStringLiteral("记录暂时无法保存"));
        }
    }
    if (enabled) {
        m_audio.play(QStringLiteral("ui_click"));
    }
}
