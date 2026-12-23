#include "GameUi.h"

#include "AudioManager.h"
#include "ResourceManager.h"

#include "domain/Bird.h"
#include "domain/DeliveryTask.h"
#include "domain/GameConstants.h"
#include "domain/Level.h"
#include "domain/Letter.h"
#include "domain/Mailbox.h"
#include "domain/StaticObstacle.h"
#include "domain/WindField.h"
#include "domain/WindSource.h"

#include <QBrush>
#include <QCheckBox>
#include <QColor>
#include <QEvent>
#include <QFont>
#include <QFrame>
#include <QGraphicsItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPolygonF>
#include <QPushButton>
#include <QSizePolicy>
#include <QStyle>
#include <QTimer>
#include <QTransform>
#include <QVBoxLayout>
#include <QVariant>
#include <QWidget>
#include <QtMath>

class ArrowWidget : public QWidget
{
public:
    explicit ArrowWidget(QWidget *parent)
        : QWidget(parent)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setFocusPolicy(Qt::NoFocus);
        hide();
    }

    void setArrow(const QPointF &center, qreal angle, bool returnHome)
    {
        m_center = center;
        m_angle = angle;
        m_returnHome = returnHome;
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.translate(m_center);
        painter.rotate(m_angle * 180.0 / 3.14159265358979323846);

        QPolygonF triangle;
        triangle << QPointF(18.0, 0.0)
                 << QPointF(-10.0, 11.0)
                 << QPointF(-4.0, 0.0)
                 << QPointF(-10.0, -11.0);
        painter.setPen(QPen(QColor(QStringLiteral("#4a3520")), 2.0));
        painter.setBrush(m_returnHome ? QColor(QStringLiteral("#ffe08a"))
                                      : QColor(QStringLiteral("#ffb347")));
        painter.drawPolygon(triangle);

        if (m_returnHome) {
            painter.setPen(QPen(QColor(QStringLiteral("#4a3520")), 2.0));
            painter.setBrush(QColor(QStringLiteral("#fff4c9")));
            painter.drawRect(QRectF(-11.0, -7.0, 14.0, 14.0));
            painter.drawLine(QPointF(-11.0, -7.0), QPointF(-4.0, -14.0));
            painter.drawLine(QPointF(-4.0, -14.0), QPointF(3.0, -7.0));
        }
    }

private:
    QPointF m_center;
    qreal m_angle = 0.0;
    bool m_returnHome = false;
};

namespace {

QString letterDisplayName(const QString &id)
{
    if (id == QStringLiteral("A")) {
        return QStringLiteral("A · 红蜡封");
    }
    if (id == QStringLiteral("B")) {
        return QStringLiteral("B · 蓝蜡封");
    }
    if (id == QStringLiteral("C")) {
        return QStringLiteral("C · 绿蜡封");
    }
    return id;
}

QString letterColor(const QString &id)
{
    if (id == QStringLiteral("A")) {
        return QStringLiteral("#ff9a9a");
    }
    if (id == QStringLiteral("B")) {
        return QStringLiteral("#84b9ff");
    }
    if (id == QStringLiteral("C")) {
        return QStringLiteral("#93e39f");
    }
    return QStringLiteral("#e6edf2");
}

QString letterStateText(LetterState state)
{
    switch (state) {
    case LetterState::PendingPickup:
        return QStringLiteral("待取");
    case LetterState::Carried:
        return QStringLiteral("已携带");
    case LetterState::InFlight:
        return QStringLiteral("飞行中");
    case LetterState::Landed:
        return QStringLiteral("已落地");
    case LetterState::Delivered:
        return QStringLiteral("已送达");
    }
    return QString();
}

QString letterResourcePath(const QString &id)
{
    return QStringLiteral(":/assets/letter/letter_%1.png").arg(id.toLower());
}

QString controlHintText()
{
    return QStringLiteral(
        "A/D 移动 · 空格 振翅 · Q 投信 · E 放风 · P/Esc 暂停 · R 重试\n"
        "鼠标点击信件栏切换携带信 · 点击邮局内“取信”补装 · 靠近落地信自动拾回");
}

} // namespace

GameUi::GameUi(QGraphicsView *view, ResourceManager *resources, AudioManager *audio,
               QObject *parent)
    : QObject(parent)
    , m_view(view)
    , m_resources(resources)
    , m_audio(audio)
{
    Q_ASSERT(m_view != nullptr);
    Q_ASSERT(m_resources != nullptr);
    Q_ASSERT(m_audio != nullptr);

    buildOverlay();
    applyStyle();
    hideAllPanels();
    setHudVisible(false);
    setSoundEnabled(m_soundEnabled);

    m_hintTimer = new QTimer(this);
    m_hintTimer->setSingleShot(true);
    connect(m_hintTimer, &QTimer::timeout, this, [this]() {
        m_hintBar->hide();
    });

    m_bubbleTimer = new QTimer(this);
    m_bubbleTimer->setSingleShot(true);
    connect(m_bubbleTimer, &QTimer::timeout, this, [this]() {
        hideBubble();
    });

    m_view->viewport()->installEventFilter(this);
    relayout();
}

GameUi::~GameUi()
{
    if (m_hintTimer != nullptr) {
        m_hintTimer->stop();
    }
    if (m_bubbleTimer != nullptr) {
        m_bubbleTimer->stop();
    }
    clearWorld();
    delete m_overlay;
    m_overlay = nullptr;
}

void GameUi::bind(QGraphicsScene *scene)
{
    m_scene = scene;
}

QLabel *GameUi::makeTitle(const QString &text)
{
    auto *label = new QLabel(text);
    label->setObjectName(QStringLiteral("title"));
    label->setAlignment(Qt::AlignCenter);
    label->setWordWrap(true);
    return label;
}

QLabel *GameUi::makeBodyLabel(const QString &text)
{
    auto *label = new QLabel(text);
    label->setObjectName(QStringLiteral("body"));
    label->setWordWrap(true);
    return label;
}

QPushButton *GameUi::makeButton(const QString &text)
{
    auto *button = new QPushButton(text);
    button->setObjectName(QStringLiteral("action"));
    button->setFocusPolicy(Qt::NoFocus);
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(38);
    button->setAutoDefault(false);
    connect(button, &QPushButton::clicked, this, [this]() {
        if (m_audio != nullptr) {
            m_audio->play(QStringLiteral("ui_click"));
        }
    });
    return button;
}

void GameUi::buildOverlay()
{
    m_overlay = new QWidget(m_view);
    m_overlay->setObjectName(QStringLiteral("gameOverlay"));
    m_overlay->setFocusPolicy(Qt::NoFocus);

    m_menuBackdrop = new QLabel(m_overlay);
    m_menuBackdrop->setObjectName(QStringLiteral("menuBackdrop"));
    m_menuBackdrop->setScaledContents(true);
    m_menuBackdrop->setPixmap(m_resources->pixmap(QStringLiteral(":/assets/level/bg_level_1.png")));
    m_menuBackdrop->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_menuBackdrop->lower();

    auto *rootLayout = new QVBoxLayout(m_overlay);
    rootLayout->setContentsMargins(18, 18, 18, 18);
    rootLayout->setSpacing(10);

    m_hudBar = new QFrame(m_overlay);
    m_hudBar->setObjectName(QStringLiteral("hudBar"));
    m_hudBar->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    auto *hudLayout = new QHBoxLayout(m_hudBar);
    hudLayout->setContentsMargins(16, 9, 16, 9);
    hudLayout->setSpacing(22);

    m_scoreLabel = new QLabel;
    m_timeLabel = new QLabel;
    m_carriedLabel = new QLabel;
    m_deliveredLabel = new QLabel;
    m_targetLabel = new QLabel;
    for (QLabel *label : {m_scoreLabel, m_timeLabel, m_carriedLabel, m_deliveredLabel, m_targetLabel}) {
        label->setObjectName(QStringLiteral("hudLabel"));
        hudLayout->addWidget(label);
    }

    m_windIcon = new QLabel;
    m_windIcon->setObjectName(QStringLiteral("hudWindIcon"));
    m_windIcon->setFixedSize(24, 24);
    m_windIcon->setToolTip(QStringLiteral("储存风力：0 / 1"));
    m_windIcon->setPixmap(m_resources->pixmap(QStringLiteral(":/assets/ui/icon_wind_empty.png"))
                              .scaled(24, 24, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    hudLayout->addWidget(m_windIcon);

    m_windLabel = new QLabel;
    m_windLabel->setObjectName(QStringLiteral("hudLabel"));
    m_windLabel->setText(QStringLiteral("风 0/1（E 放风）"));
    m_windLabel->setToolTip(QStringLiteral("靠近风团自动储风，按 E 释放"));
    hudLayout->addWidget(m_windLabel);

    hudLayout->addStretch(1);

    m_hudSoundButton = new QPushButton;
    m_hudSoundButton->setObjectName(QStringLiteral("hudSoundButton"));
    m_hudSoundButton->setFocusPolicy(Qt::NoFocus);
    m_hudSoundButton->setCursor(Qt::PointingHandCursor);
    m_hudSoundButton->setFixedHeight(28);
    m_hudSoundButton->setMinimumWidth(92);
    m_hudSoundButton->setIconSize(QSize(20, 20));
    m_hudSoundButton->setToolTip(QStringLiteral("切换音效"));
    connect(m_hudSoundButton, &QPushButton::clicked, this, [this]() {
        if (m_audio != nullptr) {
            m_audio->play(QStringLiteral("ui_click"));
        }
        emit soundToggleRequested();
    });
    hudLayout->addWidget(m_hudSoundButton);
    rootLayout->addWidget(m_hudBar);

    m_letterBar = new QFrame(m_overlay);
    m_letterBar->setObjectName(QStringLiteral("letterBar"));
    m_letterBar->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    auto *letterLayout = new QHBoxLayout(m_letterBar);
    letterLayout->setContentsMargins(16, 6, 16, 6);
    letterLayout->setSpacing(10);
    auto *lettersTitle = new QLabel(QStringLiteral("信件栏"));
    lettersTitle->setObjectName(QStringLiteral("letterBarTitle"));
    letterLayout->addWidget(lettersTitle);
    for (int i = 0; i < 3; ++i) {
        auto *chip = new QLabel;
        chip->setObjectName(QStringLiteral("hudLetterChip"));
        chip->setAlignment(Qt::AlignCenter);
        chip->setMinimumWidth(112);
        chip->installEventFilter(this);
        letterLayout->addWidget(chip);
        m_letterChips.append(chip);
    }
    letterLayout->addStretch(1);
    m_pickupButton = new QPushButton(QStringLiteral("取信"));
    m_pickupButton->setObjectName(QStringLiteral("pickupButton"));
    m_pickupButton->setFocusPolicy(Qt::NoFocus);
    m_pickupButton->setCursor(Qt::PointingHandCursor);
    m_pickupButton->setAutoDefault(false);
    m_pickupButton->hide();
    connect(m_pickupButton, &QPushButton::clicked, this, [this]() {
        if (m_audio != nullptr) {
            m_audio->play(QStringLiteral("ui_click"));
        }
        emit pickupRequested();
    });
    letterLayout->addWidget(m_pickupButton);
    m_letterBar->hide();
    rootLayout->addWidget(m_letterBar);

    m_arrow = new ArrowWidget(m_overlay);
    m_arrow->setObjectName(QStringLiteral("directionArrow"));
    m_arrow->lower();

    m_centerArea = new QWidget(m_overlay);
    m_centerArea->setObjectName(QStringLiteral("centerArea"));
    auto *centerLayout = new QGridLayout(m_centerArea);
    centerLayout->setContentsMargins(0, 0, 0, 0);
    centerLayout->setSpacing(0);
    centerLayout->setRowStretch(0, 1);
    centerLayout->setColumnStretch(0, 1);

    buildMenuPanel();
    buildLoadoutPanel();
    buildPausePanel();
    buildResultPanel();
    buildHelpPanel();

    centerLayout->addWidget(m_menuPanel, 0, 0, Qt::AlignCenter);
    centerLayout->addWidget(m_loadoutPanel, 0, 0, Qt::AlignCenter);
    centerLayout->addWidget(m_pausePanel, 0, 0, Qt::AlignCenter);
    centerLayout->addWidget(m_resultPanel, 0, 0, Qt::AlignCenter);
    centerLayout->addWidget(m_helpPanel, 0, 0, Qt::AlignCenter);
    rootLayout->addWidget(m_centerArea, 1);

    m_hintBar = new QFrame(m_overlay);
    m_hintBar->setObjectName(QStringLiteral("hintBar"));
    m_hintBar->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    auto *hintLayout = new QHBoxLayout(m_hintBar);
    hintLayout->setContentsMargins(14, 8, 14, 8);
    m_hintLabel = new QLabel(controlHintText());
    m_hintLabel->setObjectName(QStringLiteral("hintLabel"));
    m_hintLabel->setAlignment(Qt::AlignCenter);
    m_hintLabel->setWordWrap(true);
    hintLayout->addWidget(m_hintLabel);
    rootLayout->addWidget(m_hintBar);

    m_bubble = new QLabel(m_overlay);
    m_bubble->setObjectName(QStringLiteral("easterBubble"));
    m_bubble->setAlignment(Qt::AlignCenter);
    m_bubble->setWordWrap(true);
    m_bubble->setTextFormat(Qt::PlainText);
    m_bubble->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_bubble->hide();
}

void GameUi::buildMenuPanel()
{
    m_menuPanel = new QFrame;
    m_menuPanel->setObjectName(QStringLiteral("panel"));
    m_menuPanel->setMinimumWidth(500);
    m_menuPanel->setMaximumWidth(600);

    auto *layout = new QVBoxLayout(m_menuPanel);
    layout->setContentsMargins(38, 28, 38, 28);
    layout->setSpacing(11);

    layout->addWidget(makeTitle(QStringLiteral("候鸟邮局")));

    auto *subtitle = makeBodyLabel(QStringLiteral("FlyBird · 三关配送挑战"));
    subtitle->setObjectName(QStringLiteral("subtitle"));
    subtitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(subtitle);

    auto *intro = makeBodyLabel(QStringLiteral(
        "三封信，三只邮箱，一次返航。\n"
        "在 180 秒内把信送到对应邮箱，再飞回邮局。\n"
        "首次成功即可解锁下一关。"));
    intro->setAlignment(Qt::AlignCenter);
    layout->addSpacing(2);
    layout->addWidget(intro);

    m_menuMessage = new QLabel;
    m_menuMessage->setObjectName(QStringLiteral("menuMessage"));
    m_menuMessage->setWordWrap(true);
    m_menuMessage->setAlignment(Qt::AlignCenter);
    m_menuMessage->hide();
    layout->addWidget(m_menuMessage);

    auto *levelTitle = makeBodyLabel(QStringLiteral("选择关卡"));
    levelTitle->setObjectName(QStringLiteral("subtitle"));
    levelTitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(levelTitle);

    for (int i = 0; i < 3; ++i) {
        QPushButton *button = makeButton(QString());
        button->setObjectName(QStringLiteral("levelButton%1").arg(i + 1));
        m_levelButtons.append(button);
        const int levelId = i + 1;
        connect(button, &QPushButton::clicked, this, [this, levelId]() {
            emit levelSelected(levelId);
        });
        layout->addWidget(button);
    }

    auto *secondaryRow = new QHBoxLayout;
    secondaryRow->setSpacing(10);
    m_menuHelpButton = makeButton(QStringLiteral("查看玩法"));
    m_menuSoundButton = makeButton(QStringLiteral("音效：开"));
    m_menuSoundButton->setIconSize(QSize(24, 24));
    secondaryRow->addWidget(m_menuHelpButton);
    secondaryRow->addWidget(m_menuSoundButton);
    layout->addLayout(secondaryRow);
    connect(m_menuHelpButton, &QPushButton::clicked, this, &GameUi::helpRequested);
    connect(m_menuSoundButton, &QPushButton::clicked, this, &GameUi::soundToggleRequested);

    auto *quitButton = makeButton(QStringLiteral("退出游戏"));
    connect(quitButton, &QPushButton::clicked, this, &GameUi::quitRequested);
    layout->addWidget(quitButton);
}

void GameUi::buildLoadoutPanel()
{
    m_loadoutPanel = new QFrame;
    m_loadoutPanel->setObjectName(QStringLiteral("panel"));
    m_loadoutPanel->setMinimumWidth(520);
    m_loadoutPanel->setMaximumWidth(680);

    auto *layout = new QVBoxLayout(m_loadoutPanel);
    layout->setContentsMargins(32, 28, 32, 28);
    layout->setSpacing(14);

    m_loadoutTitle = makeTitle(QStringLiteral("装载信件"));
    layout->addWidget(m_loadoutTitle);

    m_loadoutGuide = new QLabel;
    m_loadoutGuide->setObjectName(QStringLiteral("loadoutGuide"));
    m_loadoutGuide->setWordWrap(true);
    m_loadoutGuide->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_loadoutGuide->setTextFormat(Qt::PlainText);
    layout->addWidget(m_loadoutGuide);

    m_loadoutInfo = new QLabel;
    m_loadoutInfo->setObjectName(QStringLiteral("loadoutInfo"));
    m_loadoutInfo->setWordWrap(true);
    m_loadoutInfo->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    layout->addWidget(m_loadoutInfo);

    m_loadoutList = new QWidget;
    m_loadoutListLayout = new QVBoxLayout(m_loadoutList);
    m_loadoutListLayout->setContentsMargins(0, 0, 0, 0);
    m_loadoutListLayout->setSpacing(8);
    layout->addWidget(m_loadoutList);

    auto *buttonRow = new QHBoxLayout;
    buttonRow->setSpacing(10);
    m_loadoutSubmit = makeButton(QStringLiteral("出发"));
    m_loadoutContinue = makeButton(QStringLiteral("继续飞行"));
    m_loadoutHelp = makeButton(QStringLiteral("查看玩法"));
    m_loadoutBack = makeButton(QStringLiteral("返回主菜单"));
    connect(m_loadoutHelp, &QPushButton::clicked, this, &GameUi::helpRequested);
    buttonRow->addWidget(m_loadoutSubmit);
    buttonRow->addWidget(m_loadoutContinue);
    buttonRow->addWidget(m_loadoutHelp);
    buttonRow->addWidget(m_loadoutBack);
    layout->addLayout(buttonRow);

    connect(m_loadoutSubmit, &QPushButton::clicked, this, [this]() {
        QStringList ids;
        for (int i = 0; i < m_loadoutChecks.size(); ++i) {
            if (m_loadoutChecks.at(i)->isChecked()) {
                ids.append(m_loadoutCheckIds.at(i));
            }
        }
        if (!ids.isEmpty()) {
            emit loadoutSubmitted(ids);
        }
    });
    connect(m_loadoutContinue, &QPushButton::clicked, this, &GameUi::loadoutCancelled);
    connect(m_loadoutBack, &QPushButton::clicked, this, &GameUi::mainMenuRequested);

    m_loadoutContinue->setVisible(false);
}

void GameUi::buildPausePanel()
{
    m_pausePanel = new QFrame;
    m_pausePanel->setObjectName(QStringLiteral("panel"));
    m_pausePanel->setMinimumWidth(400);
    m_pausePanel->setMaximumWidth(500);

    auto *layout = new QVBoxLayout(m_pausePanel);
    layout->setContentsMargins(34, 20, 34, 20);
    layout->setSpacing(9);

    layout->addWidget(makeTitle(QStringLiteral("已暂停")));

    m_pauseInfo = makeBodyLabel(QString());
    m_pauseInfo->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_pauseInfo);

    m_pauseTea = makeBodyLabel(QStringLiteral("☕ 茶歇时间"));
    m_pauseTea->setObjectName(QStringLiteral("pauseTea"));
    m_pauseTea->setAlignment(Qt::AlignCenter);
    m_pauseTea->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 700; color: #ffd891;"));
    m_pauseTea->hide();
    layout->addWidget(m_pauseTea);

    m_pauseCountLabel = makeBodyLabel(QString());
    m_pauseCountLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_pauseCountLabel);

    auto *keys = makeBodyLabel(QStringLiteral(
        "P / Esc 继续 · R 重试本关\n"
        "A/D 移动 · 空格 振翅 · Q 投信 · E 放风\n"
        "鼠标点击信件栏选信 · 邮局内“取信”补装"));
    keys->setObjectName(QStringLiteral("pauseKeys"));
    keys->setAlignment(Qt::AlignCenter);
    layout->addWidget(keys);

    auto *resumeButton = makeButton(QStringLiteral("继续游戏"));
    m_pauseHelpButton = makeButton(QStringLiteral("查看玩法"));
    auto *retryButton = makeButton(QStringLiteral("重试本关"));
    auto *mainMenuButton = makeButton(QStringLiteral("返回主菜单"));
    auto *quitButton = makeButton(QStringLiteral("退出游戏"));
    connect(resumeButton, &QPushButton::clicked, this, &GameUi::resumeRequested);
    connect(m_pauseHelpButton, &QPushButton::clicked, this, &GameUi::helpRequested);
    connect(retryButton, &QPushButton::clicked, this, &GameUi::retryRequested);
    connect(mainMenuButton, &QPushButton::clicked, this, &GameUi::mainMenuRequested);
    connect(quitButton, &QPushButton::clicked, this, &GameUi::quitRequested);

    layout->addSpacing(2);
    layout->addWidget(resumeButton);
    layout->addWidget(m_pauseHelpButton);
    layout->addWidget(retryButton);
    layout->addWidget(mainMenuButton);
    layout->addWidget(quitButton);
}

void GameUi::buildResultPanel()
{
    m_resultPanel = new QFrame;
    m_resultPanel->setObjectName(QStringLiteral("panel"));
    m_resultPanel->setMinimumWidth(460);
    m_resultPanel->setMaximumWidth(600);

    auto *layout = new QVBoxLayout(m_resultPanel);
    layout->setContentsMargins(28, 20, 28, 20);
    layout->setSpacing(8);

    m_resultTitle = makeTitle(QStringLiteral("配送结果"));
    layout->addWidget(m_resultTitle);

    m_resultReason = makeBodyLabel(QString());
    m_resultReason->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_resultReason);

    m_resultDetails = makeBodyLabel(QString());
    m_resultDetails->setObjectName(QStringLiteral("resultDetails"));
    m_resultDetails->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_resultDetails);

    m_resultScore = new QLabel;
    m_resultScore->setObjectName(QStringLiteral("resultScore"));
    m_resultScore->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_resultScore);

    m_resultNextButton = makeButton(QStringLiteral("下一关"));
    auto *retryButton = makeButton(QStringLiteral("重试本关"));
    auto *menuButton = makeButton(QStringLiteral("返回主菜单"));
    auto *quitButton = makeButton(QStringLiteral("退出游戏"));
    connect(m_resultNextButton, &QPushButton::clicked, this, &GameUi::nextLevelRequested);
    connect(retryButton, &QPushButton::clicked, this, &GameUi::retryRequested);
    connect(menuButton, &QPushButton::clicked, this, &GameUi::mainMenuRequested);
    connect(quitButton, &QPushButton::clicked, this, &GameUi::quitRequested);

    layout->addSpacing(2);
    layout->addWidget(m_resultNextButton);
    layout->addWidget(retryButton);
    layout->addWidget(menuButton);
    layout->addWidget(quitButton);
    m_resultNextButton->hide();
}

void GameUi::buildHelpPanel()
{
    m_helpPanel = new QFrame;
    m_helpPanel->setObjectName(QStringLiteral("panel"));
    m_helpPanel->setMinimumWidth(560);
    m_helpPanel->setMaximumWidth(700);

    auto *layout = new QVBoxLayout(m_helpPanel);
    layout->setContentsMargins(34, 26, 34, 26);
    layout->setSpacing(12);

    layout->addWidget(makeTitle(QStringLiteral("玩法说明")));

    auto *helpText = makeBodyLabel(QString());
    helpText->setTextFormat(Qt::RichText);
    helpText->setText(QStringLiteral(
        "<div style='font-size:15px;'>"
        "<p style='font-size:18px; margin-top:0; margin-bottom:8px;'><b>把 A、B、C 三封信投进同名邮箱，再飞回邮局。</b></p>"
        "<table cellspacing='2' cellpadding='2'>"
        "<tr><td style='color:#ffd873;'><b>A / D</b></td><td>左右飞</td></tr>"
        "<tr><td style='color:#ffd873;'><b>空格</b></td><td>振翅（按一次扇一次）</td></tr>"
        "<tr><td style='color:#ffd873;'><b>Q</b></td><td>把当前选中的信投出去</td></tr>"
        "<tr><td style='color:#ffd873;'><b>E</b></td><td>放下储存的风</td></tr>"
        "<tr><td style='color:#ffd873;'><b>鼠标</b></td><td>点顶部信件栏选信；在邮局点“取信”补装</td></tr>"
        "<tr><td style='color:#ffd873;'><b>P / Esc</b></td><td>暂停 / 继续</td></tr>"
        "<tr><td style='color:#ffd873;'><b>R</b></td><td>暂停或结算时重试</td></tr>"
        "</table>"
        "<p style='margin-top:8px;'>带得越多飞得越吃力；信进入风场会被托起。</p>"
        "<p style='margin-top:6px;'>信落稳 0.5 秒后，靠近自动拾回；三封送达后飞回邮局。</p>"
        "<p style='margin-top:6px; color:#ffd873;'>小彩蛋：空手按 Q、没风按 E、同时按 A+D、站在平台上发呆、反复暂停……都可能有人冒泡。</p>"
        "</div>"));
    helpText->setObjectName(QStringLiteral("helpText"));
    layout->addWidget(helpText);

    m_helpBackButton = makeButton(QStringLiteral("返回"));
    connect(m_helpBackButton, &QPushButton::clicked, this, &GameUi::helpClosed);
    layout->addWidget(m_helpBackButton);
}

void GameUi::applyStyle()
{
    m_overlay->setStyleSheet(QStringLiteral(
        "QWidget#gameOverlay { background: transparent; }"
        "QFrame#hudBar, QFrame#hintBar { background-color: rgba(19, 31, 42, 196); border-radius: 12px; }"
        "QFrame#letterBar { background-color: rgba(19, 31, 42, 150); border-radius: 10px; }"
        "QLabel#letterBarTitle { font-size: 13px; color: #d6e3ec; font-weight: 600; }"
        "QLabel#pauseTea { color: #ffd891; }"
        "QLabel#resultDetails { font-size: 14px; color: #f0eadb; }"
        "QLabel#loadoutGuide { font-size: 15px; color: #ffe6ad; background-color: rgba(255, 216, 115, 26); "
        "border: 1px solid rgba(255, 216, 115, 90); border-radius: 10px; padding: 8px 12px; }"
        "QPushButton#pickupButton { padding: 5px 14px; font-size: 14px; }"
        "QFrame#panel { background-color: rgba(20, 30, 42, 238); "
        "border: 1px solid rgba(255, 255, 255, 42); border-radius: 18px; }"
        "QLabel { color: #f6f2e7; }"
        "QLabel#title { font-size: 34px; font-weight: 700; }"
        "QLabel#subtitle { font-size: 16px; color: #d6e7f2; }"
        "QLabel#hudLabel { font-size: 14px; color: #f6f2e7; }"
        "QLabel#hintLabel { font-size: 13px; color: #d6e3ec; }"
        "QLabel#loadoutInfo { font-size: 14px; color: #d6e3ec; }"
        "QLabel#helpText { font-size: 14px; color: #d6e3ec; }"
        "QLabel#menuMessage { color: #ffb0b0; }"
        "QLabel#easterBubble { border-image: url(:/assets/ui/bubble_bg.png) 0 0 0 0 stretch stretch; "
        "color: #65452f; font-size: 12px; font-weight: 600; "
        "padding: 10px 104px 20px 108px; background: transparent; }"
        "QLabel#easterBubble[pageBubble=\"true\"] { border-image: none; "
        "background-color: rgba(244, 223, 192, 238); border: 1px solid #d6b583; "
        "border-radius: 10px; color: #5a3a22; font-size: 14px; font-weight: 600; "
        "padding: 8px 16px; margin: 0px 12px; }"
        "QLabel#resultScore { font-size: 22px; font-weight: 600; color: #ffe7b3; }"
        "QPushButton { background-color: #f4dfc0; color: #22303a; border: none; border-radius: 9px; "
        "padding: 9px 16px; font-size: 15px; font-weight: 600; }"
        "QPushButton:hover { background-color: #fff0d7; }"
        "QPushButton:pressed { background-color: #e7cba5; }"
        "QPushButton:disabled { background-color: #7f8b95; color: #d6dde2; }"
        "QPushButton#hudSoundButton { background-color: rgba(255, 255, 255, 22); color: #f6f2e7; "
        "border: 1px solid rgba(255, 255, 255, 48); border-radius: 8px; padding: 2px 10px; font-size: 13px; }"
        "QPushButton#hudSoundButton:hover { background-color: rgba(255, 255, 255, 44); }"
        "QCheckBox { color: #f3ede0; spacing: 6px; font-size: 14px; }"
    ));
}

void GameUi::showMainMenu(int unlockedLevel, const std::array<int, 3> &bestScores)
{
    hideBubble();
    m_hintTimer->stop();
    m_hintBar->hide();
    m_menuMessage->clear();
    m_menuMessage->hide();
    hideAllPanels();
    setHudVisible(false);
    updateLevelButtons(unlockedLevel, bestScores);
    m_menuBackdrop->show();
    m_menuPanel->show();
    relayout();
}

void GameUi::showHelp()
{
    hideBubble();
    m_hintTimer->stop();
    m_hintBar->hide();
    hideAllPanels();
    setHudVisible(false);
    m_menuBackdrop->show();
    m_helpPanel->show();
    relayout();
}

void GameUi::setLevelNames(const QStringList &names)
{
    m_levelNames = names;
}

void GameUi::setSoundEnabled(bool enabled)
{
    m_soundEnabled = enabled;
    const QIcon icon(m_resources->pixmap(enabled
                                              ? QStringLiteral(":/assets/ui/icon_sound_on.png")
                                              : QStringLiteral(":/assets/ui/icon_sound_off.png")));

    if (m_hudSoundButton != nullptr) {
        m_hudSoundButton->setIcon(icon);
        m_hudSoundButton->setText(enabled ? QStringLiteral("音效 开")
                                          : QStringLiteral("音效 关"));
        m_hudSoundButton->setProperty("soundEnabled", enabled);
        m_hudSoundButton->setToolTip(enabled ? QStringLiteral("当前音效已开启，点击关闭")
                                             : QStringLiteral("当前音效已关闭，点击开启"));
    }
    if (m_menuSoundButton != nullptr) {
        m_menuSoundButton->setIcon(icon);
        m_menuSoundButton->setIconSize(QSize(24, 24));
        m_menuSoundButton->setText(enabled ? QStringLiteral("音效：开")
                                           : QStringLiteral("音效：关"));
    }
}

void GameUi::updateLevelButtons(int unlockedLevel, const std::array<int, 3> &bestScores)
{
    const QStringList fallback = {
        QStringLiteral("林间初投"),
        QStringLiteral("峡谷借风"),
        QStringLiteral("山顶急件"),
    };

    for (int i = 0; i < m_levelButtons.size() && i < 3; ++i) {
        const QString name = i < m_levelNames.size() && !m_levelNames.at(i).isEmpty()
            ? m_levelNames.at(i)
            : fallback.at(i);
        QPushButton *button = m_levelButtons.at(i);
        if (button == nullptr) {
            continue;
        }
        const int level = i + 1;
        const bool unlocked = level <= unlockedLevel;
        const int best = bestScores[static_cast<std::size_t>(i)];

        QString text = QStringLiteral("第 %1 关 · %2").arg(level).arg(name);
        if (!unlocked) {
            text += QStringLiteral("（未解锁）");
        } else if (best > 0) {
            text += QStringLiteral("（最高 %1）").arg(best);
        } else {
            text += QStringLiteral("（最高 —）");
        }

        button->setText(text);
        button->setEnabled(unlocked);
        button->setProperty("unlocked", unlocked);
    }
}

void GameUi::showLoadout(const Level *level, const DeliveryTask *task)
{
    hideBubble();
    m_hintTimer->stop();
    m_hintBar->hide();
    hideAllPanels();
    setHudVisible(false);

    m_loadoutStarted = task->started();
    m_lastLoadoutSelection = -1;
    m_loadoutTitle->setText(QStringLiteral("装载信件 · %1").arg(level->name()));

    rebuildLoadoutRows(level, task);

    const QString stats = QStringLiteral("剩余 %1 秒 · 携带 %2/%3 · 送达 %4/%3")
                              .arg(qMax(0, static_cast<int>(qCeil(task->remainingTime()))))
                              .arg(task->carriedCount())
                              .arg(GameConstants::MaxLetters)
                              .arg(task->deliveredCount());
    if (m_loadoutGuide != nullptr) {
        m_loadoutGuide->setText(m_loadoutStarted
            ? QStringLiteral("勾选待取信 → 点“补装并出发”；或点“继续飞行”返回\n补装不重置剩余时间")
            : QStringLiteral("勾选 1～3 封信 → 点“出发”\n"
                             "鼠标点信件栏选信，飞到同名邮箱旁按 Q 投信\n"
                             "三封送达后飞回邮局"));
    }
    m_loadoutInfo->setText(m_loadoutStarted
        ? stats + QStringLiteral("\n补装不会重置剩余时间。")
        : stats + QStringLiteral("\n带得越多飞得越吃力；落地的信靠近会自动拾回。"));

    m_loadoutSubmit->setText(m_loadoutStarted
                                 ? QStringLiteral("补装并出发")
                                 : QStringLiteral("出发"));
    m_loadoutContinue->setVisible(m_loadoutStarted);
    updateLoadoutButtons();

    m_loadoutPanel->show();
    relayout();
}

void GameUi::showStatusBar(int score, qreal remainingTime, int carriedCount,
                           bool hasStoredWind, const QString &targetAddress,
                           int deliveredCount)
{
    hideAllPanels();
    setHudVisible(true);
    if (!m_hintTimer->isActive()) {
        m_hintBar->hide();
    }

    m_windIcon->setPixmap(
        m_resources->pixmap(hasStoredWind
                                ? QStringLiteral(":/assets/ui/icon_wind_stored.png")
                                : QStringLiteral(":/assets/ui/icon_wind_empty.png"))
            .scaled(24, 24, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    m_windIcon->setProperty("windStored", hasStoredWind);
    m_windIcon->setToolTip(hasStoredWind
                               ? QStringLiteral("已储存风力：按 E 释放临时上升气流")
                               : QStringLiteral("未储存风力：靠近风源时自动收集"));
    if (m_windLabel != nullptr) {
        m_windLabel->setText(hasStoredWind ? QStringLiteral("风 1/1（E 放风）")
                                           : QStringLiteral("风 0/1（E 放风）"));
    }

    m_scoreLabel->setText(QStringLiteral("得分 %1").arg(score));
    m_timeLabel->setText(QStringLiteral("剩余 %1s")
                             .arg(qMax(0, static_cast<int>(qCeil(remainingTime)))));
    m_carriedLabel->setText(QStringLiteral("携带 %1/%2")
                                .arg(carriedCount)
                                .arg(GameConstants::MaxLetters));
    m_deliveredLabel->setText(QStringLiteral("送达 %1/%2")
                                  .arg(deliveredCount)
                                  .arg(GameConstants::MaxLetters));

    if (deliveredCount >= GameConstants::MaxLetters) {
        m_targetLabel->setText(QStringLiteral("目标：飞回邮局"));
    } else if (targetAddress.isEmpty()) {
        m_targetLabel->setText(QStringLiteral("目标：—"));
    } else {
        m_targetLabel->setText(QStringLiteral("目标：%1 邮箱（Q 投信）").arg(targetAddress));
    }
}

void GameUi::setLetterBar(const QStringList &ids, const QList<LetterState> &states,
                          const QString &selectedLetterId)
{
    if (m_letterBar == nullptr) {
        return;
    }
    m_letterChipIds = ids;
    m_hasLetterBarData = !ids.isEmpty();
    for (int i = 0; i < m_letterChips.size(); ++i) {
        QLabel *chip = m_letterChips.at(i);
        if (chip == nullptr) {
            continue;
        }
        if (i >= ids.size() || i >= states.size()) {
            chip->setText(QString());
            chip->hide();
            continue;
        }
        const QString id = ids.at(i);
        const LetterState state = states.at(i);
        const bool selected = state == LetterState::Carried && id == selectedLetterId;
        const bool selectable = state == LetterState::Carried;
        chip->setText(QStringLiteral("%1 · %2%3")
                          .arg(id, letterStateText(state),
                               selected ? QStringLiteral("（当前）") : QString()));
        chip->setProperty("letterId", id);
        chip->setProperty("letterState", static_cast<int>(state));
        chip->setProperty("selected", selected);
        chip->setCursor(selectable ? Qt::PointingHandCursor : Qt::ArrowCursor);
        chip->setToolTip(selectable
                             ? QStringLiteral("点击切换为当前投递信件")
                             : QStringLiteral("仅携带中的信件可通过鼠标切换"));
        chip->setStyleSheet(QStringLiteral(
                                "QLabel { color: %1; border: %2; border-radius: 8px; "
                                "padding: 3px 10px; font-size: 13px; background-color: %3; }")
                                .arg(letterColor(id),
                                     selected ? QStringLiteral("2px solid #ffd873")
                                              : QStringLiteral("1px solid rgba(255,255,255,70)"),
                                     selected ? QStringLiteral("rgba(255,216,115,45)")
                                              : QStringLiteral("rgba(255,255,255,18)")));
        chip->show();
    }
    if (m_letterBar != nullptr) {
        m_letterBar->setVisible(m_hasLetterBarData && m_hudBar != nullptr && m_hudBar->isVisible());
    }
}

void GameUi::setPickupAvailable(bool available)
{
    m_pickupAvailable = available;
    if (m_pickupButton != nullptr) {
        m_pickupButton->setVisible(available && m_hudBar != nullptr && m_hudBar->isVisible());
    }
}

void GameUi::setArrowTarget(const QPointF &worldTarget, bool visible, bool returnHome)
{
    m_arrowWorldTarget = worldTarget;
    m_arrowTargetValid = visible;
    m_arrowReturnHome = returnHome;
    updateArrow();
}

void GameUi::updateArrow()
{
    if (m_arrow == nullptr || m_view == nullptr || m_overlay == nullptr || m_centerArea == nullptr) {
        return;
    }
    m_arrow->setGeometry(m_centerArea->geometry());
    if (!m_arrowTargetValid || !m_hudBar->isVisible()) {
        m_arrow->hide();
        return;
    }

    const QRectF areaRect(m_arrow->rect());
    if (areaRect.isEmpty()) {
        return;
    }
    const QPointF viewportTarget = m_view->mapFromScene(m_arrowWorldTarget);
    const QPointF overlayTarget = QPointF(m_view->viewport()->mapTo(m_view, viewportTarget.toPoint()))
        - QPointF(m_overlay->pos());
    const QPointF arrowTopLeft(m_arrow->geometry().topLeft());
    const QPointF localTarget = overlayTarget - arrowTopLeft;

    const QRectF visibleRect = areaRect.adjusted(28.0, 18.0, -28.0, -18.0);
    if (visibleRect.contains(localTarget)) {
        m_arrow->hide();
        return;
    }

    const QPointF center = areaRect.center();
    QPointF direction = localTarget - center;
    if (direction.manhattanLength() < 1.0) {
        m_arrow->hide();
        return;
    }
    const qreal angle = qAtan2(direction.y(), direction.x());

    qreal tx = 1e9;
    qreal ty = 1e9;
    if (direction.x() > 0.0001) {
        tx = (visibleRect.right() - center.x()) / direction.x();
    } else if (direction.x() < -0.0001) {
        tx = (visibleRect.left() - center.x()) / direction.x();
    }
    if (direction.y() > 0.0001) {
        ty = (visibleRect.bottom() - center.y()) / direction.y();
    } else if (direction.y() < -0.0001) {
        ty = (visibleRect.top() - center.y()) / direction.y();
    }
    const qreal t = qMin(tx, ty);
    if (t <= 0.0 || t > 1e8) {
        m_arrow->hide();
        return;
    }
    const QPointF arrowCenter = center + direction * t;
    m_arrow->setArrow(arrowCenter, angle, m_arrowReturnHome);
    m_arrow->show();
    m_arrow->raise();
    m_arrow->stackUnder(m_centerArea);
}

void GameUi::showPause()
{
    hideBubble();
    hideAllPanels();
    // 暂停页自带已送达/剩余时间信息；隐藏顶栏可在小窗口下给面板留出足够高度。
    setHudVisible(false);
    m_hintTimer->stop();
    m_hintBar->hide();

    if (m_task != nullptr) {
        m_pauseInfo->setText(QStringLiteral("已送达 %1/%2 · 剩余 %3 秒")
                                 .arg(m_task->deliveredCount())
                                 .arg(GameConstants::MaxLetters)
                                 .arg(qMax(0, static_cast<int>(qCeil(m_task->remainingTime())))));
    } else {
        m_pauseInfo->clear();
    }
    if (m_pauseTea != nullptr) {
        m_pauseTea->hide();
    }
    if (m_pauseCountLabel != nullptr) {
        m_pauseCountLabel->clear();
    }

    m_pausePanel->show();
    relayout();
}

void GameUi::setPauseCount(int count)
{
    if (m_pauseCountLabel != nullptr) {
        m_pauseCountLabel->setText(QStringLiteral("本关本次会话累计主动暂停：%1 次").arg(count));
    }
}

void GameUi::setPauseTeaVisible(bool visible)
{
    if (m_pauseTea != nullptr) {
        m_pauseTea->setVisible(visible);
    }
}

void GameUi::showResult(bool success, int score, const QString &reason,
                        const QString &details, bool hasNextLevel)
{
    hideBubble();
    m_hintTimer->stop();
    m_hintBar->hide();
    hideAllPanels();
    setHudVisible(false);

    m_resultTitle->setText(success ? QStringLiteral("配送成功") : QStringLiteral("配送失败"));
    m_resultTitle->setStyleSheet(QStringLiteral("font-size: 34px; font-weight: 700; color: %1;")
                                     .arg(success ? QStringLiteral("#a8e6b0")
                                                  : QStringLiteral("#ff9e9e")));
    m_resultReason->setText(reason);
    m_resultDetails->setText(details);
    m_resultDetails->setVisible(!details.isEmpty());
    m_resultScore->setText(success
                               ? QStringLiteral("本次得分：%1").arg(score)
                               : QString());
    m_resultScore->setVisible(success);
    m_resultNextButton->setVisible(success && hasNextLevel);

    m_resultPanel->show();
    relayout();
}

void GameUi::showHint(const QString &text)
{
    m_hintLabel->setText(text);
    m_hintBar->show();
    m_hintTimer->start(2000);
}

void GameUi::showFeedback(const QString &eggCode, const QString &text)
{
    if (m_bubble == nullptr) {
        return;
    }
    m_bubble->setProperty("eggCode", eggCode);
    m_bubble->setText(text);

    QFrame *pagePanel = nullptr;
    if (m_loadoutPanel != nullptr && m_loadoutPanel->isVisible()) {
        pagePanel = m_loadoutPanel;
    } else if (m_pausePanel != nullptr && m_pausePanel->isVisible()) {
        pagePanel = m_pausePanel;
    } else if (m_resultPanel != nullptr && m_resultPanel->isVisible()) {
        pagePanel = m_resultPanel;
    }

    if (pagePanel != nullptr && pagePanel->layout() != nullptr) {
        QLayout *oldLayout = m_bubble->parentWidget() != nullptr
                                 ? m_bubble->parentWidget()->layout()
                                 : nullptr;
        if (oldLayout != nullptr && oldLayout != pagePanel->layout()) {
            oldLayout->removeWidget(m_bubble);
        }
        if (m_bubble->parentWidget() != pagePanel) {
            m_bubble->setParent(pagePanel);
        }
        m_bubble->setProperty("pageBubble", true);
        m_bubble->style()->unpolish(m_bubble);
        m_bubble->style()->polish(m_bubble);
        if (pagePanel->layout()->indexOf(m_bubble) < 0) {
            if (auto *column = qobject_cast<QVBoxLayout *>(pagePanel->layout());
                column != nullptr) {
                column->insertWidget(0, m_bubble);
            } else {
                pagePanel->layout()->addWidget(m_bubble);
            }
        }
        m_bubble->show();
        pagePanel->layout()->activate();
    } else {
        QLayout *oldLayout = m_bubble->parentWidget() != nullptr
                                 ? m_bubble->parentWidget()->layout()
                                 : nullptr;
        if (oldLayout != nullptr) {
            oldLayout->removeWidget(m_bubble);
        }
        if (m_bubble->parentWidget() != m_overlay) {
            m_bubble->setParent(m_overlay);
        }
        m_bubble->setProperty("pageBubble", false);
        m_bubble->style()->unpolish(m_bubble);
        m_bubble->style()->polish(m_bubble);
        m_bubble->show();
        m_bubble->raise();
        relayout();
    }
    if (m_bubbleTimer != nullptr) {
        m_bubbleTimer->start(2000);
    }
}

bool GameUi::isHintVisible() const
{
    return m_hintBar != nullptr && m_hintBar->isVisible();
}

void GameUi::hideBubble()
{
    if (m_bubbleTimer != nullptr) {
        m_bubbleTimer->stop();
    }
    if (m_bubble != nullptr) {
        QLayout *layout = m_bubble->parentWidget() != nullptr
                              ? m_bubble->parentWidget()->layout()
                              : nullptr;
        if (layout != nullptr) {
            layout->removeWidget(m_bubble);
        }
        if (m_overlay != nullptr && m_bubble->parentWidget() != m_overlay) {
            m_bubble->setParent(m_overlay);
        }
        m_bubble->hide();
        m_bubble->clear();
        m_bubble->setProperty("eggCode", QVariant());
        m_bubble->setProperty("pageBubble", false);
        m_bubble->style()->unpolish(m_bubble);
        m_bubble->style()->polish(m_bubble);
    }
}

void GameUi::showError(const QString &text)
{
    m_menuMessage->setText(text);
    m_menuMessage->show();
}

void GameUi::clearOverlays()
{
    hideBubble();
    m_hintTimer->stop();
    m_hintBar->hide();
    if (m_arrow != nullptr) {
        m_arrowTargetValid = false;
        m_arrow->hide();
    }
    if (m_letterBar != nullptr) {
        m_letterBar->hide();
    }
    if (m_pickupButton != nullptr) {
        m_pickupButton->hide();
    }
    hideAllPanels();
    setHudVisible(false);
}

bool GameUi::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_view->viewport() && event->type() == QEvent::Resize) {
        relayout();
    } else if (event->type() == QEvent::MouseButtonRelease) {
        const int index = m_letterChips.indexOf(qobject_cast<QLabel *>(watched));
        if (index >= 0) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (mouseEvent->button() == Qt::LeftButton) {
                auto *chip = m_letterChips.at(index);
                if (chip->property("letterState").toInt() == static_cast<int>(LetterState::Carried)
                    && index < m_letterChipIds.size()) {
                    if (m_audio != nullptr) {
                        m_audio->play(QStringLiteral("ui_click"));
                    }
                    emit letterSelected(m_letterChipIds.at(index));
                }
            }
            return true;
        }
    }
    return QObject::eventFilter(watched, event);
}

void GameUi::rebuildLoadoutRows(const Level *level, const DeliveryTask *task)
{
    clearLayout(m_loadoutListLayout);
    m_loadoutChecks.clear();
    m_loadoutCheckIds.clear();

    for (const auto &letter : task->letters()) {
        auto *row = new QWidget;
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(8, 6, 8, 6);
        rowLayout->setSpacing(10);

        auto *icon = new QLabel;
        icon->setFixedSize(32, 22);
        icon->setAlignment(Qt::AlignCenter);
        icon->setPixmap(m_resources->pixmap(letterResourcePath(letter->id()))
                            .scaled(32, 22, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        rowLayout->addWidget(icon);

        auto *name = new QLabel(letterDisplayName(letter->id()));
        name->setStyleSheet(QStringLiteral("color: %1; font-weight: 600;").arg(letterColor(letter->id())));
        rowLayout->addWidget(name);

        QString destinationHint;
        if (level != nullptr) {
            const Mailbox *mailbox = level->mailbox(letter->targetAddress());
            if (mailbox != nullptr) {
                destinationHint = mailbox->hint();
            }
        }
        if (destinationHint.isEmpty()) {
            destinationHint = QStringLiteral("邮箱 %1").arg(letter->targetAddress());
        }
        auto *hintLabel = new QLabel(QStringLiteral("→ %1").arg(destinationHint));
        hintLabel->setWordWrap(true);
        rowLayout->addWidget(hintLabel, 1);
        rowLayout->addStretch(0);

        if (letter->state() == LetterState::PendingPickup) {
            auto *check = new QCheckBox(QStringLiteral("装载"));
            check->setFocusPolicy(Qt::NoFocus);
            connect(check, &QCheckBox::toggled, this, [this]() {
                if (m_audio != nullptr) {
                    m_audio->play(QStringLiteral("ui_click"));
                }
                updateLoadoutButtons();
            });
            rowLayout->addWidget(check);
            m_loadoutChecks.append(check);
            m_loadoutCheckIds.append(letter->id());
        } else {
            auto *stateLabel = new QLabel(letterStateText(letter->state()));
            stateLabel->setMinimumWidth(64);
            stateLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            rowLayout->addWidget(stateLabel);
        }

        m_loadoutListLayout->addWidget(row);
    }

    updateLoadoutButtons();
}

void GameUi::updateLoadoutButtons()
{
    int selected = 0;
    for (const QCheckBox *check : m_loadoutChecks) {
        if (check->isChecked()) {
            ++selected;
        }
    }
    m_loadoutSubmit->setEnabled(selected > 0);
    if (selected != m_lastLoadoutSelection) {
        m_lastLoadoutSelection = selected;
        emit loadoutSelectionChanged(selected);
    }
}

void GameUi::clearLayout(QLayout *layout)
{
    while (QLayoutItem *item = layout->takeAt(0)) {
        if (QWidget *widget = item->widget()) {
            delete widget;
        }
        delete item;
    }
}

void GameUi::hideAllPanels()
{
    if (m_menuPanel != nullptr) {
        m_menuPanel->hide();
    }
    if (m_menuBackdrop != nullptr) {
        m_menuBackdrop->hide();
    }
    if (m_loadoutPanel != nullptr) {
        m_loadoutPanel->hide();
    }
    if (m_pausePanel != nullptr) {
        m_pausePanel->hide();
    }
    if (m_resultPanel != nullptr) {
        m_resultPanel->hide();
    }
    if (m_helpPanel != nullptr) {
        m_helpPanel->hide();
    }
}

void GameUi::setHudVisible(bool visible)
{
    if (m_hudBar != nullptr) {
        m_hudBar->setVisible(visible);
    }
    if (m_hintBar != nullptr) {
        m_hintBar->setVisible(visible);
    }
    if (m_letterBar != nullptr) {
        m_letterBar->setVisible(visible && m_hasLetterBarData);
    }
    if (m_pickupButton != nullptr) {
        m_pickupButton->setVisible(visible && m_pickupAvailable);
    }
    if (!visible && m_arrow != nullptr) {
        m_arrow->hide();
    }
}

void GameUi::relayout()
{
    if (m_overlay == nullptr || m_view == nullptr) {
        return;
    }
    m_overlay->setGeometry(m_view->viewport()->geometry());
    if (m_menuBackdrop != nullptr) {
        m_menuBackdrop->setGeometry(m_overlay->rect());
        m_menuBackdrop->lower();
    }
    if (m_overlay->layout() != nullptr) {
        m_overlay->layout()->activate();
    }
    if (m_arrow != nullptr && m_centerArea != nullptr) {
        m_arrow->setGeometry(m_centerArea->geometry());
        updateArrow();
    }
    if (m_bubble != nullptr && m_bubble->parentWidget() == m_overlay) {
        const int width = qMin(420, qMax(280, m_overlay->width() - 48));
        int bubbleY = 64;
        if (m_letterBar != nullptr && m_letterBar->isVisible()) {
            bubbleY = qMax(bubbleY, m_letterBar->geometry().bottom() + 8);
        }
        m_bubble->setGeometry((m_overlay->width() - width) / 2, bubbleY, width, 86);
        if (m_bubble->isVisible()) {
            m_bubble->raise();
        }
    }
    m_overlay->raise();
}

void GameUi::clearWorld()
{
    if (m_scene != nullptr) {
        for (QGraphicsItem *item : m_worldItems) {
            if (item->scene() == m_scene) {
                m_scene->removeItem(item);
            }
            delete item;
        }
    } else {
        for (QGraphicsItem *item : m_worldItems) {
            delete item;
        }
    }

    m_worldItems.clear();
    m_letterItems.clear();
    m_mailboxItems.clear();
    m_windSourceItems.clear();
    m_birdItem = nullptr;
    m_birdGlowItem = nullptr;
    m_tempWindFieldItem = nullptr;
    m_birdPose.clear();
    m_level = nullptr;
    m_task = nullptr;
    m_bird = nullptr;
    if (m_arrow != nullptr) {
        m_arrowTargetValid = false;
        m_arrow->hide();
    }
}

void GameUi::syncWorld(const Level *level, const DeliveryTask *task, const Bird *bird,
                       const WindField *tempWindField)
{
    if (level == nullptr || task == nullptr || bird == nullptr) {
        clearWorld();
        return;
    }

    if (m_level != level || m_task != task || m_bird != bird) {
        clearWorld();
        buildWorld(level, task, bird, tempWindField);
    }
    updateWorld(level, task, bird, tempWindField);
}

void GameUi::buildWorld(const Level *level, const DeliveryTask *task, const Bird *bird,
                        const WindField *tempWindField)
{
    if (m_scene == nullptr) {
        return;
    }

    m_level = level;
    m_task = task;
    m_bird = bird;

    const QRectF worldRect(0.0, 0.0, level->worldWidth(), level->worldHeight());
    QString backgroundPath = QStringLiteral(":/assets/level/bg_level_%1.png").arg(level->levelId());
    addWorldItem(createPixmapItem(m_resources->pixmap(backgroundPath), worldRect, -100.0));

    const QString fixedFieldPath = QStringLiteral(":/assets/wind/wind_field_fixed.png");
    for (const auto &source : level->windSources()) {
        addWorldItem(createCenteredPixmapItem(m_resources->pixmap(fixedFieldPath),
                                              source->fixedField().center(), -90.0));
    }

    m_tempWindFieldItem = createCenteredPixmapItem(
        m_resources->pixmap(QStringLiteral(":/assets/wind/wind_field_temp.png")),
        QPointF(0.0, 0.0), -89.0);
    addWorldItem(m_tempWindFieldItem);
    m_tempWindFieldItem->hide();

    addWorldItem(createPixmapItem(m_resources->pixmap(QStringLiteral(":/assets/level/post_office_zone.png")),
                                  level->postOfficeArea(), -20.0));

    const QString hardTilePath = QStringLiteral(":/assets/level/obstacle_hard_tile.png");
    const QString safeTopPath = QStringLiteral(":/assets/level/obstacle_safe_top.png");
    const QPixmap hardTile = m_resources->pixmap(hardTilePath);
    const QPixmap safeTop = m_resources->pixmap(safeTopPath);
    for (const auto &obstacle : level->obstacles()) {
        const QRectF bounds = obstacle->bounds();
        // 障碍贴图保持原始宽高比等比放大并居中裁切，不再横向/纵向拉伸。
        // 超大的石墙按同一比例平铺，避免把贴图放大到几十倍后糊成一片。
        const qreal coverScale = hardTile.isNull()
            ? 0.0
            : qMax(bounds.width() / hardTile.width(), bounds.height() / hardTile.height());
        if (coverScale > 2.0) {
            QGraphicsRectItem *tiled = new QGraphicsRectItem(QRectF(0.0, 0.0, bounds.width(), bounds.height()));
            const QPixmap tile = hardTile.scaled(hardTile.size() * 0.8,
                                                 Qt::KeepAspectRatio,
                                                 Qt::SmoothTransformation);
            tiled->setPos(bounds.topLeft());
            tiled->setPen(Qt::NoPen);
            tiled->setBrush(QBrush(tile));
            tiled->setZValue(-15.0);
            addWorldItem(tiled);
        } else {
            addWorldItem(createProportionalPixmapItem(hardTile, bounds, -15.0));
        }
        if (obstacle->topSafe()) {
            const QRectF topRect(bounds.left(),
                                 bounds.top(),
                                 bounds.width(),
                                 GameConstants::SafeTopHeight);
            addWorldItem(createProportionalPixmapItem(safeTop, topRect, -14.0));
        }
    }

    const QString recoveryPath = QStringLiteral(":/assets/level/recovery_point.png");
    const auto recoveryPoints = level->recoveryPoints();
    for (auto it = recoveryPoints.constBegin(); it != recoveryPoints.constEnd(); ++it) {
        const QPointF point = it.value();
        const QRectF rect(point.x() - GameConstants::RecoveryPointWidth / 2.0,
                          point.y() - GameConstants::RecoveryPointHeight,
                          GameConstants::RecoveryPointWidth,
                          GameConstants::RecoveryPointHeight);
        addWorldItem(createPixmapItem(m_resources->pixmap(recoveryPath), rect, -10.0));
    }

    for (const auto &mailbox : level->mailboxes()) {
        const QPixmap pixmap = mailboxPixmap(mailbox->address(), mailbox->isReceived());
        auto *item = new QGraphicsPixmapItem(pixmap);
        // 底边对齐收件区底边，保持等比例显示；判定数据仍是 48×36 收件区。
        item->setOffset(-pixmap.width() / 2.0, -pixmap.height());
        item->setPos(mailbox->receiveArea().center().x(), mailbox->receiveArea().bottom());
        item->setZValue(-5.0);
        addWorldItem(item);
        m_mailboxItems.insert(mailbox->address(), item);
    }

    const QString availableSourcePath = QStringLiteral(":/assets/wind/wind_source_available.png");
    for (const auto &source : level->windSources()) {
        QGraphicsPixmapItem *item = createCenteredPixmapItem(
            m_resources->pixmap(availableSourcePath), source->markerPosition(), -3.0);
        addWorldItem(item);
        m_windSourceItems.insert(source->id(), item);
    }

    for (const auto &letter : task->letters()) {
        QGraphicsPixmapItem *item = createCenteredPixmapItem(
            letterPixmap(letter->id()), QPointF(0.0, 0.0), 0.0);
        addWorldItem(item);
        item->hide();
        m_letterItems.insert(letter->id(), item);
    }

    m_birdGlowItem = createCenteredPixmapItem(birdPixmap(QStringLiteral("wind_glow")),
                                              bird->position(), 9.0);
    addWorldItem(m_birdGlowItem);
    m_birdGlowItem->hide();

    m_birdPose = QStringLiteral("idle");
    m_birdItem = createCenteredPixmapItem(birdPixmap(m_birdPose), bird->position(), 10.0);
    addWorldItem(m_birdItem);

    if (tempWindField != nullptr && !tempWindField->isExpired()) {
        m_tempWindFieldItem->setPos(tempWindField->center());
        m_tempWindFieldItem->show();
    }
}

void GameUi::updateWorld(const Level *level, const DeliveryTask *task, const Bird *bird,
                         const WindField *tempWindField)
{
    Q_UNUSED(level);

    for (const auto &letter : task->letters()) {
        QGraphicsPixmapItem *item = m_letterItems.value(letter->id(), nullptr);
        if (item == nullptr) {
            continue;
        }
        const bool visible = letter->state() == LetterState::InFlight
            || letter->state() == LetterState::Landed;
        item->setVisible(visible);
        if (visible) {
            item->setPos(letter->position());
            item->setOpacity(letter->state() == LetterState::Landed ? 0.85 : 1.0);
        }
    }

    if (m_birdItem != nullptr) {
        const QString pose = [&bird]() -> QString {
            if (bird->flapCooldown() > 0.04) {
                return QStringLiteral("flap_up");
            }
            if (qAbs(bird->velocity().x()) < 0.5 && qAbs(bird->velocity().y()) < 0.5) {
                return QStringLiteral("idle");
            }
            if (bird->velocity().y() > 50.0) {
                return QStringLiteral("flap_down");
            }
            return QStringLiteral("glide");
        }();

        if (m_birdPose != pose) {
            m_birdPose = pose;
            const QPixmap pixmap = birdPixmap(pose);
            m_birdItem->setPixmap(pixmap);
            m_birdItem->setOffset(-pixmap.width() / 2.0, -pixmap.height() / 2.0);
        }
        m_birdItem->setVisible(true);
        m_birdItem->setPos(bird->position());
        m_birdItem->setTransform(QTransform::fromScale(bird->direction(), 1.0));

        if (m_birdGlowItem != nullptr) {
            m_birdGlowItem->setVisible(bird->hasStoredWind());
            m_birdGlowItem->setPos(bird->position());
            m_birdGlowItem->setTransform(QTransform::fromScale(bird->direction(), 1.0));
        }
    }

    if (m_tempWindFieldItem != nullptr) {
        const bool visible = tempWindField != nullptr && !tempWindField->isExpired();
        m_tempWindFieldItem->setVisible(visible);
        if (visible) {
            m_tempWindFieldItem->setPos(tempWindField->center());
        }
    }

    if (m_level != nullptr) {
        const QString availablePath = QStringLiteral(":/assets/wind/wind_source_available.png");
        const QString cooldownPath = QStringLiteral(":/assets/wind/wind_source_cooldown.png");
        for (const auto &source : m_level->windSources()) {
            QGraphicsPixmapItem *item = m_windSourceItems.value(source->id(), nullptr);
            if (item == nullptr) {
                continue;
            }
            item->setPixmap(m_resources->pixmap(source->isAvailable() ? availablePath : cooldownPath));
        }

        for (const auto &mailbox : m_level->mailboxes()) {
            QGraphicsPixmapItem *item = m_mailboxItems.value(mailbox->address(), nullptr);
            if (item == nullptr) {
                continue;
            }
            const QPixmap pixmap = mailboxPixmap(mailbox->address(), mailbox->isReceived());
            item->setPixmap(pixmap);
            item->setOffset(-pixmap.width() / 2.0, -pixmap.height());
        }
    }
}

QPixmap GameUi::birdPixmap(const QString &pose) const
{
    const QPixmap source = m_resources->pixmap(
        QStringLiteral(":/assets/bird/bird_%1.png").arg(pose));
    const QPixmap scaled = source.scaled(static_cast<int>(GameConstants::BirdDisplayWidth),
                                         static_cast<int>(GameConstants::BirdDisplayHeight),
                                         Qt::KeepAspectRatio,
                                         Qt::SmoothTransformation);
    if (scaled.isNull() || pose == QStringLiteral("wind_glow")) {
        return scaled;
    }

    // The playtest feedback asked for a bird that reads clearly against the
    // painted backgrounds. Keep the clean HD art but add a thin dark contour
    // so it separates from bright sky, grass and the post office.
    const int margin = 3;
    QPixmap silhouette(scaled.size());
    silhouette.fill(Qt::transparent);
    {
        QPainter painter(&silhouette);
        painter.drawPixmap(0, 0, scaled);
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(silhouette.rect(), QColor(22, 34, 48, 170));
    }

    QPixmap result(scaled.size() + QSize(margin * 2, margin * 2));
    result.fill(Qt::transparent);
    QPainter painter(&result);
    for (int dx = -2; dx <= 2; dx += 2) {
        for (int dy = -2; dy <= 2; dy += 2) {
            if (dx == 0 && dy == 0) {
                continue;
            }
            painter.drawPixmap(margin + dx, margin + dy, silhouette);
        }
    }
    painter.drawPixmap(margin, margin, scaled);
    return result;
}

QPixmap GameUi::letterPixmap(const QString &id) const
{
    const QPixmap source = m_resources->pixmap(letterResourcePath(id));
    if (source.isNull()) {
        return source;
    }
    QPixmap scaled = source.scaled(static_cast<int>(GameConstants::LetterDisplayWidth),
                                   static_cast<int>(GameConstants::LetterDisplayHeight),
                                   Qt::KeepAspectRatio,
                                   Qt::SmoothTransformation);
    // 淡淡的深色描边让放大的信封在亮色天空和草地上都更容易辨认。
    const int margin = 2;
    QPixmap silhouette(scaled.size());
    silhouette.fill(Qt::transparent);
    {
        QPainter painter(&silhouette);
        painter.drawPixmap(0, 0, scaled);
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(silhouette.rect(), QColor(22, 34, 48, 150));
    }
    QPixmap result(scaled.size() + QSize(margin * 2, margin * 2));
    result.fill(Qt::transparent);
    QPainter painter(&result);
    for (int dx = -1; dx <= 1; ++dx) {
        for (int dy = -1; dy <= 1; ++dy) {
            if (dx == 0 && dy == 0) {
                continue;
            }
            painter.drawPixmap(margin + dx, margin + dy, silhouette);
        }
    }
    painter.drawPixmap(margin, margin, scaled);
    return result;
}

QPixmap GameUi::mailboxPixmap(const QString &address, bool received) const
{
    const QString path = QStringLiteral(":/assets/mailbox/mailbox_%1_%2.png")
                             .arg(address.toLower())
                             .arg(received ? QStringLiteral("received") : QStringLiteral("empty"));
    const QPixmap source = m_resources->pixmap(path);
    if (source.isNull()) {
        return source;
    }
    return source.scaled(static_cast<int>(GameConstants::MailboxDisplayWidth),
                         static_cast<int>(GameConstants::MailboxDisplayHeight),
                         Qt::KeepAspectRatio,
                         Qt::SmoothTransformation);
}

void GameUi::addWorldItem(QGraphicsItem *item)
{
    if (item == nullptr) {
        return;
    }
    if (m_scene == nullptr) {
        delete item;
        return;
    }
    m_scene->addItem(item);
    m_worldItems.append(item);
}

QGraphicsPixmapItem *GameUi::createPixmapItem(const QPixmap &pixmap,
                                               const QRectF &rect,
                                               qreal zValue) const
{
    QPixmap scaled = pixmap;
    if (scaled.size() != rect.size().toSize()) {
        scaled = scaled.scaled(rect.size().toSize(),
                               Qt::IgnoreAspectRatio,
                               Qt::SmoothTransformation);
    }
    auto *item = new QGraphicsPixmapItem(scaled);
    item->setPos(rect.topLeft());
    item->setZValue(zValue);
    return item;
}

QGraphicsPixmapItem *GameUi::createProportionalPixmapItem(const QPixmap &pixmap,
                                                          const QRectF &rect,
                                                          qreal zValue) const
{
    auto *item = new QGraphicsPixmapItem();
    item->setPos(rect.topLeft());
    item->setZValue(zValue);
    if (pixmap.isNull() || rect.width() <= 0.0 || rect.height() <= 0.0) {
        return item;
    }
    const QSize target = rect.size().toSize();
    const QPixmap scaled = pixmap.scaled(target,
                                         Qt::KeepAspectRatioByExpanding,
                                         Qt::SmoothTransformation);
    const int cropX = qMax(0, (scaled.width() - target.width()) / 2);
    const int cropY = qMax(0, (scaled.height() - target.height()) / 2);
    item->setPixmap(scaled.copy(cropX, cropY, target.width(), target.height()));
    return item;
}

QGraphicsPixmapItem *GameUi::createCenteredPixmapItem(const QPixmap &pixmap,
                                                       const QPointF &position,
                                                       qreal zValue) const
{
    auto *item = new QGraphicsPixmapItem(pixmap);
    item->setOffset(-pixmap.width() / 2.0, -pixmap.height() / 2.0);
    item->setPos(position);
    item->setZValue(zValue);
    return item;
}
