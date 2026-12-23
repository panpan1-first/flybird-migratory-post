# M3 实现记录：彩蛋与内容收尾

> 历史记录：本页描述的是 M3 阶段的临时彩蛋规则与实现，已由 SRS V1.1 的 18 条官方彩蛋替换。当前实现见 [srs-v11-integration.md](srs-v11-integration.md)。

记录时间：2026-12-22。M3 范围经确认是“彩蛋与内容收尾”；需求 V1.1 仍未取得，因此 18 个彩蛋的阈值与台词使用**临时配置**，但事件链路、计数、仲裁、冷却、气泡和跨重试规则已按 OOD 接口实现，后续只需替换 `EasterEggCatalog.cpp` 中的规则表。

## 完成范围

- 新增 20 种 `GameEvent`、`EventContext`、`EasterEggRule`、`EasterEggCatalog`、`EasterEggManager`。
- 18 个临时彩蛋规则；覆盖闯关、装载、投信、落地、回收、送达、碰撞、风力、风场过期、失败、成功和重试/装载页计数。
- Game 在关键业务节点发出事件，并把只读上下文交给管理器判定；基础提示显示时优先，不显示彩蛋。
- 2 秒彩蛋气泡（`bubble_bg.png`，独立 `QTimer`）与 8 秒全局展示冷却（只在 Running 的固定步中递减）。
- 只有实际展示后调用 `recordShown`；被冷却拦截的候选不排队。
- EG-10/EG-11 同时候选时选 EG-11，其他同级按编号从小到大。
- EG-15/EG-16 使用会话计数，同关重试继续累计；其它规则、局内计数和标记随新局清除。
- 新增 `tst_easter` 及彩蛋气泡 UI 测试；当前 CTest 共 14 项全部通过。

## 临时 18 条规则

下表全部是**临时数据**，不是 V1.1 的正式阈值/台词：

| 编号 | 事件 | 阈值 | 跨重试 | 临时台词 |
| :--- | :--- | ---: | :---: | :--- |
| EG-01 | EnterLevel 进入关卡 | 1 | 否 | 邮局的风铃响了，第一封信正等你。 |
| EG-02 | OpenLoadout 打开装载页 | 2 | 否 | 又回到装载页了，别把信落下。 |
| EG-03 | ConfirmLoadout 确认装载 | 1 | 否 | 邮票贴稳了，带着信出发吧！ |
| EG-04 | StartFlying 开始飞行 | 1 | 否 | 晨雾散开，沿着海风去找邮箱。 |
| EG-05 | DropLetter 投出信件 | 1 | 否 | 信封划出一道彩色弧线。 |
| EG-06 | LetterLanded 信件落地 | 1 | 否 | 信落地了，靠近它会自动回收。 |
| EG-07 | RecoverLetter 回收信件 | 1 | 否 | 失而复得，找准角度再投一次。 |
| EG-08 | MarkDelivered 标记送达 | 1 | 否 | 第一封信顺利投进邮箱！ |
| EG-09 | MarkDelivered 标记送达 | 3 | 否 | 三封信都送达了，只差返航。 |
| EG-10 | Collision 发生碰撞 | 1 | 否 | 撞到障碍会损失 5 秒。 |
| EG-11 | Collision 发生碰撞 | 3 | 否 | 连续碰撞可不行，稳住方向。 |
| EG-12 | CollectWind 收集风力 | 1 | 否 | 收集到上升气流，按 E 可释放。 |
| EG-13 | ReleaseWind 释放风场 | 1 | 否 | 风场升起，借它飞得更高吧。 |
| EG-14 | WindFieldExpired 风场过期 | 1 | 否 | 临时风场散去，再去找风源。 |
| EG-15 | RetryLevel 重试关卡 | 3 | 是 | 第三次重新出发，这次一定行。 |
| EG-16 | OpenLoadout 打开装载页 | 3 | 是 | 第三次打开装载页，路线记住了。 |
| EG-17 | LevelFail 关卡失败 | 1 | 否 | 时间不够了，下次少撞障碍吧。 |
| EG-18 | LevelSuccess 关卡成功 | 1 | 否 | 三封信送达并返航，邮局为你亮灯。 |

## 设计位置

- `src/control/GameEvent.h`：20 种事件枚举，对应 OOD 的事件列表。
- `src/control/EventContext.h`：等级、事件、局内时间、剩余时间、携带/送达数量、小鸟位置、信件/邮箱/对象键、是否重试。
- `src/control/EasterEggCatalog.*`：`EasterEggRule` 与 18 条临时规则；替换正式数据时优先改这里。
- `src/control/EasterEggManager.*`：`startRound` / `resetRound`、`evaluate`、`recordShown`、`update`、`selectCandidate`。
- `Game::notifyEvent`：从当前关卡/任务/小鸟构造上下文，调用管理器，执行基础提示优先级和 EG-10/11 仲裁，调用 GameUi 气泡并播放 `easter_egg_chime`。
- `GameUi::showFeedback` / `isHintVisible`：`easterBubble` 气泡与 2 秒定时；基础提示条可见时抑制彩蛋。

## 事件发出情况

当前 Game 会发出：`EnterLevel`、`OpenLoadout`（开局和补装）、`ConfirmLoadout`、`StartFlying`、`DropLetter`、`LetterLanded`、`RecoverLetter`、`MarkDelivered`、`CollectWind`、`ReleaseWind`、`WindFieldExpired`、`Collision`、`EnterNarrowPassage`（关卡配置了窄道时）、`OpenHelp`、`LevelSuccess`、`LevelFail`、`RetryLevel`、`ToggleSound`、`QuitRequest`。

`MissLetter` 目前只保留枚举和接口，Game 尚未发出对应事件；虚拟规则也没有使用它。`QuitRequest` 在退出前发出，但当前没有规则使用，窗口会立即关闭。

## 临时规则下的计数与时机

- 每个规则独立累计自身事件次数；达到阈值且未被展示、冷却为 0 时成为候选。
- `OpenLoadout` 在装载页显示完成后发出；`LevelSuccess` 在结果页显示完成后发出。
- `RetryLevel` 在重开前发出，随后 `startRound(levelId, true)` 保留会话计数和 EG-15/16 标记，清空本局计数和普通标记。
- 切换关卡、从主菜单重新开始（非重试）时清空会话计数和会话标记；UI 冷却在整个 EasterEggManager 生命周期内保持，不随重开/换关重置。
- 气泡 2 秒独立计时，不随暂停/装载冻结；展示冷却 8 秒只在 Running 固定步推进，暂停/装载期间不递减。

## 与资源文档的差异

资源设计文档把 `bubble_bg.png` 的锚点标为“底部居中”。当前实现将气泡固定在**视口顶部居中、HUD 下方**，避免遮挡装载页/结果页底部按钮；锚点位置与文档不一致，已列入待确认事项。气泡底板的透明边距较大，界面使用水平内边距 108/104 将文字限制在羊皮纸区域内。

## 测试

- `tst_easter`：18 条规则完整性、阈值、跨重试累计/重置、8 秒冷却、EG-10/11 优先级。
- `tst_game_ui` 新增 `easterEggBubbleAppearsAndExpires`：进入关卡后出现 `EG-01` 气泡，约 2 秒后隐藏。
- 全部 14 个 CTest 在 Debug 与 Release 构建下均通过。

## 仍待替换

- V1.1 的 18 个彩蛋正式阈值、台词、音频编号和特殊仲裁语义。
- 三关正式坐标及风源布置；当前三份关卡 JSON 仍为临时坐标。
- 如果正式规则使用 `MissLetter`，需要补充 Game 对“漏送”的判定并发出事件。
- 气泡锚点位置需要与资源/OOD 负责人确认。
