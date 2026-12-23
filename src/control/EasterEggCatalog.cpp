#include "EasterEggCatalog.h"

namespace {

EasterEggRule makeRule(int id,
                       GameEvent event,
                       bool crossRetry,
                       const QString &line,
                       const QString &summary)
{
    EasterEggRule rule;
    rule.id = id;
    rule.code = QStringLiteral("EG-%1").arg(id, 2, 10, QLatin1Char('0'));
    rule.event = event;
    rule.threshold = 1;
    rule.crossRetry = crossRetry;
    rule.line = line;
    rule.audioId = QStringLiteral("easter_egg_chime");
    Q_UNUSED(summary);
    return rule;
}

} // namespace

EasterEggCatalog::EasterEggCatalog()
{
    loadDefaultRules();
}

bool EasterEggCatalog::loadDefaultRules()
{
    // Official SRS V1.1 (2026-12, tables 3-1..3-18) dialogue.
    m_rules = {
        makeRule(1, GameEvent::DropLetter, false,
                 QStringLiteral("空气快递，包邮到家。"), QStringLiteral("空气快递")),
        makeRule(2, GameEvent::ReleaseWind, false,
                 QStringLiteral("今天的风，还没进货。"), QStringLiteral("无风起浪")),
        makeRule(3, GameEvent::ReleaseWind, false,
                 QStringLiteral("上一阵风还没下班呢。"), QStringLiteral("风还在上班")),
        makeRule(4, GameEvent::CollectWind, false,
                 QStringLiteral("你的口袋里已经有我的同事了。"), QStringLiteral("风袋满了")),
        makeRule(5, GameEvent::ConfirmLoadout, false,
                 QStringLiteral("信一封不带，你是准备出去兜风？"), QStringLiteral("忘带业务")),
        makeRule(6, GameEvent::StartFlying, false,
                 QStringLiteral("路线可以纠结，翅膀先统一意见。"), QStringLiteral("左右为难")),
        makeRule(7, GameEvent::StartFlying, false,
                 QStringLiteral("一下一下扇，我的翅膀没有自动挡。"), QStringLiteral("长按起飞失败")),
        makeRule(8, GameEvent::EnterLevel, false,
                 QStringLiteral("暂时转岗地勤。"), QStringLiteral("地勤体验")),
        makeRule(9, GameEvent::StartFlying, false,
                 QStringLiteral("前方暂无邮政业务。"), QStringLiteral("世界尽头")),
        makeRule(10, GameEvent::MissLetter, false,
                 QStringLiteral("这封写着 %1，我可不敢拆。"), QStringLiteral("送错门了")),
        makeRule(11, GameEvent::MissLetter, false,
                 QStringLiteral("我们已经很熟了，但地址还是得对。"), QStringLiteral("又来串门")),
        makeRule(12, GameEvent::RecoverLetter, false,
                 QStringLiteral("这封信的旅行经历，比我还丰富。"), QStringLiteral("熟练回收员")),
        makeRule(13, GameEvent::Collision, false,
                 QStringLiteral("要不先送两封，再来挑战？"), QStringLiteral("满载钻窄路")),
        makeRule(14, GameEvent::OpenLoadout, false,
                 QStringLiteral("放心，出门不用每次都打卡。"), QStringLiteral("反复回邮局")),
        makeRule(15, GameEvent::RetryLevel, true,
                 QStringLiteral("又到茶歇时间了？"), QStringLiteral("反复暂停")),
        makeRule(16, GameEvent::RetryLevel, true,
                 QStringLiteral("航线越来越熟了，这回祝你顺风。"), QStringLiteral("再试一次")),
        makeRule(17, GameEvent::LevelFail, false,
                 QStringLiteral("信都到家了，我还没到家。"), QStringLiteral("忘记下班")),
        makeRule(18, GameEvent::LevelSuccess, false,
                 QStringLiteral("邮袋空了，今天的任务圆满了。"), QStringLiteral("空手返航")),
    };
    return m_rules.size() == 18;
}

QVector<const EasterEggRule *> EasterEggCatalog::byEvent(GameEvent event) const
{
    QVector<const EasterEggRule *> result;
    for (const EasterEggRule &rule : m_rules) {
        if (rule.event == event) {
            result.append(&rule);
        }
    }
    return result;
}

const EasterEggRule *EasterEggCatalog::rule(int eggId) const
{
    for (const EasterEggRule &rule : m_rules) {
        if (rule.id == eggId) {
            return &rule;
        }
    }
    return nullptr;
}

const QVector<EasterEggRule> &EasterEggCatalog::rules() const
{
    return m_rules;
}

int EasterEggCatalog::count() const
{
    return m_rules.size();
}
