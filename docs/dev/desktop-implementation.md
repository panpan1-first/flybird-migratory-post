# 桌面端实现与自测说明

日期：2026-12-22

## 1. 实现范围

在团队提供的 M0 仓库基础上，本次提交补齐了可直接构建运行的桌面端客户端，包括：

- CMake 工程（核心静态库、`FlyBird` 可执行程序、`FlyBirdTests` 单元测试、可选 `deploy` 打包目标）。
- 核心领域与数据层：`Bird`、`Letter`、`Mailbox`、`StaticObstacle`、`WindSource`/`WindField`、`Level`、`LevelRepository`、`DeliveryTask`、`ScoreCounter`、`SaveData`/`SaveStore`、`EasterEggManager`、`GameClock`、`ResourceManager`、`AudioManager`。
- 游戏主流程与自绘世界：首页、玩法说明、关卡选择、初始装载、补给装载、飞行、暂停、成功/失败结算及重试/下一关/返回主页。
- 界面组件：`HudWidget`（倒计时、信件状态栏、投递/携带/风力、取信按钮、方向箭头、提示条）、`Pages`（各流程页面）、`BubbleWidget`（彩蛋/提示气泡）。
- 三关关卡数据：`config/levels.json` 与 `game.qrc`。
- 单元测试：`tests/tst_core.cpp`（14 个测试用例）；合入上游 M0 后保留 `tests/tst_smoke.cpp` 资源冒烟测试（CTest 共 2 个测试目标：`FlyBirdTests`、`FlyBirdSmokeTests`）。

依据文档：SRS V1.1、OOA V1.0、OOD V1.0、资源设计与工程对接 V1.0、资源包说明。SRS V1.1 已随本次提交补充到 `docs/baseline/SRS-v1.1.docx`。

## 2. 结构与实现要点

### 2.1 分层

```text
main.cpp
  └─ Game (QGraphicsView): 状态机 / 输入 / 固定步长 / 碰撞 / 投递 / 计分 / 存档 / 世界自绘
       ├─ core/*：纯 C++ 领域模型与服务（可离屏单测）
       └─ ui/*：HudWidget（覆盖层 HUD）、Pages（流程页面）、BubbleWidget（气泡）
```

- 领域类不依赖 QWidget/QGraphicsItem，状态变更为普通方法调用，便于测试；`Game` 只负责把输入与时间推进转化为领域操作，并读取领域状态绘制。
- `Game` 采用 `QGraphicsView` 作为视图容器，但世界全部在 `drawBackground` / `drawForeground` 中自绘，没有创建 `QGraphicsItem` 实体；场景本身不承载逻辑。原因：固定逻辑视口（960×540）、相机裁剪与 UI 叠加更容易精确控制，也避免代理项与领域状态双写。
- 固定步长：`Game::onTick` 读取 `GameClock::frameDt()`（真实秒，单帧上限 `kMaxFrameDt = 0.05`），累加后以 `kFixedStep = 1/60` 步进、每帧最多 `kMaxStepsPerTick = 3` 步；暂停、页面、失焦时不推进。
- 时间只计入 `Running` 状态；碰撞额外扣 5 秒，时间耗尽当步即失败；同一更新先处理已过时间与扣时，再进行信件/邮箱与返航判定，保证“剩余时间 > 0 时第三封送达并返航”可当次成功。
- 碰撞：每步对硬障碍与边界做矩形相交/推出，安全顶面（`safe_top`）只允许从上方站立不扣时；硬障碍接触按“连续接触只扣一次、分离后重新接触再扣”计，同一步多个硬障碍只扣一次。碰撞矩形在每次位置变更后重新读取，避免 OOD 伪代码中同帧使用旧矩形的问题。
- 信件：`PendingPickup → Carried → InFlight → Landed → Delivered`；投出时继承鸟的水平速度（带方向偏置）并受固定/临时风场影响；与邮箱收件区（连续线段/重叠检测）判定送达，错误邮箱只提示不送达；落在不可达表面或飞出世界边界时移至最近/指定回收台并提示；落稳 `kPickupDelay` 秒后，鸟靠近 `kPickupRadius` 内自动拾回。
- 风：鸟进入可用风源半径自动储存一次风力（风源进入冷却）；按 E 在鸟下方生成 160×240 的临时上升风场，持续 4 秒；释放瞬间消耗储风，临时风场存在期间再次按 E 触发 EG-03 且不消耗。
- 存档：`%LOCALAPPDATA%\MigratoryPost\save.json`，字段 `schema_version`、`unlocked_level`、`best_scores`、`sound_enabled`；`QSaveFile` 原子写入；读取失败/版本不兼容/字段非法时保留原文件并回退默认值，提示“记录无法读取，本次使用默认进度”；保存失败提示“记录暂时无法保存”，不阻断继续游戏；成功分只在新分数严格大于历史最高时覆盖。
- 彩蛋：`EasterEggManager` 记录已展示集合、EG-15/EG-16 会话×关卡计数、最小展示间隔（8 秒）；`Game` 在固定步中按运行秒窗口与事件计数触发 18 个彩蛋，气泡默认展示 2 秒，同场景只保留一个，冲突时不排队、不标记，可在之后独立合法事件重试；必要提示/保存失败提示优先于彩蛋；EG-15/EG-16 按会话×关卡累计，其余按挑战局重置。
- 资源：`ResourceManager` 以代码内键表通过 `:/assets/...` 预加载图像并校验必需项；缺失必需图像时通过 `init(error)` 返回可读错误并退出。音频由 `AudioManager` 用 `QSoundEffect` 播放 `qrc:/assets/audio/*.wav`；设备/后端不可用时静默降级。`resource_manifest.json` 仅作接口与数值校对，未在运行期解析。

### 2.2 关卡数据

`config/levels.json`（`schema_version: 1`）包含 3 关，每关：`id`、`name`、`subtitle`、`description`、`time_limit`（均为 180 秒）、`world`（3200×1080）、`post_office`、`bird_spawn`、`mailboxes`（A/B/C）、`letters`、`wind_sources`、`wind_fields`、`recovery_points`、`obstacles`（含 `safe_top` 与所属 `recovery_point`）、`narrow_zones`。`LevelRepository` 解析并校验：世界尺寸、3 个唯一地址、每关 1～2 个风源等；非法配置返回错误。

实现中按 SRS 约束调整了两处坐标并记录：

- 第 1 关：`o2` 高度 380 → 200。原配置把邮箱 A（760,1004,48×36）完全包在硬障碍 `o2`（700,660,140×380）内部，任何路径都无法在邮箱上方投递；缩短后下方留出 180px 通道，邮箱 A 位于地面上方可达区域。
- 第 2 关：回收台 `r2` 的 x 从 2250 改为 2150，避免与障碍 `o8`（2250,900,120×140）重叠；其余关卡邮箱、回收点与障碍不重叠。

### 2.3 页面与流程

- 首页：三关卡片（锁定/可挑战/最高分）、玩法说明、音效开关、退出；存档解锁状态同步显示。
- 装载页：初始进入（全部待选、默认勾选全部，1～3 封，至少 1 封）、补装（只显示待取信、按剩余容量最多可选）；点击卡片勾选/取消，数量为 0 时出发按钮禁用并触发 EG-05；补装不重置任务时间与挑战局。
- 飞行页：全屏世界+HUD；P/Esc 暂停（手动暂停计入 EG-15），失焦/最小化自动暂停（不计入 EG-15，也不推进时间）；Focus loss/focus in handling 由 `Game`/`Pages` 处理。
- 暂停页：继续、重试本关、返回主页、退出；暂停次数提示。
- 成功页：三封送达/总数、有效用时、碰撞次数、剩余秒数、最终得分、历史最高分与是否新纪录；第 3 关显示“全部完成”且无下一关按钮；解锁下一关并写档。
- 失败页：仅显示已送达/总数与已用时间，不记录最高分、不解锁；重试/返回主页/退出。
- 按键：A/D、空格、Q、E、P/Esc、R；长按空格不连发；投信/放风长按不重复触发。

### 2.4 与 OOD 的偏差及理由

| 项 | OOD/建议 | 实现 | 理由 |
| :--- | :--- | :--- | :--- |
| 视图层 | `Game` 继承 `QGraphicsView`，可由 `GameUi` 创建世界代理项 | `Game` 继承 `QGraphicsView`，但世界由 `drawBackground`/`drawForeground` 自绘，无 `QGraphicsItem` 代理 | 逻辑视口/相机留边/UI 叠加更可控；避免领域状态与图元状态双写；与 OOA/OOD 的分层意图一致 |
| 碰撞矩形 | 循环前取一次 `birdRect` | 每次位置变更后重新读取矩形 | 修复 OOD 5.2.6 已识别的同帧多障碍误判风险（问题清单第 8 项） |
| 资源清单 | 待定：是否解析 `resource_manifest.json` | 运行期使用代码内键表；清单仅校对 | 避免额外打包/生成步骤；关键资源缺失由 `loadPixmap` 与 `init` 错误处理 |
| 彩蛋 | 由 `EasterEggManager` 负责触发 | 管理器负责记录/间隔/会话计数；`Game` 负责运行时间窗口与事件检测 | 事件来源在 `Game` 的固定步，集中判定可保证运行秒与场景切换语义 |
| 关卡配置 | 待确认坐标表 | `config/levels.json` 数据驱动并校验 | 满足“唯一数据源/可校验”建议，便于后续评审调整 |

## 3. 自测与验证记录

### 3.1 构建

- 环境：Windows + Qt 6.9.2 MinGW 64 + CMake 3.30.5 + Ninja + MinGW 13.1.0。
- 配置命令需显式指定 `CMAKE_MAKE_PROGRAM` 与 `CMAKE_CXX_COMPILER`（本机 CMake 自动探测编译器崩溃，退出码 `-1073740791`）；构建目录使用 ASCII 路径 `C:/Users/Lenovo/flybird_build_rel`（`moc` 在中文路径下写文件会报 `Invalid argument`）。
- Release 构建成功（`FlyBird.exe`、`FlyBirdTests.exe`），退出码 0。

### 3.2 单元测试

命令：

```powershell
ctest --test-dir C:/Users/Lenovo/flybird_build_rel --output-on-failure
```

结果：`100% tests passed, 0 tests failed out of 2`。

- `FlyBirdTests`：`Totals: 16 passed, 0 failed, 0 skipped, 0 blacklisted`（14 个测试用例 + 初始化/清理）。
- `FlyBirdSmokeTests`：`Totals: 3 passed, 0 failed, 0 skipped, 0 blacklisted`（上游 M0 的 3 个资源断言 + 初始化/清理）。

注意：若构建目录已执行过 `deploy`，windeployqt 生成的本地 `platforms/` 只含 `qwindows.dll`；`FlyBirdTests` 使用 `offscreen`，CMake 已在测试环境变量中指向 Qt 安装目录的 `plugins/platforms`，直接运行 exe 时也需设置 `QT_QPA_PLATFORM_PLUGIN_PATH`。

`FlyBirdTests` 覆盖：

- `birdWeightParameters`（携带数对重力/振翅速度/下落速度的影响）
- `birdWindLift`（风场对内/外的上升与上限）
- `gameClockReportsSeconds`（真实时间秒推进与 dt 上限）
- `letterLaunchAndWind`（发射继承速度、固定/临时风场、落地）
- `mailboxCrossing`（收件区判定）
- `taskWorkflow`、`taskResetRestoresEverything`（装载、补装、投递、回收、重置）
- `score`（分数公式与上限/下限）
- `levelRepositoryAndReset`、`levelGeometrySanity`（配置解析、校验与几何合法性）
- `saveRoundTripAndCorruptionDetection`（存档往返与损坏检测）
- `easterEggRules`（计数/窗口/展示间隔约束）
- `windSourceCooldown`、`contactSideAndPushOut`（风源冷却、碰撞侧判定与推出）

### 3.3 界面与流程检查

使用临时截图工具（已删除，不随本次提交）在 `QT_QPA_PLATFORM=windows` 下生成 960×720 逻辑窗口的 9 张截图，逐张检查：

- 首页 / 玩法说明 / 装载页 / 飞行页 / 暂停页 / 失败页 / 成功页布局正常，中文显示正常（离屏平台因缺少字体显示方框，仅影响无头截图）。
- HUD 的剩余时间、A/B/C 信件状态、投递进度、携带与风力显示正确；“剩余 03:00”等文本未被裁剪。
- 修复 `GameClock`（`QElapsedTimer::restart()` 返回毫秒而原实现误当纳秒，导致 `frameDt` 恒为 0）后，飞行时间正常推进：运行态截图显示“剩余 02:58 / A 已落地 / 携带 2”；临时脚本验证投递后 `delivered=1`、A 状态为 Delivered、游戏自动切换到 B；时间耗尽与成功结算页面均按预期显示。
- 检查中修正：第 1 关 `o2` 遮挡邮箱 A；第 2 关回收台与障碍重叠；`windSourceCooldown` 浮点误差（冷却阈值改为 `1e-9`）；`GameClock` 时间单位。

## 4. 待评审与后续事项

- 完整三关的人工通关与数值平衡（尤其是第 2、3 关的路线与 180 秒时限）尚未由真人长时间试玩确认。
- 1920×1080、1280×720 下的实机可读性与字体缩放建议复测（当前仅验证 960×720 逻辑窗口与 1440×1080 缩放截图）。
- 音频实际听感/音量与所有音效触发点未逐一人工确认（无头与静态截图无法验证听感）。
- 彩蛋 EG-18 的触发条件实现为“成功结算且 `saveNow()` 成功”；保存失败时按“必要信息优先”展示保存失败提示，不展示 EG-18。若评审希望 EG-18 与存档失败解耦，需要确认“成功页仅显示一条气泡”的展示冲突规则后调整。
- 三关坐标、关卡命名/提示文案、HUD 与页面视觉细节请在联调评审时确认。
- 操作手感（投信命中窗口、自动拾取半径、风场位置）建议结合 SRS 验收用例手动复核。

## 5. 本次变更文件

新增：`config/levels.json`、`game.qrc`、`src/Game.*`、`src/core/**`、`src/ui/**`、`src/main.cpp`、`tests/tst_core.cpp`、`docs/baseline/SRS-v1.1.docx`、`docs/dev/desktop-implementation.md`。
修改：`CMakeLists.txt`、`README.md`、`docs/baseline/README.md`、`docs/dev/open-questions.md`。

合并记录：分支已合入上游 M0 提交 `dd9affb`（Qt 6.9 CMake 骨架与资源冒烟测试）与 `51a703b`（M0 状态与 ASCII 构建环境记录），解决 `CMakeLists.txt`、`README.md`、`docs/dev/open-questions.md`、`src/main.cpp` 冲突：

- `CMakeLists.txt` 采用桌面端完整工程，并新增 `FlyBirdSmokeTests` 目标保留上游 `tests/tst_smoke.cpp`；`FlyBirdTests` 由 CTest 以 `offscreen` 运行。
- `src/main.cpp` 采用桌面端入口；上游 `src/control/Game.*` 空窗口骨架、`src/domain`、`src/presentation`、`src/storage` 占位保留作历史参考，不参与实际构建。
- `docs/dev/local-build-environment.md` 原样保留；README 与 open-questions 已合并双方内容。

未提交：临时截图工具 `tests/shots_main.cpp`（已删除）、构建产物、运行期存档。
