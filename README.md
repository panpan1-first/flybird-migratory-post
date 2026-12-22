# 候鸟邮局（FlyBird）

华中科技大学网络空间安全学院《软件工程与项目管理》课程项目。Windows 10/11 单机离线桌面游戏，使用 Qt 6.9 + C++17 实现。

## 当前状态

- 阶段：**桌面端可运行版本（M1）已完成**，仓库中包含可构建的 CMake 工程、核心逻辑、游戏界面、三关配置、存档与单元测试。
- 上游 M0 的 CMake 骨架与资源冒烟测试已合入：`src/control/Game.*` 为早期空窗口骨架（已被 `src/Game.*` 取代，保留作历史参考），`tests/tst_smoke.cpp` 继续作为资源冒烟测试参与构建；`docs/dev/local-build-environment.md` 记录了队友机器的 ASCII 构建入口。
- 实现基线：需求规格说明书 V1.1（[SRS-v1.1.docx](docs/baseline/SRS-v1.1.docx)）、OOA V1.0、OOD V1.0 与资源设计对接文档。
- 本次实现的范围、与 OOD 的差异、自测记录见 [桌面端实现与自测说明](docs/dev/desktop-implementation.md)。
- 关卡坐标以 [config/levels.json](config/levels.json) 为唯一数据源；当前三关坐标为本次实现根据 OOA/OOD 约束补全的版本，仍建议由团队评审确认后定稿。

## 功能概览

- 完整流程：首页 → 关卡选择 → 邮局装载 → 飞行关卡 → 暂停/恢复 → 成功或失败结算；支持重试、下一关、返回主页。
- 三关数据驱动地图：每关 3 封信（A/B/C）、3 个邮箱、硬障碍/安全顶面、风源与临时风场、回收台、窄道区域、邮局区域与出生点。
- 飞行与信件：A/D 水平飞行、空格振翅、Q 投出当前信件、E 释放储存风力；携带信件越多上升越慢、下落越快，信件落地后可自动拾回，投偏后进入回收台。
- 风场：靠近风源自动储存一次风力；释放后在鸟下方生成临时上升气流；风源有冷却。
- 计分与存档：成功得分 = 300 + floor(剩余有效秒数)；时间耗尽或碰撞使时间归零则失败；存档路径为 `%LOCALAPPDATA%\MigratoryPost\save.json`，损坏或不兼容存档不会覆盖原文件。
- 18 个彩蛋（EG-01～EG-18）：按 SRS V1.1 的阈值与台词实现触发、运行时间窗口、跨局计数与 2 秒/8 秒展示约束。
- 界面：960×720 默认窗口、960×540 逻辑视口并保持 16:9 等比例留边；HUD 显示倒计时、信件状态、投递进度、携带数与风力；提示条、方向箭头与暂停/结算浮层。
- 音频：音效资源随 Qt 资源打包；音频设备不可用时静默降级，不影响游玩。

## 操作说明

| 按键 / 操作 | 功能 |
| :--- | :--- |
| A / D | 左右飞行 |
| 空格 | 振翅（长按不连发） |
| Q | 投出当前选中的信件 |
| E | 释放储存在鸟下方的临时上升气流 |
| P / Esc | 暂停 / 在页面中返回 |
| R | 结算页重新开始本关 |
| 鼠标 | 点击首页关卡卡片、装载页勾选框、顶部 A/B/C 信件栏切换投递对象、HUD 上的“取信” |

在邮局内（且仍有待取信件、携带未满 3 封）可点击 HUD 的“取信”打开补装页；补装不重置时间，返回后继续当前挑战局。

## 构建与运行

### 环境

- 操作系统：Windows 10/11（64 位）
- Qt：6.9.x，MinGW 64-bit 套件（本项目在 Qt 6.9.2 + MinGW 13.1.0 下验证，含 QtMultimedia）
- 工具链：CMake ≥ 3.21、Ninja、C++17 编译器（Qt 自带的 MinGW 即可）
- 目标名：`FlyBird`；窗口标题：`候鸟邮局`
- 存档：`%LOCALAPPDATA%\MigratoryPost\save.json`（见 OOD）

本机工具链路径与 ASCII 构建入口的完整记录见 [local-build-environment.md](docs/dev/local-build-environment.md)（队友机器使用 `D:\flybird-dev`；本次桌面端验证使用下文的 `C:\Qt` 路径）。

### 配置与编译

在仓库根目录执行（路径按本机 Qt 安装位置调整）：

```powershell
$env:Path = "C:\Qt\6.9.2\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;" + $env:Path

cmake -S . -B C:/flybird_build -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH=C:/Qt/6.9.2/mingw_64 `
  -DCMAKE_MAKE_PROGRAM=C:/Qt/Tools/Ninja/ninja.exe `
  -DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1310_64/bin/g++.exe

cmake --build C:/flybird_build
```

说明：

- 建议把构建目录放在**纯 ASCII 路径**下（如 `C:/flybird_build`）。在部分 Windows 环境下，Qt 的 `moc` 向含中文或空格的源码路径写文件会报 `Invalid argument`。
- 部分机器上 CMake 自动探测编译器时可能崩溃（退出码 `-1073740791`）；上述命令显式指定 Ninja 与 g++ 可规避。若无需指定，可去掉最后两个 `-DCMAKE_*` 参数。
- 首次配置需要允许 CMake 探测 Qt 安装；不需要额外依赖库。

### 运行

```powershell
$env:Path = "C:\Qt\6.9.2\mingw_64\bin;" + $env:Path
C:/flybird_build/FlyBird.exe
```

或者生成包含 Qt DLL 与插件、可独立运行的目录：

```powershell
cmake --build C:/flybird_build --target deploy
# 输出在 C:/flybird_build 下，windeployqt 会把 Qt 运行库复制到 FlyBird.exe 同目录
```

### 运行测试

```powershell
$env:Path = "C:\Qt\6.9.2\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;" + $env:Path
ctest --test-dir C:/flybird_build --output-on-failure
```

也可以直接运行测试程序；若构建目录已完成 `deploy`（本地 `platforms/` 只含 `qwindows`），运行 `FlyBirdTests.exe` 前需补上插件路径：

```powershell
$env:QT_QPA_PLATFORM = "offscreen"
$env:QT_QPA_PLATFORM_PLUGIN_PATH = "C:/Qt/6.9.2/mingw_64/plugins/platforms"
C:/flybird_build/FlyBirdTests.exe
C:/flybird_build/FlyBirdSmokeTests.exe
```

- `FlyBirdTests`（`tests/tst_core.cpp`）：覆盖携带重量对飞行参数的影响、风源冷却、GameClock 真实时间推进、信件发射与风场影响、邮箱穿越判定、任务装载/补装/投递/回收/重置、计分、关卡加载与几何合法性、存档往返与损坏检测、彩蛋计数与展示约束、碰撞侧判定与推出。共 14 个测试用例（QtTest 计 16 条通过记录），期望 `0 failed`。
- `FlyBirdSmokeTests`（`tests/tst_smoke.cpp`，来自上游 M0）：确认 `:/assets/bird/bird_idle.png`、`:/assets/level/bg_level_1.png`、`:/assets/audio/flap.wav` 可从 Qt 资源系统读取。

## 仓库结构

```text
.
├─ CMakeLists.txt                    # 核心库 + FlyBird + FlyBirdTests + FlyBirdSmokeTests + 可选 deploy
├─ config/levels.json                # 三关唯一数据源（坐标、风源、窄道、时间限制等）
├─ game.qrc                          # 关卡 JSON 等游戏配置资源
├─ resources.qrc                     # 美术与音频资源清单
├─ resource_manifest.json            # 资源元数据（逻辑尺寸、锚点等，供校对）
├─ assets/                           # 正式运行资源（PNG + WAV），编译进 Qt 资源
├─ art_source/                       # 高清切图与概念设定图，仅供查阅，不参与编译
├─ src/
│  ├─ main.cpp                       # 应用入口
│  ├─ Game.h / Game.cpp              # 状态机、固定步长、碰撞、投递、计分、存档、自绘世界
│  ├─ core/                          # 领域模型与核心服务（纯 C++，便于单测）
│  │  ├─ Bird.* Letter.* Mailbox.* StaticObstacle.* Wind.*
│  │  ├─ Level.* LevelRepository.* DeliveryTask.* ScoreCounter.*
│  │  ├─ SaveData.* EasterEggManager.* GameClock.h
│  │  ├─ ResourceManager.* AudioManager.*
│  │  └─ types.h geometry.h
│  ├─ ui/                            # HudWidget、Pages、BubbleWidget
│  ├─ control/Game.*                 # 上游 M0 空窗口骨架（已被 src/Game.* 取代，保留参考）
│  ├─ domain/ presentation/ storage/ # 上游 M0 预留目录（实际实现见 core/ 与 ui/）
├─ tests/
│  ├─ tst_core.cpp                   # 桌面端核心逻辑单元测试
│  └─ tst_smoke.cpp                  # 上游 M0 资源冒烟测试
├─ docs/
│  ├─ baseline/                      # 需求规格 V1.1、OOA/OOD、资源对接文档
│  ├─ reference/                     # 旧版需求 V1.0、角色分配表（历史参考）
│  └─ dev/                           # 开发约定、构建环境、待确认事项、实现与自测说明
├─ .github/PULL_REQUEST_TEMPLATE.md
├─ .gitignore
├─ .gitattributes
└─ README.md
```

## 文档索引

| 文档 | 位置 | 说明 |
| :--- | :--- | :--- |
| 需求规格说明书 V1.1 | [docs/baseline/SRS-v1.1.docx](docs/baseline/SRS-v1.1.docx) | 当前实现基线：FR/DR/AT、18 个彩蛋阈值与台词 |
| 需求规格说明书 V1.0 | [docs/reference/SRS-v1.0.doc](docs/reference/SRS-v1.0.doc) | 旧版，仅作历史参考 |
| 面向对象分析文档 | [docs/baseline/OOA-v1.0.docx](docs/baseline/OOA-v1.0.docx) | 12 个核心对象、12 个用例、13 个功能需求、7 个非功能需求、18 个彩蛋 |
| 面向对象设计文档 | [docs/baseline/OOD-v1.0.docx](docs/baseline/OOD-v1.0.docx) | 分层架构、类图/序列图、A-01～A-10 算法 |
| 资源设计与工程对接文档 | [docs/baseline/resource-design-and-integration-v1.0.md](docs/baseline/resource-design-and-integration-v1.0.md) | 资源键、逻辑尺寸、接入方式、联调拍板事项 |
| 资源包说明 | [docs/baseline/resource-package-readme.md](docs/baseline/resource-package-readme.md) | `assets/`、`assets_hd/`、`design_reference/` 的用途 |
| 本机构建环境 | [docs/dev/local-build-environment.md](docs/dev/local-build-environment.md) | Qt/CMake 路径、ASCII 构建入口和命令（来自上游 M0） |
| 桌面端实现与自测说明 | [docs/dev/desktop-implementation.md](docs/dev/desktop-implementation.md) | 本次实现范围、架构与 OOD 偏差、验证记录、待评审事项 |
| 待确认事项 | [docs/dev/open-questions.md](docs/dev/open-questions.md) | 原始缺口及实现阶段的处理状态 |

## 实现说明摘要

- 领域类（`Bird`、`Letter`、`Mailbox`、`WindSource`、`DeliveryTask`、`Level`、`SaveData` 等）保持纯 C++、不依赖 QWidget/QGraphicsItem，便于单元测试；`Game` 继承 `QGraphicsView` 负责状态机、输入、固定步长（1/60 秒）更新和自绘，UI 浮层由 `HudWidget`、`Pages`、`BubbleWidget` 提供。
- 固定步长：每帧累加真实 dt（单帧上限 0.05 秒），最多执行 3 个 1/60 秒步，避免长帧造成物理穿透。
- 关卡读取：`LevelRepository` 读取 `:/config/levels.json`，校验世界尺寸、三个唯一地址与风源等约束后构造 `Level`。
- 存档：`SaveStore` 使用 `QSaveFile` 原子写入；非法 JSON、不兼容 `schema_version` 或缺字段时回退默认值，保留原文件并提示用户；保存失败只提示，不阻断结算与继续游戏。
- 彩蛋：`EasterEggManager` 记录已展示、会话级 EG-15/EG-16 计数和最小展示间隔；触发与运行时间窗口在 `Game` 的固定步中判定；展示受 2 秒气泡时长、8 秒最小间隔和“必要信息优先”约束。

## 已知限制与后续工作

- 三关数值与坐标由本次实现补全，尚未经过真人完整通关平衡性调校；关卡编辑器/坐标评审工具不在本仓库范围。
- 自动化验证覆盖核心逻辑、存档、彩蛋规则与关键几何，界面通过离屏/Windows 平台截图检查；完整人工通关、不同分辨率（1280×720、1920×1080）和音频听感建议在验收前再确认一次。
- 资源清单 `resource_manifest.json` 当前仅作为接口与数值的校对文档，运行期由 `ResourceManager` 内置键表加载；若后续需要自动解析清单再单独评审。

## 协作约定

- `main` 始终保持可构建；开发使用短分支，如 `feat/*`、`fix/*`；当前单人开发时可直接合并，加入其他开发者后再启用 PR review。
- 每个 PR 说明变更、验证方式与影响范围；合并前由另一名开发者 review。
- 单个源文件只设置一个 owner；修改 `Game`、`GameUi` 等共享类前先在 issue/PR 中说明，避免两人同时改写。
- 需求、设计或公共接口的变更必须同步更新文档，并在 PR 中说明；偏离 OOD 的实现决策记录到 `docs/dev/`。
- 构建产物、IDE 缓存、运行期存档以及 Office 临时锁文件不入库。
- 本仓库用于课程项目；对外可见范围按团队最终约定执行。

## 待确认事项

请见 [docs/dev/open-questions.md](docs/dev/open-questions.md)。
