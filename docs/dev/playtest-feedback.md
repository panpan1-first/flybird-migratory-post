# 试玩反馈修订（2026-12-23）

本轮依据两类反馈做界面与引导修订：

1. 组内试玩体验：小鸟相对场景太小看不清；玩法说明不够直观，需要读两三遍才能理解。
2. 测试工作总结报告（`FLYBIRD-测试工作总结报告.docx`，由测试同学用 AI 整理）。其中 BUG-014（结果页按钮文字被截断）与 BUG-015（静音后音效开关不明显）经复现/核对后修复或加固。

## 修改内容

- 小鸟可读性：显示尺寸由 48×36 放大到 **96×72**，碰撞盒仍为 24×18；第一轮只改显示层，振翅初速与关卡布置在第二轮按新反馈调整。运行时替换为 `art_source/assets_hd/bird/` 下的五张高清姿态图，`birdPixmap()` 保持宽高比缩放并加 3px 深色轮廓，避免在浅色背景上看不清。
- HUD：音效按钮增加可读文字“音效 开/关”并加宽；风力图标旁增加“风 0/1（E 放风）”；目标文字改为“目标：A 邮箱（Q 投信）”/“目标：飞回邮局”。
- 玩法说明：
  - 帮助页改为“一句话 + 五步（装信/飞行/投信/拾回/返航）+ 按键 + 小提示”的富文本排版；
  - 装载页顶部增加三步提示框，并新增“查看玩法”按钮（返回后回到装载页，不误触发 EG-05）；
  - 暂停页补充暂停次数与常用键位说明。
- 结算页：按钮与详情更紧凑；失败页只显示送达数与用时；成功页保留送达、有效用时、碰撞次数、剩余有效时间、历史最高分、新纪录与“下一关/重试本关/返回主菜单/退出游戏”。
- 彩蛋气泡：运行中仍在 HUD/信件栏下方；装载/暂停/成功页的页面彩蛋气泡改为插入当前面板顶部的紧凑提示条，不再遮挡标题或按钮。失焦、帮助切换、暂停、装载、结算、重开等场景切换会关闭当前气泡且不重放。
- 小窗口适配：暂停页隐藏 HUD（暂停面板自身已显示送达数与剩余时间），HUD/信件栏/底部提示条设为不可压缩高度，960×540 下页面按钮仍在窗口内。

## 第二轮：振翅高度与地图密度（2026-12-23）

试玩反馈：每次按空格飞的高度太低；场景里的风场和障碍分布不合理，整个地图很空。本轮据此调整了物理参数与三关布置。

- 振翅初速由 SRS V1.1 的 `-300` 提高到 **`-420`**（`BirdFlapBase`），重力 `900 + 120n`、每封载重对振翅的 `+30` 衰减、0.18 秒冷却保持不变。从起跳瞬间重新计算，单次按空格的最高上升约为：0 封 98.0 像素、1 封 74.6 像素、2 封 56.8 像素、3 封 43.2 像素；连续按 3 秒分别可爬升约 999 / 873 / 747 / 621 像素。这是对 SRS V1.1 AT-02 验收参数的主动偏离，已同步记入 [srs-v11-integration.md](srs-v11-integration.md#已知偏差与待确认)。
- 关卡：保持每关邮箱、邮局、出生点、回收台与窄道范围不变，增补并重排硬障碍与安全平台，风源数量仍为 1 / 2 / 2。第一关 17 个障碍、第二关 19 个、第三关 26 个，平台沿出生点、中段和邮箱路线逐层分布，不再集中在少数位置。
- 风场：`L2.wind.2` 的标记点从 `(1750,720)` 移到 `(1190,440)`，固定风场矩形改为 `(1110,320,160,240)`；`L3.wind.2` 的标记点从 `(1500,430)` 移到 `(1680,360)`，固定风场矩形改为 `(1600,240,160,240)`。两处都放在对应上层窄道入口的左侧，避开平台与硬柱，玩家可以从风源借力进入窄道；`L1.wind.1`、`L2.wind.1` 与 `L3.wind.1` 位置不变。
- 数据校验：`_update_maps.py` 检查障碍与邮箱、邮局、出生点、回收台不相交，障碍之间不重叠、全部在 3200×1080 内，并检查风源 marker 为 field 中心；`_preview_maps.py` 生成三关俯视预览后人工检查分布。完整增补清单以 `levels/level1.json`～`level3.json` 为准。
- 测试：`tst_bird` 的振翅初速期望改为 `-420`，并新增 `flapRiseDecreasesWithLoad`（0 封单次上升 > 90 像素，3 封上升更小且 > 35 像素）；`tst_game_ui` 新增 `allLevelsRunningPreview`，依次启动三关并截图确认地图与风场可见。Debug 构建后 Offscreen CTest **14/14 通过**。

## 第三轮：邮箱/信件显示、彩蛋与帮助（2026-12-23）

试玩反馈：邮箱和信件太小；彩蛋触发太苛刻；帮助文字太长、像分析报告，要简短按键说明。

- 显示：信件由 20×14 放大到 **44×36**（碰撞仍为 20×14），使用 `art_source/assets_hd/letter/` 的高清图并加 1px 深色轮廓；邮箱由 48×36 放大到 **88×124**（收件区仍为 48×36），使用 HD 素材、保持宽高比并底边对齐收件区底边；已送达状态仍切换为 received 贴图。鸟仍为 96×72，碰撞 24×18。
- 帮助页改为“一句目标 + 按键表 + 简短提示与小彩蛋提示”，不再写五步分析长文；装载页顶部提示压缩为三行操作，不再拼接长 controlHintText；暂停页和小窗口布局保持原适配。
- 彩蛋：展示冷却由 **8 秒降为 3 秒**；触发阈值放宽——EG-01/02 在 8 运行秒内两次空 Q/空 E；EG-04 30 秒内两次满袋跨入可用风团；EG-06/07 1.2 秒；EG-08 8 秒；EG-09 1.5 秒；EG-11 同一封信第二次进入同一错邮箱；EG-12 同一封信两轮投出→落地→拾回；EG-13 不再要求窄道，满载三封且 15 秒内两次硬障碍接触；EG-14 离邮局 ≥0.5 秒并两次重入；EG-15/16 同关会话第三次暂停/重试；EG-17 全送达后 8 秒。台词、编号与气泡 2 秒不变。
- 测试：`tst_easter` 的冷却等待改为 5000ms；`tst_game_flow` 的帮助断言改为简短按键表中的“空格”“振翅”“三封送达后飞回邮局”“小彩蛋”。

## 第四轮：投信、拾取与吸风判定（2026-12-23）

试玩反馈：投信、拾信、吸收风团的判定范围偏小。

- 投信：`Mailbox::containsPath` 与 `Game::mailboxTouchesLetter` 的判定改为“收件区四周扩展（左右 30、上 100、下 8）+ 信件半尺寸（10×7）”；标准邮箱下方路径的命中区域由原 68×50 扩大到约 128×158。`tst_collision` 同步更新边界。
- 拾取：`RecoverDistance` 由 48 扩大到 **96**；`tst_letter` 的边界断言更新为 196 命中、197 不命中。
- 吸风：`WindSourceCollectRadius` 由 36 扩大到 **96**，三关与测试关卡的风源 `radius` 同步改为 96；`tst_smoke` 新增 `displayAndPickupRangesAreForgiving` 覆盖显示尺寸与判定范围，记录为对 SRS V1.1 的主动放宽。

## 第五轮：障碍物等比绘制（2026-12-23）

- `assets/level/obstacle_hard_tile.png` 与 `obstacle_safe_top.png` 替换为 HD 版本（151×159、227×187）。
- `GameUi::createProportionalPixmapItem()` 用 `KeepAspectRatioByExpanding` 等比放大并居中裁切到障碍矩形，替代原先的直接拉伸。安全顶条仍画在障碍顶部 16px 内；碰撞与接触判定不变。
- 对面积巨大的 L2 `o3` 石墙，若等比放大超过 2 倍会导致贴图糊成色带，因此 `coverScale > 2.0` 时改用按原比例缩放后的 HD 石墙贴图平铺；其余障碍保持 cover 裁切。

## 对测试报告的处理

- BUG-014（结果页按钮文字截断）：将结果面板改为更紧凑的布局，新增 960×540 最小窗口下的 `resultPageFitsMinimumWindow` 与 `pagesFitMinimumWindow` 测试，检查按钮边界。
- BUG-015（音效开关不明显）：HUD 音效按钮现在同时显示图标与“音效 开/关”文字。
- 报告中的部分描述与当前实现不一致，未按报告改动：当前没有 `EasterEggManager::evaluate()` 接口；SRS 当前只对硬障碍接触扣时，不是上下边界；存档字段为 `schema_version` / `unlocked_level` / `best_scores` / `sound_enabled`（不是 camelCase）；交付包体积以实际压缩包和校验文件为准。
- 仍未做的验证：2 小时稳定性、100 次暂停 / 50 次重试压力测试、真实音频硬件故障注入；这些在报告里属于长期或故障注入项，本轮未复测。

## 验证

- 构建目录：`C:/Users/Lenovo/flybird_build_int`（Debug 配置）与 `C:/Users/Lenovo/flybird_build_rel`（Release 配置）。
- Offscreen CTest：两个构建目录均 **14/14 通过**（Release 测试需设置 `QT_PLUGIN_PATH=C:/Qt/6.9.2/mingw_64/plugins`）。
- 真实 Windows 平台：Release `tst_game_ui` **9/9 通过**，`tst_game_flow` **9/9 通过**（包含 `loadoutHelpReturnsToLoadout`、`resultPageFitsMinimumWindow`、`pagesFitMinimumWindow`、`allLevelsRunningPreview`）。
- 重新生成截图到临时目录 `C:\Users\Lenovo\AppData\Local\Temp\flybird_shots_round8_rel`（17 张：01～10 来自 `tst_game_ui`，11～14 来自 `tst_game_flow`，15-level1/2/3-running 来自 `tst_game_ui`）。
- 新测试包：`E:\新桌面\Learning\software programming\dist\FlyBird-SRS-v1.1-win64.zip`（45,683,720 字节，SHA-256 `c8517eac26cab2851e0ae1c4958aa772c301a26dc42540bb28c23eda2a16232f`），部署目录同名；已在仅含 `C:\Windows\System32;C:\Windows` 的 PATH 下验证独立进程存活。
- 前两轮为界面可读性、振翅初速、障碍与风场重排；第三～五轮的显示尺寸、判定范围、彩蛋触发/冷却与障碍等比绘制属于按试玩反馈的主动偏离，均记入 [srs-v11-integration.md](srs-v11-integration.md#已知偏差与待确认)。

## 相关文件

- `src/domain/GameConstants.h`（鸟/信/邮箱显示尺寸、振翅初速、拾取/吸风范围）
- `src/domain/Mailbox.cpp`（收件判定放宽）、`src/control/Game.cpp`（彩蛋阈值、投信/拾取/吸风流程、帮助返回）
- `src/presentation/GameUi.cpp` / `GameUi.h`（HUD、简短帮助、页面气泡、暂停页、信件/邮箱/障碍绘制）
- `tests/tst_smoke.cpp`、`tests/tst_bird.cpp`、`tests/tst_collision.cpp`、`tests/tst_letter.cpp`、`tests/tst_easter.cpp`、`tests/tst_game_flow.cpp`、`tests/tst_game_ui.cpp`
- `levels/level1.json`、`levels/level2.json`、`levels/level3.json`（第二轮障碍与风场、第四轮风源半径）
- `assets/bird/*.png`、`assets/letter/*.png`、`assets/mailbox/*.png`、`assets/level/obstacle_*.png`（HD 素材副本）
- `resource_manifest.json`（逻辑尺寸与碰撞元数据）
