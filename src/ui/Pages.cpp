#include "Pages.h"
#include "BubbleWidget.h"
#include <QCheckBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QResizeEvent>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <utility>

namespace fb {

namespace {

const char *kPagesStyle = R"QSS(
QWidget { font-family: "Microsoft YaHei UI", "Microsoft YaHei", sans-serif; }
QFrame#panel {
    background-color: rgba(255, 249, 239, 247);
    border: 2px solid #e6c9a2;
    border-radius: 22px;
}
QLabel#title { color: #4a2c16; font-size: 38px; font-weight: 800; }
QLabel#levelTitle { color: #4a2c16; font-size: 26px; font-weight: 800; }
QLabel#subtitle { color: #7c5a3a; font-size: 17px; }
QLabel#body { color: #4f3520; font-size: 17px; }
QLabel#note { color: #8a6642; font-size: 16px; }
QLabel#count { color: #b4571f; font-size: 17px; font-weight: 700; }
QLabel#record { color: #b4571f; font-size: 17px; font-weight: 800; }
QPushButton {
    border-radius: 12px;
    padding: 9px 20px;
    font-size: 17px;
    font-weight: 700;
    min-height: 26px;
}
QPushButton#primary { background-color: #e07a2f; color: #fffaf2; }
QPushButton#primary:hover { background-color: #ef8c3f; }
QPushButton#primary:pressed { background-color: #c9681f; }
QPushButton#primary:disabled { background-color: #d9b998; color: #fff7ec; }
QPushButton#secondary { background-color: #f5e6d1; color: #6b4727; border: 1px solid #e0c39d; }
QPushButton#secondary:hover { background-color: #f9eedf; }
QPushButton#secondary:pressed { background-color: #ead7bc; }
QPushButton#levelCard {
    background-color: #fff7ea;
    border: 2px solid #e3c59e;
    border-radius: 16px;
    color: #5a3a1c;
    font-size: 17px;
    text-align: center;
    padding: 10px;
}
QPushButton#levelCard:hover { background-color: #fff0d8; border-color: #e07a2f; }
QPushButton#levelCard:disabled { background-color: #efe4d4; color: #a8937c; border-color: #ddcdb8; }
QPushButton#letterCard {
    background-color: #fff7ea;
    border: 2px solid #e3c59e;
    border-radius: 14px;
    color: #5a3a1c;
    font-size: 16px;
    text-align: left;
    padding: 10px 14px;
    min-height: 44px;
}
QPushButton#letterCard:checked { border: 2px solid #e07a2f; background-color: #ffe8c6; }
QCheckBox { color: #4f3520; font-size: 17px; spacing: 8px; }
QCheckBox::indicator { width: 22px; height: 22px; }
)QSS";

QString formatTime(double seconds)
{
    const int total = qMax(0, int(seconds));
    return QStringLiteral("%1:%2").arg(total / 60, 2, 10, QLatin1Char('0'))
        .arg(total % 60, 2, 10, QLatin1Char('0'));
}

} // namespace

Pages::Pages(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setStyleSheet(QString::fromLatin1(kPagesStyle));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    m_stack = new QStackedWidget(this);
    m_stack->setAttribute(Qt::WA_TranslucentBackground);
    m_stack->setStyleSheet(QStringLiteral("QStackedWidget { background: transparent; }"));
    layout->addWidget(m_stack);

    m_home = buildHome();
    m_help = buildHelp();
    m_loadout = buildLoadout();
    m_pause = buildPause();
    m_failure = buildFailure();
    m_success = buildSuccess();
    for (QWidget *w : {m_home, m_help, m_loadout, m_pause, m_failure, m_success})
        m_stack->addWidget(w);

    m_bubble = new BubbleWidget(this);
    m_bubble->raise();
    hide();
}

QFrame *Pages::makePanel(int width)
{
    auto *panel = new QFrame;
    panel->setObjectName(QStringLiteral("panel"));
    panel->setFixedWidth(width);
    return panel;
}

QLabel *Pages::makeLabel(const QString &objectName, const QString &text)
{
    auto *label = new QLabel(text);
    label->setObjectName(objectName);
    label->setAlignment(Qt::AlignCenter);
    label->setWordWrap(true);
    return label;
}

QPushButton *Pages::makeButton(const QString &text, bool secondary)
{
    auto *button = new QPushButton(text);
    button->setObjectName(secondary ? QStringLiteral("secondary") : QStringLiteral("primary"));
    button->setCursor(Qt::PointingHandCursor);
    connect(button, &QPushButton::clicked, this, &Pages::uiClick);
    return button;
}

QWidget *Pages::buildHome()
{
    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(20, 16, 20, 16);
    auto *panel = makePanel(800);
    outer->addWidget(panel, 0, Qt::AlignCenter);

    auto *v = new QVBoxLayout(panel);
    v->setContentsMargins(32, 22, 32, 22);
    v->setSpacing(10);

    v->addWidget(makeLabel(QStringLiteral("title"), QStringLiteral("候鸟邮局")));
    v->addWidget(makeLabel(QStringLiteral("subtitle"),
                           QStringLiteral("FlyBird · 乘风穿过邮路，把每一封信送到它该去的信箱")));

    auto *cards = new QHBoxLayout;
    cards->setSpacing(14);
    for (int i = 0; i < 3; ++i) {
        auto *card = new QPushButton;
        card->setObjectName(QStringLiteral("levelCard"));
        card->setFixedSize(222, 138);
        card->setCursor(Qt::PointingHandCursor);
        m_levelButtons.append(card);
        cards->addWidget(card);
        connect(card, &QPushButton::clicked, this, [this, i]() { emit levelSelected(i); });
    }
    v->addLayout(cards);

    auto *row = new QHBoxLayout;
    row->setSpacing(14);
    auto *help = makeButton(QStringLiteral("玩法说明"), true);
    m_soundCheck = new QCheckBox(QStringLiteral("音效：开"));
    m_soundCheck->setChecked(true);
    connect(m_soundCheck, &QCheckBox::toggled, this, [this](bool on) {
        m_soundCheck->setText(on ? QStringLiteral("音效：开") : QStringLiteral("音效：关"));
        emit soundToggled(on);
    });
    auto *quit = makeButton(QStringLiteral("退出游戏"), true);
    row->addStretch();
    row->addWidget(help);
    row->addWidget(m_soundCheck);
    row->addWidget(quit);
    row->addStretch();
    v->addLayout(row);
    connect(help, &QPushButton::clicked, this, &Pages::helpRequested);
    connect(quit, &QPushButton::clicked, this, &Pages::quitRequested);

    m_homeNote = makeLabel(QStringLiteral("note"));
    v->addWidget(m_homeNote);
    return page;
}

QWidget *Pages::buildHelp()
{
    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(20, 16, 20, 16);
    auto *panel = makePanel(760);
    outer->addWidget(panel, 0, Qt::AlignCenter);

    auto *v = new QVBoxLayout(panel);
    v->setContentsMargins(34, 22, 34, 22);
    v->setSpacing(10);
    v->addWidget(makeLabel(QStringLiteral("title"), QStringLiteral("玩法说明")));

    auto *body = makeLabel(QStringLiteral("body"));
    body->setAlignment(Qt::AlignLeft);
    body->setTextFormat(Qt::RichText);
    body->setText(QStringLiteral(
        "• <b>带得越多飞得越吃力</b>：携带 1～3 封信，上升更慢、下落更快。<br>"
        "• <b>信件可受风托起</b>：飞进风团自动储存 1 次风力，按 E 在鸟下方放出临时上升气流；"
        "固定气流区域一直存在。<br>"
        "• <b>投偏后可拾回</b>：信件落稳 0.5 秒后，鸟靠近到 48 像素内自动拾起；"
        "落在不可达表面或飞出世界时会移到回收台。<br>"
        "• <b>送完后返回邮局</b>：三封信全部送达后回到邮局，立刻结算成绩。<br>"
        "• <b>计时与计分</b>：初始 180 秒，撞到障碍扣 5 秒；成功得分为 300 + 剩余整秒数。<br><br>"
        "<b>按键</b>：A / D 左右飞行 · 空格 振翅（长按不连发） · Q 投出当前选中的信 · "
        "E 释放储存的风力 · P / Esc 暂停 · 鼠标点击顶部 A/B/C 信件栏切换投递对象 · "
        "结算页按 R 重试。<br>"
        "误投到错误邮箱不会送达也不扣分，请投到相同字母的信箱。"));
    v->addWidget(body);

    auto *back = makeButton(QStringLiteral("返回 (Esc)"));
    back->setFixedWidth(260);
    v->addWidget(back, 0, Qt::AlignCenter);
    connect(back, &QPushButton::clicked, this, &Pages::helpBackRequested);
    return page;
}

QWidget *Pages::buildLoadout()
{
    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(20, 16, 20, 16);
    auto *panel = makePanel(780);
    outer->addWidget(panel, 0, Qt::AlignCenter);

    auto *v = new QVBoxLayout(panel);
    v->setContentsMargins(32, 22, 32, 22);
    v->setSpacing(10);

    m_loadoutTitle = makeLabel(QStringLiteral("levelTitle"));
    v->addWidget(m_loadoutTitle);
    m_loadoutInfo = makeLabel(QStringLiteral("body"));
    m_loadoutInfo->setTextFormat(Qt::RichText);
    v->addWidget(m_loadoutInfo);

    m_letterRow = new QHBoxLayout;
    m_letterRow->setSpacing(10);
    v->addLayout(m_letterRow);

    m_loadoutCount = makeLabel(QStringLiteral("count"));
    v->addWidget(m_loadoutCount);
    m_loadoutFeeling = makeLabel(QStringLiteral("note"));
    v->addWidget(m_loadoutFeeling);

    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(12);
    m_loadoutBack = makeButton(QStringLiteral("返回 (Esc)"), true);
    m_loadoutStart = makeButton(QStringLiteral("出发"));
    buttons->addStretch();
    buttons->addWidget(m_loadoutBack);
    buttons->addWidget(m_loadoutStart);
    v->addLayout(buttons);

    connect(m_loadoutBack, &QPushButton::clicked, this, &Pages::loadoutBackRequested);
    connect(m_loadoutStart, &QPushButton::clicked, this, &Pages::loadoutStartRequested);
    return page;
}

QWidget *Pages::buildPause()
{
    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(20, 16, 20, 16);
    auto *panel = makePanel(520);
    outer->addWidget(panel, 0, Qt::AlignCenter);

    auto *v = new QVBoxLayout(panel);
    v->setContentsMargins(34, 22, 34, 22);
    v->setSpacing(10);
    v->addWidget(makeLabel(QStringLiteral("title"), QStringLiteral("暂停中")));
    v->addWidget(makeLabel(QStringLiteral("body"), QStringLiteral("游戏时间已暂停，信件与风场都停在原地。")));
    m_pauseInfo = makeLabel(QStringLiteral("note"));
    v->addWidget(m_pauseInfo);
    m_pauseTea = makeLabel(QStringLiteral("count"), QStringLiteral("☕ 茶歇时间"));
    m_pauseTea->hide();
    v->addWidget(m_pauseTea);

    auto *row1 = new QHBoxLayout;
    row1->setSpacing(10);
    auto *resume = makeButton(QStringLiteral("继续 (P / Esc)"));
    auto *retry = makeButton(QStringLiteral("重试本关"), true);
    row1->addWidget(resume);
    row1->addWidget(retry);
    v->addLayout(row1);

    auto *row2 = new QHBoxLayout;
    row2->setSpacing(10);
    auto *home = makeButton(QStringLiteral("返回主页"), true);
    auto *quit = makeButton(QStringLiteral("退出"), true);
    row2->addWidget(home);
    row2->addWidget(quit);
    v->addLayout(row2);

    v->addWidget(makeLabel(QStringLiteral("note"),
                           QStringLiteral("A/D 飞行 · 空格 振翅 · Q 投信 · E 放风 · P/Esc 暂停 · R 重试\n"
                                          "风团和落稳 0.5 秒后的信件会自动拾取")));
    connect(resume, &QPushButton::clicked, this, &Pages::pauseResumeRequested);
    connect(retry, &QPushButton::clicked, this, &Pages::pauseRetryRequested);
    connect(home, &QPushButton::clicked, this, &Pages::pauseHomeRequested);
    connect(quit, &QPushButton::clicked, this, &Pages::quitRequested);
    return page;
}

QWidget *Pages::buildFailure()
{
    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(20, 16, 20, 16);
    auto *panel = makePanel(520);
    outer->addWidget(panel, 0, Qt::AlignCenter);

    auto *v = new QVBoxLayout(panel);
    v->setContentsMargins(34, 24, 34, 24);
    v->setSpacing(12);
    v->addWidget(makeLabel(QStringLiteral("title"), QStringLiteral("时间用尽")));
    m_failureSummary = makeLabel(QStringLiteral("body"));
    m_failureSummary->setTextFormat(Qt::RichText);
    v->addWidget(m_failureSummary);
    v->addWidget(makeLabel(QStringLiteral("note"),
                           QStringLiteral("别灰心，整理一下行囊再出发（R 重新开始本关）。")));

    auto *row = new QHBoxLayout;
    row->setSpacing(10);
    auto *retry = makeButton(QStringLiteral("重试 (R)"));
    auto *home = makeButton(QStringLiteral("返回主页"), true);
    auto *quit = makeButton(QStringLiteral("退出"), true);
    row->addWidget(retry);
    row->addWidget(home);
    row->addWidget(quit);
    v->addLayout(row);
    connect(retry, &QPushButton::clicked, this, &Pages::failureRetryRequested);
    connect(home, &QPushButton::clicked, this, &Pages::failureHomeRequested);
    connect(quit, &QPushButton::clicked, this, &Pages::quitRequested);
    return page;
}

QWidget *Pages::buildSuccess()
{
    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(20, 16, 20, 16);
    auto *panel = makePanel(680);
    outer->addWidget(panel, 0, Qt::AlignCenter);

    auto *v = new QVBoxLayout(panel);
    v->setContentsMargins(34, 22, 34, 22);
    v->setSpacing(10);
    m_successTitle = makeLabel(QStringLiteral("title"), QStringLiteral("关卡完成"));
    v->addWidget(m_successTitle);
    m_successSummary = makeLabel(QStringLiteral("body"));
    m_successSummary->setTextFormat(Qt::RichText);
    v->addWidget(m_successSummary);
    m_successRecord = makeLabel(QStringLiteral("record"));
    v->addWidget(m_successRecord);

    auto *row = new QHBoxLayout;
    row->setSpacing(10);
    m_successNext = makeButton(QStringLiteral("下一关"));
    auto *retry = makeButton(QStringLiteral("重试"), true);
    auto *home = makeButton(QStringLiteral("返回主页"), true);
    auto *quit = makeButton(QStringLiteral("退出"), true);
    row->addWidget(m_successNext);
    row->addWidget(retry);
    row->addWidget(home);
    row->addWidget(quit);
    row->addStretch();
    v->addLayout(row);
    connect(m_successNext, &QPushButton::clicked, this, &Pages::successNextRequested);
    connect(retry, &QPushButton::clicked, this, &Pages::successRetryRequested);
    connect(home, &QPushButton::clicked, this, &Pages::successHomeRequested);
    connect(quit, &QPushButton::clicked, this, &Pages::quitRequested);
    return page;
}

void Pages::showPage(Page page)
{
    m_current = page;
    hideBubble();
    QWidget *target = nullptr;
    switch (page) {
    case Page::Home: target = m_home; break;
    case Page::Help: target = m_help; break;
    case Page::Loadout: target = m_loadout; break;
    case Page::Pause: target = m_pause; break;
    case Page::Failure: target = m_failure; break;
    case Page::Success: target = m_success; break;
    case Page::None: break;
    }
    if (!target) {
        hide();
        return;
    }
    m_stack->setCurrentWidget(target);
    show();
    raise();
    m_bubble->raise();
}

void Pages::setHome(int unlockedLevel, const QStringList &levelNames,
                    const QVector<int> &bestScores)
{
    for (int i = 0; i < m_levelButtons.size(); ++i) {
        QPushButton *card = m_levelButtons[i];
        const bool unlocked = (i + 1) <= unlockedLevel;
        const QString name = i < levelNames.size() ? levelNames[i] : QStringLiteral("未命名");
        const int best = i < bestScores.size() ? bestScores[i] : 0;
        card->setEnabled(unlocked);
        card->setText(QStringLiteral("第 %1 关 · %2\n%3\n%4")
                          .arg(i + 1)
                          .arg(name)
                          .arg(unlocked ? QStringLiteral("可挑战") : QStringLiteral("未解锁"))
                          .arg(best > 0 ? QStringLiteral("最高分 %1").arg(best)
                                        : QStringLiteral("尚无成功记录")));
    }
    m_homeNote->setText(QStringLiteral("全部送达三封信并返回邮局即可过关；成功后会解锁下一关。"));
}

void Pages::setLoadout(int levelNo, const QString &levelName, const QList<LoadoutLetter> &pending,
                       int alreadyCarried, int maxAdd, bool supplement,
                       const QHash<QString, QPixmap> &letterIcons)
{
    m_maxAdd = maxAdd;
    m_alreadyCarried = alreadyCarried;
    m_loadoutTitle->setText(supplement
        ? QStringLiteral("第 %1 关 · %2 · 返航补装").arg(levelNo).arg(levelName)
        : QStringLiteral("第 %1 关 · %2 · 邮局装载").arg(levelNo).arg(levelName));
    m_loadoutInfo->setText(supplement
        ? QStringLiteral("勾选要补带的待取信件（最多再带 <b>%1</b> 封，至少 1 封），点击出发继续本局，时间不会重置。")
              .arg(maxAdd)
        : QStringLiteral("勾选要随身携带的信件（1～%1 封，至少 1 封）。到达相同字母的邮箱上方按 Q 投出信件。")
              .arg(maxAdd));
    m_loadoutBack->setText(supplement ? QStringLiteral("取消返回运行 (Esc)") : QStringLiteral("返回 (Esc)"));
    m_loadoutStart->setText(supplement ? QStringLiteral("补装出发") : QStringLiteral("出发"));

    while (QLayoutItem *item = m_letterRow->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    m_letterButtons.clear();

    for (const LoadoutLetter &l : pending) {
        auto *card = new QPushButton(QStringLiteral("信件 %1\n收件：%2").arg(l.id, l.hint));
        card->setObjectName(QStringLiteral("letterCard"));
        card->setCheckable(true);
        card->setCursor(Qt::PointingHandCursor);
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        card->setProperty("letterId", l.id);
        const auto iconIt = letterIcons.constFind(l.id);
        if (iconIt != letterIcons.constEnd() && !iconIt.value().isNull()) {
            card->setIcon(QIcon(iconIt.value()));
            card->setIconSize(QSize(36, 25));
        }
        m_letterRow->addWidget(card);
        m_letterButtons.append(card);
        connect(card, &QPushButton::clicked, this, &Pages::onLetterToggled);
    }
    if (pending.isEmpty()) {
        auto *none = makeLabel(QStringLiteral("note"), QStringLiteral("当前没有待取信件。"));
        m_letterRow->addWidget(none);
    }
    m_letterRow->addStretch();

    m_updatingLetters = true;
    const int initial = qMin(maxAdd, pending.size());
    for (int i = 0; i < m_letterButtons.size(); ++i)
        m_letterButtons[i]->setChecked(i < initial);
    m_updatingLetters = false;
    updateLoadoutSelection();
}

void Pages::onLetterToggled()
{
    if (m_updatingLetters)
        return;
    int checked = 0;
    for (QPushButton *b : std::as_const(m_letterButtons))
        checked += b->isChecked() ? 1 : 0;
    if (checked > m_maxAdd) {
        if (auto *changed = qobject_cast<QPushButton *>(sender())) {
            QSignalBlocker blocker(changed);
            changed->setChecked(false);
        }
    }
    updateLoadoutSelection();
}

void Pages::updateLoadoutSelection()
{
    const int checked = selectedIds().size();
    m_loadoutCount->setText(QStringLiteral("已选 %1 封 · 最多可带 %2 封").arg(checked).arg(m_maxAdd));
    const int total = m_alreadyCarried + checked;
    QString feeling = QStringLiteral("轻装");
    if (total >= 3)
        feeling = QStringLiteral("满载");
    else if (total == 2)
        feeling = QStringLiteral("适中");
    if (total <= 0)
        m_loadoutFeeling->setText(QStringLiteral("请至少勾选一封待取信件。"));
    else
        m_loadoutFeeling->setText(QStringLiteral("出发后携带 %1 封 · 预计手感：%2").arg(total).arg(feeling));
    if (m_loadoutStart)
        m_loadoutStart->setEnabled(checked > 0);
    emit loadoutSelectionChanged(checked);
}

QStringList Pages::selectedIds() const
{
    QStringList result;
    for (QPushButton *b : m_letterButtons) {
        if (b->isChecked())
            result.append(b->property("letterId").toString());
    }
    return result;
}

void Pages::setPauseInfo(int pauseCount)
{
    m_pauseInfo->setText(QStringLiteral("本关累计主动暂停 %1 次（本次程序运行内第 5 次会触发彩蛋）。").arg(pauseCount));
    if (m_pauseTea)
        m_pauseTea->hide();
}

void Pages::setPauseTeaVisible(bool visible)
{
    if (m_pauseTea)
        m_pauseTea->setVisible(visible);
}

void Pages::setFailureSummary(int delivered, int total, double elapsed)
{
    m_failureSummary->setText(QStringLiteral("时间用尽 · 送达 <b>%1 / %2</b> 封 · 用时 <b>%3</b>")
                                  .arg(delivered).arg(total).arg(formatTime(elapsed)));
}

void Pages::setSuccessSummary(int levelNo, int delivered, int total, double elapsed, int collisions,
                              double remaining, int score, int bestScore, bool newRecord, bool hasNext)
{
    m_successTitle->setText(hasNext ? QStringLiteral("关卡完成") : QStringLiteral("全部完成"));
    m_successSummary->setText(QStringLiteral(
        "送达 <b>%1 / %2</b> 封 · 用时 <b>%3</b> · 碰撞 <b>%4</b> 次 · 剩余 <b>%5</b> 秒<br>"
        "最终得分 <b>%6</b> · 历史最高分 <b>%7</b>")
        .arg(delivered).arg(total).arg(formatTime(elapsed)).arg(collisions)
        .arg(qMax(0, int(remaining))).arg(score).arg(bestScore));
    m_successRecord->setText(newRecord
        ? QStringLiteral("新纪录！第 %1 关的最高分已更新。").arg(levelNo)
        : QStringLiteral("第 %1 关结算完成。").arg(levelNo));
    m_successNext->setVisible(hasNext);
}

void Pages::setSoundEnabled(bool enabled)
{
    if (!m_soundCheck)
        return;
    QSignalBlocker blocker(m_soundCheck);
    m_soundCheck->setChecked(enabled);
    m_soundCheck->setText(enabled ? QStringLiteral("音效：开") : QStringLiteral("音效：关"));
}

void Pages::setHomeNotice(const QString &text)
{
    m_homeNote->setText(text);
}

void Pages::showBubble(const QString &text, bool closable)
{
    m_bubble->popup(text, 2000, closable);
    m_bubble->placeTopCenter(8, 720);
}

void Pages::hideBubble()
{
    if (m_bubble)
        m_bubble->hideNow();
}

void Pages::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), QColor(18, 12, 8, 150));
}

void Pages::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (m_bubble && m_bubble->isVisible())
        m_bubble->placeTopCenter(8, 720);
}

} // namespace fb
