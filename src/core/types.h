#pragma once

#include <QString>
#include <QPointF>
#include <QRectF>
#include <QtGlobal>

namespace fb {

// 逻辑视口与世界的固定尺寸（需求 FR-07）
constexpr qreal kViewW = 960.0;
constexpr qreal kViewH = 540.0;
constexpr qreal kWorldW = 3200.0;
constexpr qreal kWorldH = 1080.0;
constexpr qreal kGroundY = 1040.0;

constexpr qreal kBirdW = 32.0;
constexpr qreal kBirdH = 24.0;
constexpr qreal kBirdColW = 24.0;
constexpr qreal kBirdColH = 18.0;
constexpr qreal kLetterW = 20.0;
constexpr qreal kLetterH = 14.0;
constexpr qreal kMailboxW = 48.0;
constexpr qreal kMailboxH = 36.0;

constexpr qreal kTimeLimit = 180.0;
constexpr qreal kCollisionPenalty = 5.0;
constexpr qreal kFlapCooldown = 0.18;
constexpr qreal kLaunchCooldown = 0.25;
constexpr qreal kPickupDelay = 0.5;
constexpr qreal kPickupRadius = 48.0;
constexpr qreal kWindRadius = 36.0;
constexpr qreal kWindRefresh = 8.0;
constexpr qreal kTempWindLife = 4.0;
constexpr qreal kFixedStep = 1.0 / 60.0;
constexpr qreal kMaxFrameDt = 0.05;
constexpr int kMaxStepsPerTick = 3;

enum class GameState { Home, Help, Loadout, Running, Paused, Success, Failed };

enum class LetterState { PendingPickup, Carried, InFlight, Landed, Delivered };

enum class ContactSide { None, Top, Bottom, Left, Right };

enum class EggId {
    AirExpress = 1,
    NoWindWaves,
    WindStillWorking,
    BagFull,
    ForgetBusiness,
    LeftRightDilemma,
    HoldFlapFail,
    GroundCrew,
    WorldEnd,
    WrongDoor,
    VisitAgain,
    SkilledRecoverer,
    FullLoadNarrow,
    RepeatOffice,
    RepeatPause,
    TryAgain,
    ForgetOffWork,
    EmptyReturn
};

inline QString letterStateText(LetterState s)
{
    switch (s) {
    case LetterState::PendingPickup: return QStringLiteral("待取");
    case LetterState::Carried: return QStringLiteral("携带");
    case LetterState::InFlight: return QStringLiteral("飞行中");
    case LetterState::Landed: return QStringLiteral("已落地");
    case LetterState::Delivered: return QStringLiteral("已送达");
    }
    return QString();
}

inline QString letterBadgeColor(const QString &id)
{
    if (id == QLatin1String("A")) return QStringLiteral("#b5443a");
    if (id == QLatin1String("B")) return QStringLiteral("#3d6fa8");
    if (id == QLatin1String("C")) return QStringLiteral("#4f8a52");
    return QStringLiteral("#8a6a3a");
}

} // namespace fb
