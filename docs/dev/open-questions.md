# 待确认事项

创建仓库时（2026-12-22）整理，按阻塞程度排列。解决后请在本文件更新状态，并在相关 PR 中引用。

## 开工前与协作待确认

1. **需求规格说明书 V1.1**
   - OOA/OOD 依赖 V1.1 的 FR-01～FR-13、DR-01～DR-04、AT-01～AT-16、18 个彩蛋的阈值与台词。
   - 当前仓库只有旧版 V1.0。没有 V1.1 时，`EasterEggManager` 和验收测试无法按正式口径实现。
   - 需要：项目经理提供正式版本（并确认 `OOA-v1.0.docx`/`OOD-v1.0.docx` 是编码基线）。

2. **三关固定地图的精确坐标表**
   - 每关的邮箱（A/B/C）、硬障碍、安全顶面、风源、回收点、窄道、邮局区域位置。
   - 建议用每关一份 JSON 配置，加载时校验世界 3200×1080、三个唯一地址、1～2 个风源；坐标表确认后作为唯一数据源。

3. **A/B 开发线归属（暂缓）**
   - **当前按单人开发推进，暂不作为开工阻塞**；后续真正分工时再确定。
   - 资源文档的资产接入分工可作为后续拆分参考（A：Bird/Letter/DeliveryTask；B：Level/StaticObstacle/Mailbox/Wind*/SaveData/EasterEggManager）。
   - 尚未指定：`Game`、`GameUi`、`GameClock`、`ResourceManager`、`AudioManager`、`LevelRepository`、`ScoreCounter`、`ISaveStorage`、`JsonFileStorage`。拆分时必须保证 `Game`、`GameUi` 各只有一个 owner。

4. **OOD “初稿，待评审”的确认**
   - 需确认 OOD V1.0 就是实现基线；若接口/状态设计有变，先更新设计文档再编码。

## 联调阶段需要拍板

5. **视口与镜头**
   - 横向滚动跟随（推荐）还是整张 3200×1080 一屏展示；是否使用固定缩放倍率。
   - 需在 1280×720、1920×1080 下实测，确认 32×24 的小鸟和 HUD 的可读性。

6. **QObject / QGraphicsItem 继承方案**
   - 建议领域实体（Bird/Letter/DeliveryTask 等）保持普通 C++ 类以便单测；`Game` 继承 `QGraphicsView`；`GameUi` 创建并同步世界代理项，界面层不复制领域状态。
   - 信号/槽的使用范围需要和架构师确认。

7. **ResourceManager 是否解析资源清单**
   - 资源文档 5.3.3 将“是否直接解析 `resource_manifest.json` 自动预加载”列为待拍板。
   - 建议先用代码内 key 表预加载，manifest 作为文档/校对；若希望自动加载，需要把 manifest 加入 qrc 或改为构建期生成。

## 实现时发现的文档细节

8. **碰撞伪代码的碰撞矩形刷新**
   - OOD 5.2.6 在循环前只取一次 `birdRect`，但循环内 `standOn()` / `resolvePenetration()` 会改变小鸟位置；后续障碍和边界如果继续用旧矩形，可能在角落和多障碍同帧时误判。
   - 建议每次改写位置后重新计算碰撞矩形（判定规则不变），并作为实现偏差记录，经架构师确认。

9. **碰撞盒与显示尺寸**
   - Bird 资源显示 32×24、碰撞 24×18；Layout 和相机倍率确定后需实测命中手感（特别是安全顶面站立、投信邮箱路径）。

## 环境与仓库状态

10. **Qt 构建环境（已解决）**
    - 本机已安装 Qt 6.9.2 MinGW、MinGW 13.1、CMake 3.30.5、Ninja 1.12.1。
    - 本机 CMake 在中文路径下会崩溃，工程必须通过 ASCII 路径 `D:\flybird-dev\src` 构建；详情见 [local-build-environment.md](local-build-environment.md)。

11. **仓库与 M0 状态（已更新）**
    - GitHub 仓库已建立，默认分支 `main`；M0 的 CMake 骨架与资源冒烟测试已提交并通过；桌面端实现已合入上游 M0 提交并保留 `tests/tst_smoke.cpp` 冒烟测试。
    - 尚未：邀请 collaborator、设置分支保护、创建 Milestones/Issues、安装 Qt Creator。

## 实现阶段更新（2026-12-22，桌面端）

1. **SRS V1.1**：已补充到 `docs/baseline/SRS-v1.1.docx`（来自团队交付包 `候鸟邮局_需求规格说明书(2).docx`），按 V1.1 实现 FR/DR/AT 与 18 个彩蛋。旧版 V1.0 仍留在 `docs/reference/`。
2. **三关坐标**：已落地为 `config/levels.json`（`schema_version: 1`，经 `LevelRepository` 校验）。实现中发现并修正两处几何问题：第 1 关 `o2` 高度 380→200（原邮箱 A 被完全包在硬障碍内，无法投递）；第 2 关回收台 `r2` x 2250→2150（避免与硬障碍 `o8` 重叠）。请团队评审后定稿。
3. **公共类归属**：本次提交包含 `Game`、`HudWidget`/`Pages`/`BubbleWidget`、`GameClock`、`ResourceManager`、`AudioManager`、`LevelRepository`、`ScoreCounter` 及全部领域类，后续维护归属请按 README 协作约定在 PR 中明确；本次提交前无他人对这些文件的并行修改。
4. **OOD 基线**：以 OOD V1.0 为实现参考；领域类保持普通 C++，`Game` 继承 `QGraphicsView` 并自绘世界，未使用 `QGraphicsItem` 代理项（差异与理由记录在 `docs/dev/desktop-implementation.md`）。
5. **视口与镜头**：采用 960×540 逻辑视口 + 16:9 等比例留边 + 横向跟随镜头；已在 960×720 逻辑窗口（1440×1080 截图缩放）检查，1280×720、1920×1080 的实机可读性仍建议人工复核。
6. **QObject/QGraphicsItem**：领域实体不继承 QObject；`Game` 负责信号/槽与更新，界面层通过 `HudWidget` 与 `Pages` 只读同步显示，不复制领域状态。
7. **ResourceManager**：使用代码内键表预加载全部图像/音频；`resource_manifest.json` 作为文档与数值校对，未在运行期解析（避免把清单再打入 qrc 的额外复杂度）。
8. **碰撞矩形刷新**：每次可能改变小鸟位置后重新计算碰撞矩形（`rect()`/`center()`），避免同帧多障碍或边界误判；与 OOD 伪代码的偏差已记录。
9. **碰撞盒**：沿用资源基线 32×24 显示、24×18 碰撞框；截图确认可玩，但命中手感与安全顶面落脚仍待真人试玩验证。
10. **构建环境**：已在 Windows + Qt 6.9.2 MinGW 64 + CMake 3.30.5 + Ninja 下配置、构建并运行测试；显式指定 Ninja 与 g++ 可规避本机 CMake 自动探测崩溃，构建目录需为 ASCII 路径；命令见 README。
11. **仓库与协作状态**：桌面端工程骨架、实现、关卡配置与测试已加入；本次变更通过 fork + PR 提交上游，合并前需 owner/另一名开发者 review。上游新增的 M0 骨架（`src/control/Game.*`、`src/domain`/`src/presentation`/`src/storage`）已保留，实际实现在 `src/core` 与 `src/ui`。
