# macOS Apple Silicon 演示版

## 直接运行

从 [Releases](https://github.com/gzg0612/ArcheryPassport/releases) 选择带有 `-macos-arm64.dmg` 附件的版本，或下载 [Actions 构建产物](releases.md) 并解压。打开 DMG，把应用拖入 Applications，再从“应用程序”启动。应用仅含 arm64 架构，无需 Rosetta、Homebrew 或另装 SDL。构建时使用本机临时签名，未用 Developer ID 签名或公证。通过网络分发时，Gatekeeper 可能阻止打开。

## 从源码构建

在 Apple Silicon Mac 上使用 Xcode Command Line Tools 的 Apple Clang、CMake 3.21 以上和 Ninja。预设使用 C++17，部署目标为 macOS 11.0。尚未逐个验证各系统版本。缺少开发工具时运行 `xcode-select --install`，待安装完成后可用 Homebrew 安装 `brew install cmake ninja`。

在仓库根目录运行以下命令。

~~~sh
cmake --preset macos-arm64
cmake --build --preset macos-arm64
ctest --preset macos-arm64 --no-tests=error
open build/macos-arm64/ArcheryPassport.app
~~~

LVGL 9.5.0 和字体来自仓库。首次配置从 [SDL 官网](https://www.libsdl.org/release/SDL2-2.32.10.tar.gz) 获取 2.32.10 源码并校验 SHA-256。离线时用下列配置命令指定预先下载的官方源码，后续构建命令不变。仓库中同名的 Windows 包仅供 Windows 使用。

~~~sh
cmake --preset macos-arm64 -DSDL2_SOURCE_ARCHIVE="$HOME/Downloads/SDL2-2.32.10.tar.gz"
~~~

## 操作与数据

- ↑、↓ 移动或调整箭值，Return 确认。长按 650 ms 分别返回或打开训练菜单、撤销、预览。翻转显示后上下键随方向交换。详见[训练操作与 56 环示例](windows.md#试记-56-环)。
- 数字键 1、2、3 切换 240 × 320、480 × 640、720 × 960 点，默认 2 档。Retina 按屏幕背板像素以最近邻放大。小屏幕使用 1 或 2 档。
- F12 保存当前方向的 240 × 320 BMP。F5 至 F8 用于[电源模拟](phase3.md)。若功能键默认控制系统，请同时按住 Fn 或地球仪键。
- 在 Finder 中按 ⇧⌘G，输入 `~/Library/Application Support/ArcheryPassport/Training/`。该目录保存训练历史和草稿 `training.ap1`、电源设置 `power1.txt` 及截图。使用与 Windows 相同的 APTRAIN3 格式。关闭窗口时暂停训练，重启可继续。文件锁限制同一用户同时运行一个训练窗口，退出后自动释放，锁文件可以保留。

## 自动化测试

以下命令不需要 SDL、LVGL、图形会话或网络。

~~~sh
cmake --preset macos-headless
cmake --build --preset macos-headless
ctest --preset macos-headless --no-tests=error
(cd build/macos-headless && ./training_demo)
~~~

命令行示例会累加当前目录的 demo.ap1。首次运行应为 9 箭 74 环，均环 8.22。Windows 和 macOS 的 CTest 共用 ScoreParity 用例，覆盖 M 到 X 的全部箭值、尾组和重新加载，预期 14 箭 75 环、均环 5.36、10 含 X 共 3 箭、X 共 2 箭。Desktop parity 工作流可在推送 main、拉取请求或手动触发后分别检查两个平台。

桌面预设另测字形和 SDL 隐藏窗口，CTest 默认使用 dummy 驱动。在已登录的图形会话下可运行下列命令检查真实 Cocoa 输出尺寸。测试将合成数据截图写入当前目录，不访问个人训练目录。

~~~sh
mkdir -p build/cocoa
(cd build/cocoa && SDL_VIDEODRIVER=cocoa ../macos-arm64/ArcheryPassport.app/Contents/MacOS/ArcheryPassport --smoke)
~~~

## 制作 DMG

运行 `./tools/package-macos.sh`，可追加上述离线配置参数。脚本构建并运行测试，检查 arm64 架构、签名和动态依赖，生成并校验 `dist/ArcheryPassport-arm64.dmg`，同名镜像会被替换。SDL2、LVGL 和字体静态链接，应用仅动态加载 macOS 系统库。许可证在应用包的 Contents/Resources 中。
