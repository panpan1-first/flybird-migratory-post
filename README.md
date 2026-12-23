# 候鸟邮局（FlyBird）

华中科技大学网络空间安全学院《软件工程与项目管理》课程项目。目标是 Windows 10/11 桌面端、单机离线、Qt 6.9 + C++17 的《候鸟邮局》游戏。

## 当前状态

- **当前产品版本：V1.3.1（2026-12-23）**。用户文档见 [用户使用说明书 PDF](docs/user/FlyBird-用户使用说明书-V1.3.1.pdf)、[DOCX](docs/user/FlyBird-用户使用说明书-V1.3.1.docx) 与 [Markdown 源稿](docs/user/FlyBird-用户使用说明书-V1.3.1.md)。
- **SRS V1.1 整合完成**：以 M4 主干（`origin/main` 的 `09e3add`）为基线，已整合正式需求 [SRS-v1.1.docx](docs/baseline/SRS-v1.1.docx)、三关正式名称/坐标与收件提示、18 个官方彩蛋、P/Esc 暂停、R 重试、鼠标点击信件栏选信、邮局“取信”补装、完整结算页、30 秒提醒与宽松存档字段回退。没有直接合并旧 PR `feat/desktop-client`；整合记录见 [srs-v11-integration.md](docs/dev/srs-v11-integration.md)。
- **已验证**：Debug/Release 配置的两个构建目录（`flybird_build_int`、`flybird_build_rel`）均构建成功；Offscreen CTest **14/14 通过**；真实 Windows 平台 `tst_game_ui` **10/10 通过**、`tst_game_flow` **9/9 通过**（1920×1080、150% DPI，另含 960×540 最小窗口页面适配验证与三关运行截图）。
- **P0 桌面端修复**：`Game` 预加载全部 31 张必需图片后检查缺失项；只要缺失就不创建界面，并由 `main` 显示“必要图像资源加载失败”错误对话框后退出（SRS NFR-04）。新增 `missingRequiredResourceProducesStartupError` 测试，`tst_game_ui` 当前为 10/10。该修复与帮助页 FR-12 内容修复均已包含在 V1.3.1 安装程序和源码包中；旧 V1.3 包不包含这些修复。
- **保留内容**：`FlyBirdCore`（领域 + 时钟 + 关卡读取 + 计分 + 存档 + 彩蛋）、`FlyBirdShell`（Game/GameUi/ResourceManager/AudioManager）、`FlyBird` 可执行目标；四层代码结构；14 个测试目标；小鸟显示 **96×72**（碰撞盒仍为 24×18，按试玩反馈从 48×36 放大并换用高清姿态图），振翅初速 **-420**（第二轮试玩反馈，由 SRS 的 -300 提高）；信件显示 44×36（碰撞 20×14）、邮箱显示 88×124（收件区 48×36）并按试玩反馈放大；M4 的 `windeployqt` 发布流程。
- **试玩反馈修订（2026-12-23）**：第一轮放大并加轮廓突出小鸟、重写玩法说明并把“查看玩法”放进装载页、补全装载页提示和暂停页暂停次数、结算页更紧凑、页面彩蛋气泡不再遮挡标题、HUD 音效按钮增加文字；第二轮提高单次振翅上升高度，重新分布三关障碍与平台（现为 17 / 19 / 26 个），并把 L2/L3 上层风源移到对应窄道入口左侧；第三轮按反馈放大信件与邮箱显示、把帮助页改成简短按键表并简化彩蛋触发与冷却；第四轮扩大投信/拾取/吸风判定范围；第五轮把障碍物由拉伸改为等比缩放裁切（超大石墙等比平铺）。详见 [playtest-feedback.md](docs/dev/playtest-feedback.md)。
- **V1.3.1 电子资料**：`D:\软件工程与项目管理课程\FlyBird-V1.3.1-电子资料`。包含用户使用说明书、安装程序 `FlyBird-V1.3.1-Setup.exe`（内含全部 Qt 运行库、音频组件和说明书）及 Qt 工程源码包 `FlyBird-QtProject-V1.3.1.zip`。旧 V1.3 发行包 `FlyBird-SRS-v1.3-win64.zip` 的 SHA-256 为 `c8517eac26cab2851e0ae1c4958aa772c301a26dc42540bb28c23eda2a16232f`，保留作历史版本。
- **实现基线**：以 [SRS V1.1](docs/baseline/SRS-v1.1.docx) 为准；OOA/OOD 按原文保留，M1～M4 开发记录作为历史记录，偏离与待确认项见 [srs-v11-integration.md](docs/dev/srs-v11-integration.md#已知偏差与待确认) 与 [open-questions.md](docs/dev/open-questions.md)。

## 主要功能

- 三关：林间初投（晨曦林间）、峡谷借风（青山古镇峡谷）、山顶急件（暮色灯塔悬崖）；正式地图含邮局、三只邮箱 A/B/C、硬障碍、安全平台、风源与固定风场、回收台、窄道，地面高度 1040，限时 180 秒。第二轮试玩反馈后障碍现为 17 / 19 / 26 个（逐层分布在出生点—中段—邮箱路线上），`L2.wind.2` 与 `L3.wind.2` 移到对应上层窄道入口左侧，方便借风进入窄道。障碍贴图保持原始宽高比缩放裁切，超大石墙等比平铺，不再横向/纵向拉伸。
- 操作：A/D 移动，空格按一次振翅一次（初速 -420，0.18 秒间隔），Q 投当前携带信（0.25 秒间隔），E 在鸟下方释放临时风场，P/Esc 暂停/继续，R 在暂停或结算页重试；1/2/3 保留为快速选信辅助键；鼠标点击顶部信件栏切换携带信，邮局内点击“取信”进入补装装载页。玩法帮助页保留简短按键表，并说明载重影响、信可被风托起、投偏可拾回和送完返邮局；装载页只保留三行以内的操作提示。
- 信件：携带上限 3；投出后受重力和风场影响；匹配邮箱接触即送达并移除（收件判定按邮箱显示范围放宽，详见 srs-v11-integration 的已知偏差）；错投只提示不扣分；落地 0.5 秒后鸟中心距信 ≤96 且携带 <3 自动拾回；停在不可达表面或出界的信移至指定/最近回收台。
- 碰撞与计时：只有硬障碍新接触扣 5 秒，连续接触一次；安全顶面/地面可站立；世界边界只限位；每步先扣时间，时间耗尽立即失败且不确认同一步送达/返航。
- 风：96 像素内、未储风时自动收集风源（8 秒冷却）；固定风场持续生效；临时风场 160×240、持续 4 秒、每帧最多一个；风只作用于小鸟和飞行中的信，多风场不叠加。
- 界面：主页三关卡与解锁/最高分、音效开关、玩法帮助、退出；装载页收件提示、勾选与简短三步提示，并可直接“查看玩法”；HUD 显示得分/剩余时间/携带/送达/当前目标/储风文字/信件栏五态与选中高亮/取信按钮/方向箭头；暂停、成功、失败页面与完整结算信息；彩蛋气泡与 30 秒提醒。小鸟显示 96×72 并带深色轮廓，信件、邮箱用高清素材放大显示（不改变碰撞与收件区）。
- 18 个官方彩蛋的编号与台词保留（EG-01～EG-18）；气泡 2 秒使用真实时间；试玩反馈后展示冷却由 8 秒降为 **3 秒**，触发阈值整体放宽（空手 Q/E 两次、同错邮箱第二次、同一封信两轮投出↔拾回、暂停/重试三次、A+D/空格 1.2 秒、站定 8 秒、边界 1.5 秒、返航提醒 8 秒等），这些是对 SRS V1.1 的主动偏离。
- 存档：`%LOCALAPPDATA%\MigratoryPost\save.json`；字段 `schema_version` / `unlocked_level` / `best_scores` / `sound_enabled`；非法字段回退默认值、未知字段忽略、读取后校正解锁；无法解析/版本不支持时保留原文件并提示“记录无法读取，本次使用默认进度”；写入失败保留内存进度并提示“记录暂时无法保存”。

## 仓库结构

```text
.
├─ assets/                  # 正式运行资源（PNG + WAV），直接编译进 Qt 资源
├─ resources.qrc            # Qt 资源清单
├─ resource_manifest.json   # 资源元数据（逻辑尺寸、碰撞框、锚点等）
├─ levels/level{1,2,3}.json # 三关正式配置（名称、坐标、提示、地面高度）
├─ levels.qrc               # 关卡资源清单
├─ art_source/              # 高清切图与概念设定图，仅供查阅，不参与编译
├─ CMakeLists.txt           # Qt 6.9 / C++17 工程（Core / Shell / App + 14 个测试）
├─ src/
│  ├─ main.cpp
│  ├─ domain/               # Bird、Letter、DeliveryTask、Mailbox、Level、Wind* 等
│  ├─ control/              # Game、GameClock、LevelRepository、ScoreCounter、SaveData、EasterEgg*
│  ├─ presentation/         # GameUi、ResourceManager、AudioManager
│  └─ storage/              # ISaveStorage、JsonFileStorage
├─ tests/                   # 领域单测、资源冒烟、风场/存档/音效/彩蛋测试、UI 与端到端测试
├─ docs/
│  ├─ baseline/             # SRS V1.1、OOA、OOD、资源对接、资源包说明
│  ├─ reference/            # 旧版需求 V1.0、角色分配表（仅历史参考）
│  └─ dev/                  # 开发记录、构建环境、待确认事项、SRS V1.1 整合记录
├─ .gitignore
├─ .gitattributes
└─ README.md
```

## 文档索引

| 文档 | 位置 | 说明 |
| :--- | :--- | :--- |
| 需求规格说明书 V1.1 | [docs/baseline/SRS-v1.1.docx](docs/baseline/SRS-v1.1.docx) | 正式需求基线（FR-01～FR-13、DR-01～DR-04、AT-01～AT-16、18 个彩蛋、三关坐标） |
| SRS V1.1 整合记录 | [docs/dev/srs-v11-integration.md](docs/dev/srs-v11-integration.md) | 方案 A 整合范围、正式关卡、彩蛋触发、验证、发布包与已知偏差 |
| 试玩反馈修订记录 | [docs/dev/playtest-feedback.md](docs/dev/playtest-feedback.md) | 五轮试玩反馈：小鸟/邮箱/信件显示、玩法引导、结算页与 HUD 可读性、页面气泡、振翅高度与地图密度、彩蛋触发与判定范围、障碍等比绘制及测试报告核对 |
| 面向对象分析文档 | [docs/baseline/OOA-v1.0.docx](docs/baseline/OOA-v1.0.docx) | 12 个核心对象、12 个用例、13 个功能需求、7 个非功能需求、18 个彩蛋 |
| 面向对象设计文档 | [docs/baseline/OOD-v1.0.docx](docs/baseline/OOD-v1.0.docx) | 分层架构、类图/序列图、A-01～A-10 算法 |
| 资源设计与工程对接文档 | [docs/baseline/resource-design-and-integration-v1.0.md](docs/baseline/resource-design-and-integration-v1.0.md) | 资源键、逻辑尺寸、接入方式、联调拍板事项 |
| 资源包说明 | [docs/baseline/resource-package-readme.md](docs/baseline/resource-package-readme.md) | `assets/`、`assets_hd/`、`design_reference/` 的用途 |
| 需求规格说明书 V1.0 | [docs/reference/SRS-v1.0.doc](docs/reference/SRS-v1.0.doc) | 旧版，仅作历史参考 |
| M1～M4 实现记录 | [m1](docs/dev/m1-implementation.md)、[m2](docs/dev/m2-implementation.md)、[m3](docs/dev/m3-implementation.md)、[m4](docs/dev/m4-release.md) | 历史记录；M3 的临时彩蛋与临时地图已被 SRS V1.1 实现替换 |
| 用户使用说明书 | [docs/user/FlyBird-用户使用说明书-V1.3.1.pdf](docs/user/FlyBird-用户使用说明书-V1.3.1.pdf) | 安装、操作、界面、三关、规则、存档与常见问题；同目录提供 DOCX 和 Markdown 源稿 |
| 本机构建环境 | [docs/dev/local-build-environment.md](docs/dev/local-build-environment.md) | Qt/CMake 路径、ASCII 构建目录和命令 |

## 构建与运行

环境：Windows 10/11（64 位）、Qt 6.9.2 MinGW 64-bit（含 QtMultimedia）、MinGW 13.1.0、CMake 3.30.5、Ninja、C++17。

本机 CMake 在中文/含空格工程路径下会崩溃，且构建目录中的 moc 需要 ASCII 路径，因此源码保持课程目录、构建目录使用纯 ASCII 路径，并显式指定 Ninja 与 `g++`：

```powershell
$env:PATH = 'C:\Qt\6.9.2\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;' + $env:PATH

cmake -S 'E:\新桌面\Learning\software programming\repo' -B C:/Users/Lenovo/flybird_build_rel -G Ninja `
  -DCMAKE_PREFIX_PATH=C:/Qt/6.9.2/mingw_64 `
  -DCMAKE_MAKE_PROGRAM=C:/Qt/Tools/Ninja/ninja.exe `
  -DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1310_64/bin/g++.exe `
  -DCMAKE_BUILD_TYPE=Release -DFLYBIRD_BUILD_TESTS=ON

cmake --build C:/Users/Lenovo/flybird_build_rel

# 运行全部测试（Debug/Release 均为 14 项）
$env:QT_PLUGIN_PATH = 'C:/Qt/6.9.2/mingw_64/plugins'
ctest --test-dir C:/Users/Lenovo/flybird_build_rel --output-on-failure

# 直接运行
C:/Users/Lenovo/flybird_build_rel/FlyBird.exe
```

- 测试也可用 `QT_QPA_PLATFORM=offscreen` 在无界面环境运行，14 个目标为 `tst_smoke`、`tst_bird`、`tst_letter`、`tst_delivery`、`tst_collision`、`tst_level`、`tst_score`、`tst_clock`、`tst_wind`、`tst_save`、`tst_easter`、`tst_audio`、`tst_game_ui`、`tst_game_flow`。
- 旧文档中的 `D:\flybird-dev\src` 链接与 `D:\flybird-dev` 工具链路径属于历史开发机记录；当前机器的 Qt 安装在 `C:\Qt`。
- 发布：`windeployqt --release --compiler-runtime --no-translations --dir <部署目录> <部署目录>\FlyBird.exe`，再压缩部署目录。

## 协作约定

- `main` 为基础分支；当前 SRS V1.1 整合在 `feat/srs-v11` 分支。旧 PR `feat/desktop-client` 保留作参考，不直接合并。
- 开发使用短分支（`feat/*`、`fix/*`）；有用户可见变化的提交/PR 需说明验证方式与影响范围。
- 需求、设计或公共接口变更同步更新文档；偏离 OOD/SRS 的实现决策记录到 `docs/dev/`。
- 构建产物、IDE 缓存、运行期存档以及 Office 临时锁文件不入库。
- 仓库为公开课程项目，项目内容无需保密。

## 待确认事项

请见 [docs/dev/open-questions.md](docs/dev/open-questions.md) 与 [SRS V1.1 整合记录的已知偏差](docs/dev/srs-v11-integration.md#已知偏差与待确认)。
