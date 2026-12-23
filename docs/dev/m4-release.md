# M4 实现记录：测试与发布

> 历史记录：本页记录 M4 阶段的构建与发布包（`D:\flybird-dev\dist\FlyBird-M4-win64.zip`）。SRS V1.1 整合后的当前发布包为 `dist/FlyBird-SRS-v1.1-win64.zip`，验证与路径见 [srs-v11-integration.md](srs-v11-integration.md)。

记录时间：2026-12-22。M4 范围经确认是“测试与发布”。

## 构建与测试

- 构建类型：Release（MinGW 13.1.0、Qt 6.9.2 MinGW 64-bit、CMake 3.30.5、Ninja、C++17）。
- 源码入口：ASCII 链接 `D:\flybird-dev\src`；发布构建目录：`D:\flybird-dev\build-release`。
- Release CTest：**14/14 通过**，总耗时约 15.0 秒。
- Debug CTest：**14/14 通过**。
- 真实 Windows 平台的 Release UI 测试：**8 项通过**（菜单/装载/运行/暂停/重试、焦点丢失、空选择、帮助页、三关加载、彩蛋气泡）。
- UI 测试使用临时存档并关闭音效，不修改本机真实存档。

## 发布包

- 部署目录：`D:\flybird-dev\dist\FlyBird`
- 发行压缩包：`D:\flybird-dev\dist\FlyBird-M4-win64.zip`（约 43.5 MB，31 个文件）
- SHA-256：`67d70ca528cc9c0781ca20a74f630d01f65ed56e4cf13c013c0a6e828bdbec85`
- 校验文件：`D:\flybird-dev\dist\FlyBird-M4-win64.sha256.txt`
- 随包说明：`dist\FlyBird\release-readme.txt`
- 部署命令：
  ```powershell
  windeployqt.exe --release --compiler-runtime --no-translations `
      --dir D:\flybird-dev\dist\FlyBird `
      D:\flybird-dev\dist\FlyBird\FlyBird.exe
  ```
- 包内包含 `FlyBird.exe`、Qt6 Core/Gui/Widgets/Multimedia/Network/Svg、MinGW 运行库、platforms/imageformats/multimedia 等插件及 FFmpeg 解码组件；不依赖开发机上的 Qt 安装。
- 未签代码签名，Windows SmartScreen 可能提示未知发布者；当前没有 MSI/安装器，采用绿色压缩包。

## 启动与运行基线

- 从 `dist\FlyBird\FlyBird.exe` 启动，两次实测约 **0.9～1.1 秒**出现主窗口。
- 启动后立即：工作集约 148.6～152.6 MB、私有约 81～84 MB。
- 闲置约 1.8 分钟后：工作集约 201.3 MB、私有约 138.8 MB，进程仍正常运行；增长主要发生在启动和界面缓存阶段，未见崩溃。该数据是一次短时基线，不是长时间稳定性测试。
- 发布版 UI 测试在 1920×1080 截图环境（150% DPI）下检查了主菜单、帮助页、三关装载页、HUD、风场和彩蛋气泡。
- 当前已启动的发行版进程：`D:\flybird-dev\dist\FlyBird\FlyBird.exe`。

## 可复现步骤

```powershell
$dev = 'D:\flybird-dev'
$env:PATH="$dev\mingw1310_64\bin;$dev\qt\6.9.2\mingw_64\bin;$dev\Ninja;$env:PATH"

cmake -S "$dev\src" -B "$dev\build-release" -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH="$dev\qt\6.9.2\mingw_64" `
  -DCMAKE_CXX_COMPILER="$dev\mingw1310_64\bin\g++.exe" `
  -DCMAKE_MAKE_PROGRAM="$dev\Ninja\ninja.exe"
cmake --build "$dev\build-release"
ctest --test-dir "$dev\build-release" --output-on-failure
```

## 仍待处理

- 需求 V1.1 的正式 18 个彩蛋阈值/台词与三关正式坐标仍缺失；当前为临时规则/临时地图，详见 [m3-implementation.md](m3-implementation.md)。
- 长时间（数小时）稳定性与真实音频硬件故障注入未做。
- 邀请 collaborator、分支保护、GitHub Milestones/Issues、Qt Creator 仍未配置。
- GitHub Release 尚未创建（当前只有本地 zip 与仓库提交）。
