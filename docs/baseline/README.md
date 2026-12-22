# 基线文档索引

以下文件来自团队交付的原始文档，只为仓库内引用方便而统一了文件名；原始文档内容未修改。

| 文件 | 原始文件 | 版本 / 日期 | 状态 |
| :--- | :--- | :--- | :--- |
| `SRS-v1.1.docx` | 候鸟邮局_需求规格说明书(2).docx | V1.1 / 2026-12-02 | 需求实现基线（含 FR/DR/AT 与 18 个彩蛋） |
| `OOA-v1.0.docx` | 候鸟邮局_面向对象分析文档(2).docx | V1.0 / 2026-12-09 | 分析初稿 |
| `OOD-v1.0.docx` | FLYBIRD_面向对象设计文档(5).docx | V1.0 / 2026-12-16 | 初稿，待评审 |
| `resource-design-and-integration-v1.0.md` | 资源设计与工程对接文档.md | V1.0 / 2026-12-21 | 终稿交付版 |
| `resource-package-readme.md` | README.md（资源总包） | — | 资源包说明 |
| `audio-readme.txt` | assets/audio/AUDIO_README.txt | — | 音效清单/说明 |

## 已补充的输入

- **需求规格说明书 V1.1**：已从团队交付包补充为 `docs/baseline/SRS-v1.1.docx`，作为当前实现基线；旧版 V1.0 仍保留在 `docs/reference/` 作历史参考。
- **三关地图坐标表**：已以 `config/levels.json` 落地为唯一数据源（世界尺寸、邮局、邮箱、障碍、风源、回收点、窄道等）；当前为桌面端实现阶段补全的版本，待团队评审确认后定稿。

资源元数据在仓库根目录的 [resource_manifest.json](../../resource_manifest.json)；正式运行资源在根目录 `assets/`，与 `resources.qrc` 一起接入工程。
