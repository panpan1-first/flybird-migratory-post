#include "Game.h"

#include "core/ScoreCounter.h"
#include "ui/BubbleWidget.h"
#include "ui/HudWidget.h"
#include "ui/Pages.h"

#include <QCloseEvent>
#include <QDateTime>
#include <QEvent>
#include <QFocusEvent>
#include <QGraphicsScene>
#include <QKeyEvent>
#include <QPainter>
#include <QPixmap>
#include <QResizeEvent>
#include <QTimer>
#include <QtMath>
#include <cmath>

namespace fb {

namespace {

qint64 nowMs()
{
    return QDateTime::currentMSecsSinceEpoch();
}

QSizeF centredSize(const ResourceManager &resources, const QString &key, const QSizeF &fallback)
{
    const QSizeF size = resources.logicalSize(key);
    return (size.isValid() && size.width() > 0.0 && size.height() > 0.0) ? size : fallback;
}

void drawCentredPixmap(QPainter *painter, const QPixmap &pixmap, const QPointF &centre, const QSizeF &size)
{
    if (pixmap.isNull())
        return;
    painter->drawPixmap(QRectF(centre.x() - size.width() / 2.0, centre.y() - size.height() / 2.0,
                               size.width(), size.height()),
                        pixmap, QRectF(pixmap.rect()));
}

void drawTiled(QPainter *painter, const QRectF &area, const QPixmap &pixmap, qreal tileW, qreal tileH)
{
    if (pixmap.isNull() || area.isEmpty())
        return;
    painter->save();
    painter->setClipRect(area);
    for (qreal y = area.top(); y < area.bottom(); y += tileH) {
        for (qreal x = area.left(); x < area.right(); x += tileW)
            painter->drawPixmap(QRectF(x, y, tileW, tileH), pixmap, QRectF(pixmap.rect()));
    }
    painter->restore();
}

} // namespace

Game::Game(QWidget *parent)
    : QGraphicsView(parent)
{
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setAlignment(Qt::AlignCenter);
    setFocusPolicy(Qt::StrongFocus);
    setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform | QPainter::TextAntialiasing);
    setBackgroundBrush(QColor(20, 14, 10));
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    setMinimumSize(640, 360);
    resize(960, 720);

    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(0.0, 0.0, kWorldW, kWorldH);
    setScene(m_scene);

    m_audio = new AudioManager(this);
    m_hud = new HudWidget(viewport());
    m_pages = new Pages(viewport());
    m_runningBubble = new BubbleWidget(viewport());
    m_hud->hide();
    m_runningBubble->hide();
    m_hud->setFocusPolicy(Qt::NoFocus);
    m_pages->setFocusPolicy(Qt::NoFocus);
    m_runningBubble->setFocusPolicy(Qt::NoFocus);
    m_hud->installEventFilter(this);
    m_pages->installEventFilter(this);
    m_runningBubble->installEventFilter(this);
    viewport()->installEventFilter(this);

    connect(m_tick = new QTimer(this), &QTimer::timeout, this, &Game::onTick);
    m_tick->setTimerType(Qt::PreciseTimer);
    m_tick->setInterval(16);

    connect(m_pages, &Pages::levelSelected, this, &Game::onLevelSelected);
    connect(m_pages, &Pages::helpRequested, this, &Game::onHelpRequested);
    connect(m_pages, &Pages::helpBackRequested, this, &Game::onHelpBackRequested);
    connect(m_pages, &Pages::soundToggled, this, &Game::onSoundToggled);
    connect(m_pages, &Pages::quitRequested, this, &Game::onQuitRequested);
    connect(m_pages, &Pages::loadoutBackRequested, this, &Game::onLoadoutBackRequested);
    connect(m_pages, &Pages::loadoutStartRequested, this, &Game::onLoadoutStartRequested);
    connect(m_pages, &Pages::loadoutSelectionChanged, this, &Game::onLoadoutSelectionChanged);
    connect(m_pages, &Pages::pauseResumeRequested, this, &Game::onPauseResumeRequested);
    connect(m_pages, &Pages::pauseRetryRequested, this, &Game::onPauseRetryRequested);
    connect(m_pages, &Pages::pauseHomeRequested, this, &Game::onPauseHomeRequested);
    connect(m_pages, &Pages::failureRetryRequested, this, &Game::onFailureRetryRequested);
    connect(m_pages, &Pages::failureHomeRequested, this, &Game::onFailureHomeRequested);
    connect(m_pages, &Pages::successNextRequested, this, &Game::onSuccessNextRequested);
    connect(m_pages, &Pages::successRetryRequested, this, &Game::onSuccessRetryRequested);
    connect(m_pages, &Pages::successHomeRequested, this, &Game::onSuccessHomeRequested);
    connect(m_pages, &Pages::uiClick, this, [this]() { m_audio->play(QStringLiteral("ui_click")); });
    connect(m_hud, &HudWidget::letterClicked, this, &Game::onHudLetterClicked);
    connect(m_hud, &HudWidget::pickupClicked, this, &Game::onHudPickupClicked);

    m_tempField.temporary = true;
    m_tempField.active = false;
}

Game::~Game() = default;

bool Game::init(QString *error)
{
    if (m_initialized)
        return true;

    if (!m_resources.load(error)) {
        if (error && error->isEmpty())
            *error = QStringLiteral("资源加载失败");
        return false;
    }

    QString levelError;
    if (!LevelRepository::loadFromFile(QStringLiteral(":/config/levels.json"), m_levels, &levelError)
        || m_levels.isEmpty()) {
        if (error) {
            *error = levelError.isEmpty() ? QStringLiteral("无法加载关卡配置 config/levels.json")
                                          : levelError;
        }
        return false;
    }

    m_saveLoad = m_store.load();
    m_save = m_saveLoad.data;
    m_audio->setEnabled(m_save.soundEnabled);
    m_pages->setSoundEnabled(m_save.soundEnabled);
    m_pendingHomeNotice = m_saveLoad.notice;

    // 主页背景使用第 1 关的静态世界快照。
    m_levelIndex = 0;
    m_bird.reset(m_levels[0].spawn);
    m_task.reset(m_levels[0]);
    m_tempField = WindField();
    m_tempField.temporary = true;
    m_tempField.active = false;
    m_hasStoredWind = false;

    m_initialized = true;
    updateOverlayGeometry();
    showHome();
    m_tick->start();
    return true;
}

void Game::clearKeys()
{
    m_leftDown = false;
    m_rightDown = false;
    m_spaceDown = false;
    m_oppositeHold = 0.0;
    m_oppositeTriggered = false;
    m_spaceHeld = 0.0;
    m_spaceTriggered = false;
    m_standTime = 0.0;
    m_standTriggered = false;
    m_edgeHold = 0.0;
    m_edgeTriggered = false;
}

void Game::resetStandTimer()
{
    m_standTime = 0.0;
    m_standTriggered = false;
}

void Game::pruneWindow(QVector<qreal> &times, qreal window) const
{
    while (!times.isEmpty() && m_runTime - times.first() > window)
        times.removeFirst();
}

void Game::tryRunningEgg(EggId id, const QString &text)
{
    if (!m_eggs.request(id))
        return;
    m_audio->play(QStringLiteral("easter_egg_chime"));
    if (m_runningBubble) {
        m_runningBubble->popup(text, 2000, false);
        const int y = qMax(8, qMin(108, viewport()->height() - 70));
        m_runningBubble->placeTopCenter(y, 700);
        m_runningBubble->raise();
    }
}

void Game::tryPageEgg(EggId id, const QString &text)
{
    if (!m_eggs.request(id))
        return;
    m_audio->play(QStringLiteral("easter_egg_chime"));
    if (m_pages)
        m_pages->showBubble(text, true);
}

void Game::setNotice(const QString &text, int durationMs)
{
    m_notice = text;
    m_noticeUntilMs = nowMs() + durationMs;
    if (m_state == GameState::Running && m_hud)
        updateHud();
}

QString Game::currentNotice() const
{
    if (m_notice.isEmpty() || nowMs() >= m_noticeUntilMs)
        return QString();
    return m_notice;
}

QString Game::hintText() const
{
    const Level &lv = m_levels[qBound(0, m_levelIndex, int(m_levels.size()) - 1)];
    if (m_task.allDelivered())
        return QStringLiteral("返回邮局结算");
    if (m_state == GameState::Running && lv.containsPostOffice(m_bird.pos) && m_task.pendingCount() > 0)
        return QStringLiteral("点击左上角“取信”可补装");
    return QStringLiteral("A/D 飞行 · 空格 振翅 · Q 投信 · E 放风 · P 暂停");
}

void Game::showHome()
{
    m_state = GameState::Home;
    m_supplement = false;
    clearKeys();
    m_runningBubble->hideNow();
    m_pages->hideBubble();
    m_pages->setPauseTeaVisible(false);
    m_hud->hide();
    m_pages->showPage(Page::Home);
    applyHomeData();
    m_clock.restart();
    m_accumulator = 0.0;
    setFocus();
    updateCamera();
    viewport()->update();
}

void Game::showHelp()
{
    if (m_state != GameState::Home)
        return;
    m_state = GameState::Help;
    m_pages->showPage(Page::Help);
    setFocus();
}

void Game::applyHomeData()
{
    if (!m_pages)
        return;
    QStringList names;
    for (const Level &lv : m_levels)
        names << lv.name;
    m_pages->setHome(m_save.unlockedLevel, names, m_save.bestScores);
    if (!m_pendingHomeNotice.isEmpty()) {
        m_pages->setHomeNotice(m_pendingHomeNotice);
        m_pendingHomeNotice.clear();
    }
}

void Game::onLevelSelected(int index)
{
    if (m_state != GameState::Home)
        return;
    if (index < 0 || index >= m_levels.size())
        return;
    if (index + 1 > m_save.unlockedLevel)
        return;
    m_audio->play(QStringLiteral("ui_click"));
    beginLevel(index, false);
}

void Game::onHelpRequested()
{
    showHelp();
}

void Game::onHelpBackRequested()
{
    if (m_state == GameState::Help)
        showHome();
}

void Game::onSoundToggled(bool enabled)
{
    m_save.soundEnabled = enabled;
    m_audio->setEnabled(enabled);
    if (enabled)
        m_audio->play(QStringLiteral("ui_click"));
    saveNow();
}

void Game::onQuitRequested()
{
    close();
}

void Game::onLoadoutSelectionChanged(int count)
{
    if (m_settingLoadout || m_state != GameState::Loadout)
        return;
    if (m_lastLoadoutCount >= 1 && count == 0)
        tryPageEgg(EggId::ForgetBusiness, QStringLiteral("信一封不带，你是准备出去兜风？"));
    m_lastLoadoutCount = count;
}

void Game::beginLevel(int index, bool retry)
{
    if (index < 0 || index >= m_levels.size())
        return;

    m_levelIndex = index;
    Level &lv = m_levels[m_levelIndex];
    lv.resetRuntime();
    m_task.reset(lv);
    m_bird.reset(lv.spawn);
    m_bird.carryCount = 0;

    m_tempField = WindField();
    m_tempField.temporary = true;
    m_tempField.active = false;
    m_hasStoredWind = false;

    m_runTime = 0.0;
    m_accumulator = 0.0;
    m_clock.restart();
    m_flapCooldown = 0.0;
    m_launchCooldown = 0.0;
    m_flapVisual = 0.0;
    clearKeys();
    m_windInside = QVector<bool>(lv.windSources.size(), false);
    m_contactObstacles.clear();
    m_wrongInside.clear();
    m_wrongFirstSeen.clear();
    m_wrongVisits.clear();
    m_awaitingRecover.clear();
    m_recoverCycles.clear();
    m_emptyQTimes.clear();
    m_emptyETimes.clear();
    m_bagFullTimes.clear();
    m_contactTimes.clear();
    m_officeOutsideTime = 0.0;
    m_officeReentries = 0;
    m_wasInOffice = lv.containsPostOffice(m_bird.pos);
    m_allDeliveredTime = 0.0;
    m_allDeliveredEggTried = false;
    m_lowTimeWarned = false;
    m_collisions = 0;
    m_notice.clear();
    m_noticeUntilMs = 0;
    m_recoveryArrowUntilMs = 0;
    m_supplement = false;

    m_eggs.beginChallenge(m_levelIndex);

    QList<LoadoutLetter> pending;
    QHash<QString, QPixmap> icons;
    for (const Letter &l : m_task.letters) {
        if (l.state != LetterState::PendingPickup)
            continue;
        const Mailbox *mb = lv.mailboxFor(l.id);
        pending.append({l.id, mb ? mb->hint : QString()});
        icons.insert(l.id, m_resources.pixmap(QStringLiteral("letter/%1_pending").arg(l.id.toLower())));
    }

    m_settingLoadout = true;
    m_pages->setLoadout(lv.id, lv.name, pending, 0, qMin(3, pending.size()), false, icons);
    m_lastLoadoutCount = m_pages->selectedIds().size();
    m_settingLoadout = false;

    m_state = GameState::Loadout;
    m_hud->hide();
    m_runningBubble->hideNow();
    m_pages->setPauseTeaVisible(false);
    m_pages->showPage(Page::Loadout);
    m_clock.restart();
    m_accumulator = 0.0;
    setFocus();
    updateCamera();
    updateHud();
    viewport()->update();

    if (retry && m_eggs.retryCount(m_levelIndex) >= 5)
        tryPageEgg(EggId::TryAgain, QStringLiteral("航线越来越熟了，这回祝你顺风。"));
}

void Game::enterRunning()
{
    m_state = GameState::Running;
    m_pages->hideBubble();
    m_pages->showPage(Page::None);
    m_pages->setPauseTeaVisible(false);
    m_hud->setGeometry(viewport()->rect());
    m_hud->show();
    m_hud->raise();
    m_runningBubble->hideNow();
    m_runningBubble->raise();
    m_clock.restart();
    m_accumulator = 0.0;
    setFocus();
    updateCamera();
    updateHud();
    viewport()->update();
}

void Game::enterPause(bool manual)
{
    if (m_state != GameState::Running)
        return;
    if (manual)
        m_eggs.countManualPause(m_levelIndex);
    m_state = GameState::Paused;
    clearKeys();
    m_runningBubble->hideNow();
    m_pages->setPauseInfo(m_eggs.pauseCount(m_levelIndex));
    m_pages->setPauseTeaVisible(false);
    m_pages->showPage(Page::Pause);
    m_clock.restart();
    m_accumulator = 0.0;
    updateHud();

    if (manual && m_eggs.pauseCount(m_levelIndex) >= 5) {
        if (m_eggs.request(EggId::RepeatPause)) {
            m_audio->play(QStringLiteral("easter_egg_chime"));
            m_pages->setPauseTeaVisible(true);
            m_pages->showBubble(QStringLiteral("又到茶歇时间了？"), true);
        }
    }
    setFocus();
}

void Game::resumeRunning()
{
    if (m_state != GameState::Paused)
        return;
    m_state = GameState::Running;
    m_pages->hideBubble();
    m_pages->showPage(Page::None);
    m_pages->setPauseTeaVisible(false);
    m_hud->show();
    m_hud->raise();
    m_runningBubble->hideNow();
    clearKeys();
    m_clock.restart();
    m_accumulator = 0.0;
    setFocus();
    updateCamera();
    updateHud();
    viewport()->update();
}

void Game::onLoadoutStartRequested()
{
    if (m_state != GameState::Loadout)
        return;
    const QStringList ids = m_pages->selectedIds();
    if (ids.isEmpty())
        return;
    if (!m_task.loadLetters(ids))
        return;
    m_bird.carryCount = m_task.carryCount();
    m_supplement = false;
    enterRunning();
}

void Game::onLoadoutBackRequested()
{
    if (m_state != GameState::Loadout)
        return;
    if (m_supplement) {
        m_supplement = false;
        m_pages->hideBubble();
        enterRunning();
    } else {
        showHome();
    }
}

void Game::openSupplementLoadout()
{
    if (m_state != GameState::Running)
        return;
    Level &lv = m_levels[m_levelIndex];
    if (!lv.containsPostOffice(m_bird.pos) || m_task.pendingCount() == 0)
        return;

    m_state = GameState::Loadout;
    m_supplement = true;
    clearKeys();
    m_runningBubble->hideNow();

    QList<LoadoutLetter> pending;
    QHash<QString, QPixmap> icons;
    for (const Letter &l : m_task.letters) {
        if (l.state != LetterState::PendingPickup)
            continue;
        const Mailbox *mb = lv.mailboxFor(l.id);
        pending.append({l.id, mb ? mb->hint : QString()});
        icons.insert(l.id, m_resources.pixmap(QStringLiteral("letter/%1_pending").arg(l.id.toLower())));
    }

    m_settingLoadout = true;
    m_pages->setLoadout(lv.id, lv.name, pending, m_task.carryCount(),
                        qMin(3 - m_task.carryCount(), pending.size()), true, icons);
    m_lastLoadoutCount = m_pages->selectedIds().size();
    m_settingLoadout = false;
    m_pages->showPage(Page::Loadout);
    m_clock.restart();
    m_accumulator = 0.0;
    setFocus();
    updateHud();
}

void Game::doRetry()
{
    if (m_state != GameState::Paused && m_state != GameState::Success && m_state != GameState::Failed)
        return;
    const int index = m_levelIndex;
    m_eggs.countRetry(index);
    beginLevel(index, true);
}

void Game::finishSuccess()
{
    if (m_state != GameState::Running)
        return;
    m_state = GameState::Success;
    clearKeys();
    m_runningBubble->hideNow();
    m_hud->hide();

    const Level &lv = m_levels[m_levelIndex];
    const qreal remaining = qBound(0.0, m_task.remainingTime, qreal(m_task.timeLimit));
    const qreal elapsed = qMax(0.0, qreal(m_task.timeLimit) - remaining);
    const int score = ScoreCounter::successScore(remaining);
    const int oldBest = m_save.bestScores[m_levelIndex];
    const bool newRecord = score > oldBest;
    if (newRecord)
        m_save.bestScores[m_levelIndex] = score;
    const int bestAfter = m_save.bestScores[m_levelIndex];
    const int nextLevel = qMin(3, lv.id + 1);
    if (nextLevel > m_save.unlockedLevel)
        m_save.unlockedLevel = nextLevel;
    const bool hasNext = (m_levelIndex + 1 < m_levels.size());

    m_pages->setSuccessSummary(lv.id, m_task.deliveredCount(), m_task.letters.size(), elapsed,
                               m_collisions, remaining, score, bestAfter, newRecord, hasNext);
    m_pages->showPage(Page::Success);
    m_audio->play(QStringLiteral("level_success"));

    const bool saved = saveNow();
    if (saved) {
        if (m_eggs.request(EggId::EmptyReturn)) {
            m_audio->play(QStringLiteral("easter_egg_chime"));
            m_pages->showBubble(QStringLiteral("邮袋空了，今天的任务圆满了。"), true);
        }
    }
    setFocus();
    viewport()->update();
}

void Game::finishFailure()
{
    if (m_state != GameState::Running)
        return;
    m_state = GameState::Failed;
    clearKeys();
    m_runningBubble->hideNow();
    m_hud->hide();
    m_task.remainingTime = qMax(0.0, m_task.remainingTime);
    const qreal elapsed = qMax(0.0, qreal(m_task.timeLimit) - m_task.remainingTime);
    m_pages->setFailureSummary(m_task.deliveredCount(), m_task.letters.size(), elapsed);
    m_pages->showPage(Page::Failure);
    m_audio->play(QStringLiteral("level_fail"));
    setFocus();
    viewport()->update();
}

void Game::onPauseResumeRequested()
{
    resumeRunning();
}

void Game::onPauseRetryRequested()
{
    if (m_state == GameState::Paused)
        doRetry();
}

void Game::onPauseHomeRequested()
{
    if (m_state == GameState::Paused)
        showHome();
}

void Game::onFailureRetryRequested()
{
    if (m_state == GameState::Failed)
        doRetry();
}

void Game::onFailureHomeRequested()
{
    if (m_state == GameState::Failed)
        showHome();
}

void Game::onSuccessNextRequested()
{
    if (m_state != GameState::Success)
        return;
    if (m_levelIndex + 1 < m_levels.size())
        beginLevel(m_levelIndex + 1, false);
}

void Game::onSuccessRetryRequested()
{
    if (m_state == GameState::Success)
        doRetry();
}

void Game::onSuccessHomeRequested()
{
    if (m_state == GameState::Success)
        showHome();
}

void Game::onHudLetterClicked(const QString &id)
{
    if (m_state != GameState::Running)
        return;
    if (m_task.select(id)) {
        m_audio->play(QStringLiteral("ui_click"));
        resetStandTimer();
        updateHud();
    }
}

void Game::onHudPickupClicked()
{
    if (m_state != GameState::Running)
        return;
    m_audio->play(QStringLiteral("ui_click"));
    openSupplementLoadout();
}

bool Game::saveNow()
{
    if (m_saveLoad.preserveOriginal) {
        handleSaveFailure();
        return false;
    }
    QString error;
    if (!m_store.save(m_save, &error)) {
        handleSaveFailure();
        return false;
    }
    return true;
}

void Game::handleSaveFailure()
{
    const QString message = QStringLiteral("记录暂时无法保存");
    if (m_state == GameState::Home) {
        if (m_pages)
            m_pages->setHomeNotice(message);
    } else if (m_state == GameState::Running) {
        setNotice(message, 3000);
    } else if (m_pages && m_pages->isVisible()) {
        m_pages->showBubble(message, true);
    } else {
        m_pendingHomeNotice = message;
    }
}

void Game::updateCamera()
{
    if (m_levels.isEmpty())
        return;
    const Level &lv = m_levels[qBound(0, m_levelIndex, int(m_levels.size()) - 1)];
    const qreal worldW = lv.world.width();
    const qreal worldH = lv.world.height();
    qreal cx = worldW / 2.0;
    qreal cy = worldH / 2.0;
    if (worldW > kViewW)
        cx = qBound(kViewW / 2.0, m_bird.pos.x(), worldW - kViewW / 2.0);
    if (worldH > kViewH)
        cy = qBound(kViewH / 2.0, m_bird.pos.y(), worldH - kViewH / 2.0);
    centerOn(cx, cy);
}

void Game::updateHud()
{
    if (!m_hud || m_levels.isEmpty())
        return;
    if (m_state != GameState::Running && m_state != GameState::Paused)
        return;

    const Level &lv = m_levels[m_levelIndex];
    HudData data;
    data.levelName = lv.name;
    data.remainingTime = m_task.remainingTime;
    data.delivered = m_task.deliveredCount();
    data.carried = m_task.carryCount();
    data.capacity = 3;
    data.windStored = m_hasStoredWind;
    data.tempWindActive = m_tempField.active;
    for (const Letter &l : m_task.letters)
        data.letters.append({l.id, l.state, l.id == m_task.selectedId});
    data.pickupAvailable = (m_state == GameState::Running) && lv.containsPostOffice(m_bird.pos)
        && m_task.pendingCount() > 0;
    data.hint = hintText();
    data.notice = currentNotice();
    data.birdScreen = mapFromScene(m_bird.pos);

    bool showArrow = false;
    QPointF targetWorld;
    if (nowMs() < m_recoveryArrowUntilMs) {
        showArrow = true;
        targetWorld = m_recoveryArrowTarget;
    } else if (m_task.allDelivered()) {
        showArrow = true;
        targetWorld = lv.postOffice.center();
    } else if (const Letter *selected = m_task.selectedLetter()) {
        if (const Mailbox *mb = lv.mailboxFor(selected->address)) {
            showArrow = true;
            targetWorld = mb->zone.center();
        }
    } else if (m_task.pendingCount() > 0) {
        showArrow = true;
        targetWorld = lv.postOffice.center();
    }
    data.showArrow = showArrow;
    data.arrowTargetScreen = showArrow ? QPointF(mapFromScene(targetWorld)) : QPointF();
    m_hud->setData(data);
}

void Game::updateOverlayGeometry()
{
    if (!m_hud || !m_pages || !m_runningBubble)
        return;
    const QRect area = viewport()->rect();
    if (area.isEmpty())
        return;
    if (m_hud->geometry() != area)
        m_hud->setGeometry(area);
    if (m_pages->geometry() != area)
        m_pages->setGeometry(area);
    if (m_runningBubble->isVisible()) {
        const int y = qMax(8, qMin(108, area.height() - 70));
        m_runningBubble->placeTopCenter(y, 700);
    }
}

bool Game::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == viewport() && event->type() == QEvent::Resize)
        updateOverlayGeometry();
    return QGraphicsView::eventFilter(watched, event);
}

void Game::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    if (m_geometryGuard)
        return;
    m_geometryGuard = true;
    const QSize s = size();
    const qreal scale = qMin(qreal(s.width()) / kViewW, qreal(s.height()) / kViewH);
    const int gw = qMax(1, int(std::floor(kViewW * scale)));
    const int gh = qMax(1, int(std::floor(kViewH * scale)));
    const int mx = (s.width() - gw) / 2;
    const int my = (s.height() - gh) / 2;
    setViewportMargins(mx, my, s.width() - gw - mx, s.height() - gh - my);
    setTransform(QTransform::fromScale(qreal(gw) / kViewW, qreal(gh) / kViewH));
    m_geometryGuard = false;
    updateOverlayGeometry();
    updateCamera();
}

void Game::closeEvent(QCloseEvent *event)
{
    if (!m_saveLoad.preserveOriginal) {
        QString error;
        m_store.save(m_save, &error);
    }
    QGraphicsView::closeEvent(event);
}

void Game::changeEvent(QEvent *event)
{
    QGraphicsView::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange && isMinimized() && m_state == GameState::Running)
        enterPause(false);
}

void Game::focusOutEvent(QFocusEvent *event)
{
    QGraphicsView::focusOutEvent(event);
    if (!m_initialized)
        return;
    if (m_state == GameState::Running) {
        enterPause(false);
    } else {
        if (m_runningBubble)
            m_runningBubble->hideNow();
        if (m_pages)
            m_pages->hideBubble();
    }
}

void Game::keyPressEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat()) {
        event->accept();
        return;
    }

    const int key = event->key();
    switch (m_state) {
    case GameState::Help:
        if (key == Qt::Key_Escape)
            onHelpBackRequested();
        event->accept();
        return;
    case GameState::Loadout:
        if (key == Qt::Key_Escape)
            onLoadoutBackRequested();
        event->accept();
        return;
    case GameState::Running:
        if (key == Qt::Key_A) {
            m_leftDown = true;
            resetStandTimer();
        } else if (key == Qt::Key_D) {
            m_rightDown = true;
            resetStandTimer();
        } else if (key == Qt::Key_Space) {
            m_spaceDown = true;
            m_spaceHeld = 0.0;
            resetStandTimer();
            if (m_flapCooldown <= 0.0) {
                m_bird.flap();
                m_audio->play(QStringLiteral("flap"));
                m_flapCooldown = kFlapCooldown;
                m_flapVisual = kFlapCooldown;
            }
        } else if (key == Qt::Key_Q) {
            launchLetter();
        } else if (key == Qt::Key_E) {
            releaseWind();
        } else if (key == Qt::Key_P || key == Qt::Key_Escape) {
            enterPause(true);
        }
        event->accept();
        return;
    case GameState::Paused:
        if (key == Qt::Key_P || key == Qt::Key_Escape)
            onPauseResumeRequested();
        event->accept();
        return;
    case GameState::Success:
    case GameState::Failed:
        if (key == Qt::Key_R)
            doRetry();
        event->accept();
        return;
    case GameState::Home:
        event->accept();
        return;
    }
    QGraphicsView::keyPressEvent(event);
}

void Game::keyReleaseEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat()) {
        event->accept();
        return;
    }
    if (m_state == GameState::Running) {
        if (event->key() == Qt::Key_A)
            m_leftDown = false;
        else if (event->key() == Qt::Key_D)
            m_rightDown = false;
        else if (event->key() == Qt::Key_Space) {
            m_spaceDown = false;
            m_spaceHeld = 0.0;
            m_spaceTriggered = false;
        }
    }
    QGraphicsView::keyReleaseEvent(event);
}

void Game::onTick()
{
    if (!m_initialized)
        return;
    const qreal dt = m_clock.frameDt();
    if (m_state == GameState::Running) {
        m_accumulator += dt;
        int steps = 0;
        while (m_accumulator >= kFixedStep && steps < kMaxStepsPerTick && m_state == GameState::Running) {
            step(kFixedStep);
            m_accumulator -= kFixedStep;
            ++steps;
        }
        if (m_accumulator > kFixedStep)
            m_accumulator = 0.0;
        if (m_state == GameState::Running) {
            updateCamera();
            updateHud();
        }
        viewport()->update();
    } else {
        m_accumulator = 0.0;
    }
}

void Game::stepWindSources(Level &level)
{
    for (WindSource &source : level.windSources)
        source.step(kFixedStep);
    if (m_tempField.active) {
        m_tempField.life -= kFixedStep;
        if (m_tempField.life <= 0.0) {
            m_tempField.life = 0.0;
            m_tempField.active = false;
        }
    }
}

void Game::step(qreal dt)
{
    if (m_state != GameState::Running || m_levels.isEmpty())
        return;
    Level &lv = m_levels[m_levelIndex];

    // 先扣经过时间；耗尽即失败，不再确认本步的送达或返航。
    m_runTime += dt;
    m_task.remainingTime -= dt;
    if (m_task.remainingTime <= 0.0) {
        m_task.remainingTime = 0.0;
        finishFailure();
        return;
    }
    if (!m_lowTimeWarned && m_task.remainingTime <= 30.0) {
        m_lowTimeWarned = true;
        setNotice(QStringLiteral("剩余时间不足 30 秒"), 3000);
        m_audio->play(QStringLiteral("easter_egg_chime"));
    }

    m_flapCooldown = qMax(0.0, m_flapCooldown - dt);
    m_launchCooldown = qMax(0.0, m_launchCooldown - dt);
    m_flapVisual = qMax(0.0, m_flapVisual - dt);
    stepWindSources(lv);

    if (m_leftDown && m_rightDown) {
        if (!m_oppositeTriggered) {
            m_oppositeHold += dt;
            if (m_oppositeHold >= 2.0) {
                m_oppositeHold = 0.0;
                m_oppositeTriggered = true;
                tryRunningEgg(EggId::LeftRightDilemma, QStringLiteral("路线可以纠结，翅膀先统一意见。"));
            }
        }
    } else {
        m_oppositeHold = 0.0;
        m_oppositeTriggered = false;
    }

    if (m_spaceDown) {
        if (!m_spaceTriggered) {
            m_spaceHeld += dt;
            if (m_spaceHeld >= 2.0) {
                m_spaceHeld = 0.0;
                m_spaceTriggered = true;
                tryRunningEgg(EggId::HoldFlapFail, QStringLiteral("一下一下扇，我的翅膀没有自动挡。"));
            }
        }
    } else {
        m_spaceHeld = 0.0;
        m_spaceTriggered = false;
    }

    stepBird(dt, lv);
    if (m_state != GameState::Running)
        return;
    if (m_task.remainingTime <= 0.0) {
        m_task.remainingTime = 0.0;
        finishFailure();
        return;
    }

    // 风源进入检测：进入可收集风团时自动储风；已储能时第三次跨入触发 EG-04。
    for (int i = 0; i < lv.windSources.size() && i < m_windInside.size(); ++i) {
        WindSource &source = lv.windSources[i];
        const bool inside = source.contains(m_bird.pos);
        if (inside && !m_windInside[i] && source.available) {
            if (!m_hasStoredWind) {
                m_hasStoredWind = true;
                source.available = false;
                source.cooldown = kWindRefresh;
                m_audio->play(QStringLiteral("wind_collect"));
            } else {
                m_bagFullTimes.append(m_runTime);
                pruneWindow(m_bagFullTimes, 20.0);
                if (m_bagFullTimes.size() >= 3) {
                    m_bagFullTimes.clear();
                    tryRunningEgg(EggId::BagFull, QStringLiteral("你的口袋里已经有我的同事了。"));
                }
            }
        }
        m_windInside[i] = inside;
    }

    stepLetters(dt, lv);
    if (m_state != GameState::Running)
        return;

    // 邮局区域：返航补装入口与 EG-14 的再入统计；三封全送达后直接成功结算。
    const bool insideOffice = lv.containsPostOffice(m_bird.pos);
    if (insideOffice) {
        if (!m_wasInOffice) {
            if (m_officeOutsideTime >= 1.0 && m_task.deliveredCount() == 0) {
                ++m_officeReentries;
                if (m_officeReentries >= 3)
                    tryRunningEgg(EggId::RepeatOffice, QStringLiteral("放心，出门不用每次都打卡。"));
            }
            m_officeOutsideTime = 0.0;
        }
    } else {
        m_officeOutsideTime += dt;
    }
    m_wasInOffice = insideOffice;

    if (m_task.remainingTime <= 0.0) {
        m_task.remainingTime = 0.0;
        finishFailure();
        return;
    }
    if (m_task.allDelivered() && insideOffice) {
        finishSuccess();
        return;
    }

    // EG-17：三封送达后 15 运行秒仍未进邮局结算。
    if (m_task.allDelivered()) {
        if (!m_allDeliveredEggTried) {
            m_allDeliveredTime += dt;
            if (m_allDeliveredTime >= 15.0) {
                m_allDeliveredEggTried = true;
                tryRunningEgg(EggId::ForgetOffWork, QStringLiteral("信都到家了，我还没到家。"));
            }
        }
    } else {
        m_allDeliveredTime = 0.0;
    }

    // EG-08：在安全地面或安全平台上站稳 15 运行秒，且期间无飞行/投信/放风/选信/取信动作。
    const bool standingOk = m_bird.grounded && !m_leftDown && !m_rightDown && !m_spaceDown
        && m_flapVisual <= 0.0;
    if (standingOk) {
        if (!m_standTriggered) {
            m_standTime += dt;
            if (m_standTime >= 15.0) {
                m_standTime = 0.0;
                m_standTriggered = true;
                tryRunningEgg(EggId::GroundCrew, QStringLiteral("暂时转岗地勤。"));
            }
        }
    } else {
        m_standTime = 0.0;
        m_standTriggered = false;
    }
}

void Game::stepBird(qreal dt, Level &level)
{
    const bool inField = level.inWind(m_bird.pos, m_tempField.active ? &m_tempField : nullptr);
    m_bird.step(dt, m_leftDown, m_rightDown, inField);
    m_bird.grounded = false;
    const qreal halfW = kBirdColW / 2.0;
    const qreal halfH = kBirdColH / 2.0;

    QSet<QString> hardContacts;
    bool newHard = false;
    for (const StaticObstacle &ob : level.obstacles) {
        const ContactSide side = ob.contactSide(m_bird.rect());
        if (side == ContactSide::None)
            continue;
        if (side == ContactSide::Top && ob.safeTop) {
            StaticObstacle::pushOut(side, ob.rect, m_bird.pos, m_bird.velocity, halfW, halfH);
            m_bird.grounded = true;
        } else {
            const QString key = ob.id.isEmpty() ? QStringLiteral("#%1").arg(&ob - level.obstacles.constData()) : ob.id;
            hardContacts.insert(key);
            if (!m_contactObstacles.contains(key))
                newHard = true;
            StaticObstacle::pushOut(side, ob.rect, m_bird.pos, m_bird.velocity, halfW, halfH);
        }
    }
    m_contactObstacles = hardContacts;

    const qreal maxX = level.world.width() - halfW;
    if (m_bird.pos.x() < halfW) {
        m_bird.pos.setX(halfW);
        if (m_bird.velocity.x() < 0.0)
            m_bird.velocity.setX(0.0);
    } else if (m_bird.pos.x() > maxX) {
        m_bird.pos.setX(maxX);
        if (m_bird.velocity.x() > 0.0)
            m_bird.velocity.setX(0.0);
    }
    if (m_bird.pos.y() < halfH) {
        m_bird.pos.setY(halfH);
        if (m_bird.velocity.y() < 0.0)
            m_bird.velocity.setY(0.0);
    }
    if (m_bird.pos.y() + halfH >= kGroundY) {
        m_bird.pos.setY(kGroundY - halfH);
        if (m_bird.velocity.y() > 0.0)
            m_bird.velocity.setY(0.0);
        m_bird.grounded = true;
    }

    if (newHard) {
        ++m_collisions;
        m_task.deductTime(kCollisionPenalty);
        setNotice(QStringLiteral("碰到障碍，扣 5 秒"), 2000);
        m_audio->play(QStringLiteral("collision_penalty"));
        resetStandTimer();
        if (m_bird.carryCount >= 3 && level.inNarrowZone(m_bird.pos)) {
            m_contactTimes.append(m_runTime);
            pruneWindow(m_contactTimes, 10.0);
            if (m_contactTimes.size() >= 3) {
                m_contactTimes.clear();
                tryRunningEgg(EggId::FullLoadNarrow, QStringLiteral("要不先送两封，再来挑战？"));
            }
        }
    }

    // EG-09：持续顶住或持续按向世界边界/顶边 3 运行秒。
    const bool atTop = m_bird.pos.y() <= halfH + 0.01;
    const bool atLeft = m_bird.pos.x() <= halfW + 0.01 && m_leftDown;
    const bool atRight = m_bird.pos.x() >= maxX - 0.01 && m_rightDown;
    if (atTop || atLeft || atRight) {
        if (!m_edgeTriggered) {
            m_edgeHold += dt;
            if (m_edgeHold >= 3.0) {
                m_edgeHold = 0.0;
                m_edgeTriggered = true;
                tryRunningEgg(EggId::WorldEnd, QStringLiteral("前方暂无邮政业务。"));
            }
        }
    } else {
        m_edgeHold = 0.0;
        m_edgeTriggered = false;
    }
}

bool Game::deliverLetter(Letter &letter, Mailbox &mailbox)
{
    if (!m_task.deliver(&letter))
        return false;
    mailbox.received = true;
    m_bird.carryCount = m_task.carryCount();
    m_awaitingRecover.remove(letter.id);
    clearWrongInsideFor(letter.id);
    m_audio->play(QStringLiteral("mailbox_deliver"));
    return true;
}

void Game::handleWrongMailbox(const Letter &letter, Mailbox &mailbox, bool insideNow)
{
    const QString key = letter.id + QLatin1Char('|') + mailbox.address;
    const bool wasInside = m_wrongInside.contains(key);
    if (!insideNow) {
        if (wasInside)
            m_wrongInside.remove(key);
        return;
    }
    if (wasInside)
        return;

    m_wrongInside.insert(key);
    setNotice(QStringLiteral("不匹配，请投到对应邮箱"), 1500);
    const int visits = ++m_wrongVisits[key];
    if (visits >= 3) {
        tryRunningEgg(EggId::VisitAgain, QStringLiteral("我们已经很熟了，但地址还是得对。"));
    } else if (!m_wrongFirstSeen.contains(letter.id)) {
        m_wrongFirstSeen.insert(letter.id);
        tryRunningEgg(EggId::WrongDoor, QStringLiteral("这封写着 %1，我可不敢拆。").arg(letter.id));
    }
}

void Game::clearWrongInsideFor(const QString &letterId)
{
    const QString prefix = letterId + QLatin1Char('|');
    for (auto it = m_wrongInside.begin(); it != m_wrongInside.end();) {
        if (it->startsWith(prefix))
            it = m_wrongInside.erase(it);
        else
            ++it;
    }
}

void Game::moveLetterToRecovery(Letter &letter, Level &level, const StaticObstacle *obstacle)
{
    const RecoveryPoint *rec = nullptr;
    if (obstacle) {
        if (!obstacle->recoveryPointId.isEmpty())
            rec = level.recovery(obstacle->recoveryPointId);
        if (!rec)
            rec = level.nearestRecovery(obstacle->rect.center());
    }
    if (!rec)
        rec = level.nearestRecovery(letter.pos);
    if (rec) {
        letter.pos = level.recoveryParking(rec->id);
        m_recoveryArrowTarget = rec->surface;
        m_recoveryArrowUntilMs = nowMs() + 3000;
        setNotice(QStringLiteral("信件已移至回收台"), 2500);
        m_audio->play(QStringLiteral("letter_land"));
    }
    letter.stop();
}

void Game::tryAutoPickup(Letter &letter)
{
    if (letter.state != LetterState::Landed || letter.landedTime < kPickupDelay)
        return;
    if (m_task.carryCount() >= 3)
        return;
    const qreal dx = m_bird.pos.x() - letter.pos.x();
    const qreal dy = m_bird.pos.y() - letter.pos.y();
    if (dx * dx + dy * dy > kPickupRadius * kPickupRadius)
        return;
    if (!m_task.recover(&letter))
        return;
    m_bird.carryCount = m_task.carryCount();
    m_audio->play(QStringLiteral("letter_recover"));
    resetStandTimer();
    clearWrongInsideFor(letter.id);
    if (m_awaitingRecover.remove(letter.id)) {
        const int cycles = ++m_recoverCycles[letter.id];
        if (cycles >= 3)
            tryRunningEgg(EggId::SkilledRecoverer, QStringLiteral("这封信的旅行经历，比我还丰富。"));
    }
}

void Game::stepLetters(qreal dt, Level &level)
{
    for (Letter &letter : m_task.letters) {
        if (letter.state == LetterState::InFlight) {
            const QPointF previous = letter.pos;
            const bool fixedWind = level.inWind(previous, nullptr);
            const bool tempWind = m_tempField.active && m_tempField.contains(previous);
            letter.step(dt, fixedWind, tempWind);

            // 先判断匹配邮箱：经过或重叠即送达，送达后本步不再做后续碰撞判定。
            bool delivered = false;
            for (Mailbox &mailbox : level.mailboxes) {
                if (mailbox.address != letter.address)
                    continue;
                if (mailbox.crossed(previous, letter.pos) || mailbox.overlaps(letter.rect())) {
                    deliverLetter(letter, mailbox);
                    delivered = true;
                    break;
                }
            }
            if (delivered)
                continue;

            for (Mailbox &mailbox : level.mailboxes) {
                if (mailbox.address == letter.address)
                    continue;
                const bool insideNow = mailbox.crossed(previous, letter.pos) || mailbox.overlaps(letter.rect());
                handleWrongMailbox(letter, mailbox, insideNow);
            }

            if (letter.pos.x() < 0.0 || letter.pos.x() > level.world.width()
                || letter.pos.y() < 0.0 || letter.pos.y() > level.world.height()) {
                moveLetterToRecovery(letter, level, nullptr);
                continue;
            }

            if (letter.pos.y() + kLetterH / 2.0 >= kGroundY) {
                letter.pos.setY(kGroundY - kLetterH / 2.0);
                letter.stop();
                m_audio->play(QStringLiteral("letter_land"));
                continue;
            }

            bool stopped = false;
            for (const StaticObstacle &obstacle : level.obstacles) {
                const ContactSide side = obstacle.contactSide(letter.rect());
                if (side == ContactSide::None)
                    continue;
                if (side == ContactSide::Top && obstacle.safeTop) {
                    letter.pos.setY(obstacle.rect.top() - kLetterH / 2.0);
                    letter.stop();
                    m_audio->play(QStringLiteral("letter_land"));
                } else {
                    moveLetterToRecovery(letter, level, &obstacle);
                }
                stopped = true;
                break;
            }
            if (stopped)
                continue;
        } else if (letter.state == LetterState::Landed) {
            letter.landedTime += dt;

            bool delivered = false;
            for (Mailbox &mailbox : level.mailboxes) {
                if (mailbox.address == letter.address)
                    continue;
                handleWrongMailbox(letter, mailbox, mailbox.overlaps(letter.rect()));
            }
            for (Mailbox &mailbox : level.mailboxes) {
                if (mailbox.address != letter.address)
                    continue;
                if (mailbox.overlaps(letter.rect())) {
                    deliverLetter(letter, mailbox);
                    delivered = true;
                    break;
                }
            }
            if (delivered)
                continue;

            tryAutoPickup(letter);
        }
    }
}

void Game::launchLetter()
{
    m_task.autoSelectFirstCarried();
    Letter *selected = m_task.selectedLetter();
    if (!selected) {
        if (m_task.carryCount() == 0) {
            m_emptyQTimes.append(m_runTime);
            pruneWindow(m_emptyQTimes, 5.0);
            if (m_emptyQTimes.size() >= 3) {
                m_emptyQTimes.clear();
                tryRunningEgg(EggId::AirExpress, QStringLiteral("空气快递，包邮到家。"));
            }
        }
        setNotice(QStringLiteral("没有可投递的信件"), 1500);
        return;
    }
    if (m_launchCooldown > 0.0)
        return;

    const QPointF from = m_bird.pos + QPointF(m_bird.facingRight ? 14.0 : -14.0, -4.0);
    Letter *launched = m_task.launchSelected(from, m_bird.velocity.x(), m_bird.facingRight);
    if (!launched)
        return;
    m_launchCooldown = kLaunchCooldown;
    m_awaitingRecover.insert(launched->id);
    m_bird.carryCount = m_task.carryCount();
    m_audio->play(QStringLiteral("letter_launch"));
    resetStandTimer();
    clearWrongInsideFor(launched->id);
    m_emptyQTimes.clear();
}

void Game::releaseWind()
{
    if (!m_hasStoredWind) {
        m_emptyETimes.append(m_runTime);
        pruneWindow(m_emptyETimes, 5.0);
        if (m_emptyETimes.size() >= 3) {
            m_emptyETimes.clear();
            tryRunningEgg(EggId::NoWindWaves, QStringLiteral("今天的风，还没进货。"));
        }
        setNotice(QStringLiteral("没有可释放的风力"), 1500);
        return;
    }
    if (m_tempField.active) {
        tryRunningEgg(EggId::WindStillWorking, QStringLiteral("上一阵风还没下班呢。"));
        return;
    }
    m_hasStoredWind = false;
    m_tempField.center = m_bird.pos + QPointF(0.0, 80.0);
    m_tempField.size = QSizeF(160.0, 240.0);
    m_tempField.temporary = true;
    m_tempField.active = true;
    m_tempField.life = kTempWindLife;
    m_audio->play(QStringLiteral("wind_release"));
    resetStandTimer();
    m_emptyETimes.clear();
}

void Game::drawBackground(QPainter *painter, const QRectF &rect)
{
    painter->save();
    painter->fillRect(rect, QColor(24, 17, 12));
    if (!m_levels.isEmpty()) {
        const Level &lv = m_levels[qBound(0, m_levelIndex, int(m_levels.size()) - 1)];
        const QPixmap background = m_resources.pixmap(lv.backgroundKey);
        if (!background.isNull()) {
            painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
            painter->drawPixmap(QRectF(QPointF(0.0, 0.0), lv.world), background, QRectF(background.rect()));
        }
        painter->fillRect(QRectF(0.0, kGroundY, lv.world.width(), lv.world.height() - kGroundY),
                          QColor(74, 53, 34, 220));
    }
    painter->restore();
}

void Game::drawForeground(QPainter *painter, const QRectF &rect)
{
    Q_UNUSED(rect)
    if (m_levels.isEmpty())
        return;
    const Level &lv = m_levels[qBound(0, m_levelIndex, int(m_levels.size()) - 1)];
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);

    // 风场
    const QPixmap fixedField = m_resources.pixmap(QStringLiteral("wind/field_fixed"));
    for (const WindField &field : lv.fixedFields)
        painter->drawPixmap(field.rect(), fixedField, QRectF(fixedField.rect()));
    if (m_tempField.active && !fixedField.isNull()) {
        const QPixmap tempField = m_resources.pixmap(QStringLiteral("wind/field_temp"));
        painter->setOpacity(0.35 + 0.65 * qBound(0.0, m_tempField.life / 1.0, 1.0));
        painter->drawPixmap(m_tempField.rect(), tempField, QRectF(tempField.rect()));
        painter->setOpacity(1.0);
    }

    // 回收台与邮局
    const QPixmap recoveryPixmap = m_resources.pixmap(QStringLiteral("level/recovery_point"));
    if (!recoveryPixmap.isNull()) {
        for (const RecoveryPoint &r : lv.recoveryPoints)
            drawCentredPixmap(painter, recoveryPixmap, QPointF(r.surface.x(), r.surface.y() - 32.0),
                              QSizeF(48.0, 64.0));
    }
    const QPixmap office = m_resources.pixmap(QStringLiteral("level/post_office"));
    painter->drawPixmap(lv.postOffice, office, QRectF(office.rect()));

    // 障碍与安全顶面
    const QPixmap hardTile = m_resources.pixmap(QStringLiteral("level/obstacle_hard"));
    const QPixmap safeTop = m_resources.pixmap(QStringLiteral("level/obstacle_safe_top"));
    for (const StaticObstacle &ob : lv.obstacles) {
        drawTiled(painter, ob.rect, hardTile, 64.0, 64.0);
        if (ob.safeTop)
            drawTiled(painter, QRectF(ob.rect.left(), ob.rect.top(), ob.rect.width(), qMin(16.0, ob.rect.height())),
                      safeTop, 64.0, 16.0);
    }

    // 邮箱
    for (const Mailbox &mailbox : lv.mailboxes) {
        const QString key = QStringLiteral("mailbox/%1_%2").arg(mailbox.address.toLower(),
                                                               mailbox.received ? QStringLiteral("received")
                                                                                : QStringLiteral("empty"));
        const QPixmap pm = m_resources.pixmap(key);
        painter->drawPixmap(mailbox.zone, pm, QRectF(pm.rect()));
    }

    // 风源标记
    for (const WindSource &source : lv.windSources) {
        const QPixmap pm = m_resources.pixmap(source.available ? QStringLiteral("wind/source_available")
                                                               : QStringLiteral("wind/source_cooldown"));
        drawCentredPixmap(painter, pm, source.pos, QSizeF(72.0, 72.0));
    }

    // 信件
    for (const Letter &letter : m_task.letters) {
        if (letter.state != LetterState::InFlight && letter.state != LetterState::Landed)
            continue;
        const QPixmap pm = m_resources.pixmap(QStringLiteral("letter/%1_pending").arg(letter.id.toLower()));
        drawCentredPixmap(painter, pm, letter.pos, QSizeF(kLetterW, kLetterH));
    }

    // 小鸟
    QString birdKey = QStringLiteral("bird/idle");
    if (m_flapVisual > 0.0)
        birdKey = m_flapVisual > kFlapCooldown * 0.5 ? QStringLiteral("bird/flap_up")
                                                     : QStringLiteral("bird/flap_down");
    else if (!m_bird.grounded && m_bird.velocity.y() > 80.0)
        birdKey = QStringLiteral("bird/glide");
    const QPixmap birdPixmap = m_resources.pixmap(birdKey);
    if (!birdPixmap.isNull()) {
        painter->save();
        painter->translate(m_bird.pos);
        if (!m_bird.facingRight)
            painter->scale(-1.0, 1.0);
        painter->drawPixmap(QRectF(-kBirdW / 2.0, -kBirdH / 2.0, kBirdW, kBirdH), birdPixmap,
                            QRectF(birdPixmap.rect()));
        painter->restore();
    }
    if (m_hasStoredWind) {
        const QPixmap glow = m_resources.pixmap(QStringLiteral("bird/wind_glow"));
        painter->setOpacity(0.9);
        drawCentredPixmap(painter, glow, m_bird.pos, QSizeF(kBirdW, kBirdH));
        painter->setOpacity(1.0);
    }
    // 携带信件的小图标
    int carriedIndex = 0;
    const QPixmap letterPix = m_resources.pixmap(QStringLiteral("letter/a_pending"));
    for (const Letter &letter : m_task.letters) {
        if (letter.state != LetterState::Carried)
            continue;
        const QPixmap pm = m_resources.pixmap(QStringLiteral("letter/%1_pending").arg(letter.id.toLower()));
        const QRectF target(m_bird.pos.x() - 14.0 + carriedIndex * 11.0, m_bird.pos.y() + 8.0, 14.0, 10.0);
        painter->drawPixmap(target, pm.isNull() ? letterPix : pm,
                            QRectF((pm.isNull() ? letterPix : pm).rect()));
        ++carriedIndex;
    }

    painter->restore();
}

} // namespace fb
