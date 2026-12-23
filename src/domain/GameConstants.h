#ifndef GAMECONSTANTS_H
#define GAMECONSTANTS_H

#include <QtGlobal>

namespace GameConstants
{
inline constexpr qreal WorldWidth = 3200.0;
inline constexpr qreal WorldHeight = 1080.0;

inline constexpr int MaxLetters = 3;
inline constexpr int LevelCount = 3;

// 显示尺寸用于阅读性（试玩反馈“鸟在场景中太小”），碰撞盒保持 24×18。
inline constexpr qreal BirdDisplayWidth = 96.0;
inline constexpr qreal BirdDisplayHeight = 72.0;
inline constexpr qreal BirdCollisionWidth = 24.0;
inline constexpr qreal BirdCollisionHeight = 18.0;
inline constexpr qreal BirdHorizontalSpeed = 160.0;
inline constexpr qreal BirdGravityBase = 900.0;
inline constexpr qreal BirdGravityPerLetter = 120.0;
// 试玩反馈“按一次空格上升太低”：在 SRS V1.1 的 -300 基础上增强到 -420；重力、载重衰减与冷却保持不变。
inline constexpr qreal BirdFlapBase = -420.0;
inline constexpr qreal BirdFlapPerLetter = 30.0;
inline constexpr qreal BirdMaxFallBase = 420.0;
inline constexpr qreal BirdMaxFallPerLetter = 30.0;
inline constexpr qreal BirdFlapCooldown = 0.18;
inline constexpr qreal BirdInitialX = 140.0;
inline constexpr qreal BirdInitialY = 980.0;

// 试玩反馈“信件太小看不到”：放大显示与信封贴图，独立轨迹碰撞仍为 20×14。
inline constexpr qreal LetterDisplayWidth = 44.0;
inline constexpr qreal LetterDisplayHeight = 36.0;
inline constexpr qreal LetterCollisionWidth = 20.0;
inline constexpr qreal LetterCollisionHeight = 14.0;
inline constexpr qreal LetterGravity = 600.0;
inline constexpr qreal LetterMaxFallSpeed = 360.0;
inline constexpr qreal LetterLaunchBoost = 120.0;
inline constexpr qreal LetterLaunchVelocityY = -60.0;

// 收件区保持 48×36；显示放大为 88×124，底边与收件区底边对齐。
inline constexpr qreal MailboxWidth = 48.0;
inline constexpr qreal MailboxHeight = 36.0;
inline constexpr qreal MailboxDisplayWidth = 88.0;
inline constexpr qreal MailboxDisplayHeight = 124.0;
// 投放判定覆盖整个可见邮箱，并额外留出宽容余量（叠加信件半尺寸前）。
inline constexpr qreal MailboxDeliveryMarginX =
    (MailboxDisplayWidth - MailboxWidth) / 2.0 + 10.0;
inline constexpr qreal MailboxDeliveryMarginTop =
    (MailboxDisplayHeight - MailboxHeight) + 12.0;
inline constexpr qreal MailboxDeliveryMarginBottom = 8.0;
inline constexpr qreal RecoveryPointWidth = 48.0;
inline constexpr qreal RecoveryPointHeight = 64.0;
inline constexpr qreal HardTileSize = 64.0;
inline constexpr qreal SafeTopHeight = 16.0;

inline constexpr qreal WindFieldWidth = 160.0;
inline constexpr qreal WindFieldHeight = 240.0;
inline constexpr qreal WindSourceDisplaySize = 72.0;
// 试玩反馈“吸收风场很难触发”：36px 判定放宽到 96px；显示尺寸与刷新时间不变。
inline constexpr qreal WindSourceCollectRadius = 96.0;
inline constexpr qreal WindSourceRefreshSeconds = 8.0;
inline constexpr qreal BirdWindLiftAcceleration = 1800.0;
inline constexpr qreal BirdWindMaxUpwardSpeed = 300.0;
inline constexpr qreal LetterWindLiftAcceleration = 1400.0;
inline constexpr qreal LetterWindMaxUpwardSpeed = 260.0;
inline constexpr qreal TemporaryWindFieldLifeSeconds = 4.0;
inline constexpr qreal TemporaryWindFieldOffsetY = 80.0;

inline constexpr qreal RecoverDelaySeconds = 0.5;
// 试玩反馈“拾取很难触发”：48px 判定放宽到 96px。
inline constexpr qreal RecoverDistance = 96.0;
inline constexpr qreal TimeLimitSeconds = 180.0;
inline constexpr qreal ContactPenaltySeconds = 5.0;

inline constexpr qreal FixedStepSeconds = 1.0 / 60.0;
inline constexpr qreal MaxFrameSeconds = 0.05;
inline constexpr int MaxStepsPerFrame = 3;
inline constexpr int FrameIntervalMs = 16;

inline constexpr int ScoreBase = 300;
}

#endif // GAMECONSTANTS_H
