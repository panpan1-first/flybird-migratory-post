# 基线文档索引

以下文件来自团队交付的原始文档，只为仓库内引用方便而统一了文件名。其中 SRS V1.1 为正式需求基线，其余分析/设计文档按原文保留。

| 文件 | 原始文件 | 版本 / 日期 | 状态 |
| :--- | :--- | :--- | :--- |
| `SRS-v1.1.docx` | 候鸟邮局_需求规格说明书(2).docx | V1.1 / 2026-12 | 正式需求基线 |
| `OOA-v1.0.docx` | 候鸟邮局_面向对象分析文档(2).docx | V1.0 / 2026-12-09 | 分析初稿 |
| `OOD-v1.0.docx` | FLYBIRD_面向对象设计文档(5).docx | V1.0 / 2026-12-16 | 初稿，待评审 |
| `resource-design-and-integration-v1.0.md` | 资源设计与工程对接文档.md | V1.0 / 2026-12-21 | 终稿交付版 |
| `resource-package-readme.md` | README.md（资源总包） | — | 资源包说明 |
| `audio-readme.txt` | assets/audio/AUDIO_README.txt | — | 音效清单/说明 |

## 输入补齐情况

- **需求规格说明书 V1.1**：已入库为 `SRS-v1.1.docx`，实现以它为准（FR-01～FR-13、DR-01～DR-04、AT-01～AT-16、18 个彩蛋、三关坐标）。旧版 V1.0 仍留在 `docs/reference/` 作历史参考。
- **三关固定地图**：正式名称、坐标、地址提示与地面高度已写入 `levels/level1.json`～`level3.json`，是唯一数据源；完整坐标表与整合说明见 [srs-v11-integration.md](../dev/srs-v11-integration.md)。

资源元数据在仓库根目录的 [resource_manifest.json](../../resource_manifest.json)；正式运行资源在根目录 `assets/`，与 `resources.qrc` 一起接入工程。仓库为公开课程项目，无需保密。
