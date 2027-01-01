# FoloToy AI Passport 射箭训练及竞赛系统

**v0.3.0-beta.8 更新了签名与发布指南。** 桌面应用和工牌固件源码与 beta.7 相同，已安装 beta.7 的用户无需升级或重新烧录。

Windows 和 [macOS Apple Silicon 原生演示版](docs/macos.md)支持个人训练、历史记录和休眠唤醒模拟。ESP32-C3 固件已通过官方构建和归档校验，尚未烧录或实机验收。多人联网比赛和主机选举尚未实现。

## 下载 v0.3.0-beta.8 测试版

> 启动桌面模拟器后，从首页首项按两次 ↑ 再按 Enter 进入[射箭工具](#射箭工具)。也可下载源码，打开[交互原型](prototype/index.html) 体验操作。

| 下载 | 使用说明 |
| --- | --- |
| [macOS Apple Silicon（DMG）](https://github.com/gzg0612/ArcheryPassport/releases/download/v0.3.0-beta.8/ArcheryPassport-v0.3.0-beta.8-macos-arm64.dmg) | 打开镜像，将 ArcheryPassport 拖入“应用程序”。仅支持 Apple 芯片。应用使用临时签名，未经 Apple 公证，系统可能阻止打开。[安装与构建说明](docs/macos.md) |
| [Windows x64 模拟器（ZIP）](https://github.com/gzg0612/ArcheryPassport/releases/download/v0.3.0-beta.8/ArcheryPassport-v0.3.0-beta.8-win64.zip) | 完整解压后双击 `passport_ui.exe`，保留同目录的 `SDL2.dll`。 |
| [ESP32-C3 工牌合并固件（BIN）](https://github.com/gzg0612/ArcheryPassport/releases/download/v0.3.0-beta.8/ArcheryPassport-v0.3.0-beta.8-esp32c3-full.bin) | 适用于本项目的 8 MiB Flash 分区方案，合并镜像起始地址为 `0x0`。**尚未实机验收，写入可能清除数据，请先备份。** [查看烧录步骤](#esp32-c3-固件烧录) |

[版本说明](https://github.com/gzg0612/ArcheryPassport/releases/tag/v0.3.0-beta.8) · [完整源码（ZIP）](https://github.com/gzg0612/ArcheryPassport/releases/download/v0.3.0-beta.8/ArcheryPassport-v0.3.0-beta.8-source.zip) · [SHA-256 校验文件](https://github.com/gzg0612/ArcheryPassport/releases/download/v0.3.0-beta.8/SHA256SUMS.txt)

### v0.3.0-beta.8 更新说明

- [发布指南](docs/releases.md)补充了用 GitHub CLI 认证、原子推送分支和签名标签，以及在 GitHub 上分别核对提交和标签签名的步骤。
- 本版仅更新文档。下载本版构建产物时，请使用同一版本的 `SHA256SUMS.txt` 校验文件。

### v0.3.0-beta.7 更新说明

- 发布提交和版本标签由 Mac 上的 SSH 密钥签名，可在 GitHub 上查看 Verified 标识。macOS 安装包仍使用临时签名，未经 Apple 公证。
- Windows、macOS 和 ESP32-C3 使用与 beta.6 相同的应用源码重新构建。请用本版的 `SHA256SUMS.txt` 校验下载文件。

### v0.3.0-beta.6 更新说明

- macOS 版与 Windows 版共用训练、计分和 LVGL 页面，支持三键操作、历史记录、射箭工具和电源模拟。按 1、2、3 切换窗口大小，F12 保存 240 × 320 原图。
- 两个平台共用计分一致性测试。GitHub Actions 会构建并校验 ARM64 安装镜像，发布时将 DMG 纳入 SHA-256 校验清单。
- 本次未改动 ESP32-C3 固件逻辑，已使用 beta.5 的工牌无需为桌面版更新重新烧录。

### v0.3.0-beta.5 更新说明

- 首页第 4 项改为「射箭工具」，第 5 项为「系统设置」。从首项按一次 ↑ 选中系统设置，再按一次 ↑ 选中射箭工具。
- 原型、Windows 模拟器和工牌共用界面的菜单顺序已同步。从工具或设置返回首页时，焦点保留在原入口。
- 新增编译检查和按键测试，确保今后新增功能时「系统设置」仍在最后。

### v0.3.0-beta.4 更新说明

本版为发布提交和版本标签添加了 SSH 签名，可在 GitHub 上查看 Verified 标识。下载后请使用同一版本的 `SHA256SUMS.txt` 核对附件。模拟器和固件功能与 v0.3.0-beta.3 相同，已经使用上一版的用户无需重新烧录。

### v0.3.0-beta.3 更新说明

- 首页新增「射箭工具」，可计算 AMO 拉距、按臂展估算拉距，或根据箭长和平衡点计算箭支 FOC。
- 仅 FOC 显示参考范围。选中「参考」行并按确认，可切换铝靶箭、A/C/C 靶箭、A/C/E 靶箭和猎箭。
- 更新交互原型、Windows 模拟器和 ESP32-C3 共用界面，支持逐位编辑、长按取消、倒置操作及休眠恢复。

### v0.3.0-beta.2 更新说明

本次更新集中在发布流程和使用文档。个人训练、计分和电源管理功能与上一测试版相同，已使用上一版的用户无需为此重新烧录。

- 新增 Windows 模拟器界面截图和 FoloToy 官方 Web 刷机图文教程，补充 PowerShell 固件校验和烧录步骤。
- 推送版本标签后，GitHub Actions 自动编译、测试、打包并发布附件。发布前会重新下载附件并核对 SHA-256。
- [本次自动发布](https://github.com/gzg0612/ArcheryPassport/actions/runs/52431251021)通过全部 27 项 Windows 测试和 ESP32-C3 官方构建与镜像验证。固件尚未经过实机验收。

## 开源协议

本项目采用 [GNU 通用公共许可证第 3 版（GPL-3.0）](LICENSE)。你可以按协议使用、修改和分发本项目。分发时请保留版权和许可声明。分发修改版时，应标明修改并按 GPL-3.0 授权。分发可执行程序或固件时，应按协议要求向接收者提供对应的完整源码。

FoloToy 官方固件基线保留 [MIT 许可证](firmware/LICENSE)。第三方组件和字体保留各自的许可及版权声明，详见 [LVGL](third_party/LVGL.txt)、[SDL2](third_party/SDL.txt) 和 [字体许可](ui/fonts/OFL.txt)。

## 开发进度

| 阶段 | 已完成的工作 | 验证结果 |
| --- | --- | --- |
| 第一阶段 · 个人训练 | C++17 计分库、Windows x64 模拟器、LVGL 界面、训练记录与统计 | [桌面测试通过](docs/results.md) |
| 第二阶段 · 工牌固件 | 接入官方 BSP、ESP-IDF 5.5.3、实体按键、屏幕和 NVS 存储，复用桌面训练逻辑 | [固件构建与归档校验通过](docs/phase2-results.md) |
| **第三阶段 · 电源管理** | 电量显示、自动降亮、息屏、深睡、唤醒恢复和 Windows 电源模拟 | [官方完整验证通过，待实机验收](docs/phase3-results.md) |
| v0.3.0-beta.3 · 射箭工具 | Windows 和工牌共用计算逻辑与 LVGL 界面，支持逐位输入和休眠恢复 | Windows CTest **28/28** 通过，ESP-IDF 5.5.3 构建、合并镜像与归档校验通过 |
| v0.3.0-beta.6 · macOS | Apple Silicon 原生应用、Retina 显示和 DMG 打包 | [Windows 与 macOS 各 29 项桌面测试通过，macOS 另通过 27 项无图形测试](https://github.com/gzg0612/ArcheryPassport/actions/runs/53102382283) |

实机仍需验证电量精度、各状态功耗、按键唤醒、页面恢复和断电后的数据完整性。

## 射箭工具

「射箭工具」位于首页第 4 项。从首项按两次 ↑ 再按 Enter 即可进入。「系统设置」始终位于首页末尾，从首项按一次 ↑ 再按 Enter 即可进入。

![新版首页，第 4 项射箭工具，最后一项系统设置](docs/screens/windows/home.png)

| AMO 拉距 | 臂展估算拉距 | 箭支 FOC |
| --- | --- | --- |
| ![支点距 667 毫米](docs/screens/windows/amo.png) | ![臂展 1778 毫米](docs/screens/windows/span.png) | ![猎箭 FOC 12%](docs/screens/windows/foc.png) |

### 输入测量值

1. 用 ↑ ↓ 选择工具，按 Enter 进入。首次显示的是示例值，请换成自己的测量值。
2. 选中要修改的字段，按 Enter 开始逐位编辑。输入单位为毫米，不足四位时在前面补零，例如 750 mm 输入 `0750`。
3. 用 ↑ ↓ 调整高亮数字，按 Enter 移到下一位。确认最后一位后显示结果。
4. 编辑时长按逻辑 ↑ 取消修改，其他时候长按逻辑 ↑ 返回上一级。屏幕颠倒时，物理上下键互换。

### AMO 拉距与臂展估算

| 工具 | 测量方法 | 计算示例 |
| --- | --- | --- |
| AMO 拉距 | 满弓时，沿箭轴量取箭尾槽底到握把支点垂线的距离。支点位于握把最深处 | 667 ÷ 25.4 + 1.75 ≈ **28.01 英寸** |
| 臂展估算拉距 | 双臂向两侧平伸，量取两手中指指尖之间的距离 | 1778 ÷ 2.5 ÷ 25.4 = **28.00 英寸** |

臂展只能粗估拉距。两种拉距工具均以英寸（in）显示结果，不标注参考范围。

### 箭支 FOC

FOC 表示整箭平衡点相对箭长中点向前偏移的距离占箭长的百分比。两项测量都从**箭尾槽底**开始。

- **箭长 L** 量到箭杆末端，不计箭头长度。
- **平衡点 A** 量到装好箭头、箭羽等全部配件后的整箭平衡点。若提示「请检查长度」，请确认两个数均大于零且 A 小于 L。

例如，箭长为 750 mm，平衡点为 465 mm，FOC 为 `(465 − 750 ÷ 2) ÷ 750 × 100% = 12.00%`。

选中「参考」行，按 Enter 循环切换箭种。切换时 FOC 数值保持不变，参考范围和判断随箭种变化。

| 箭种 | FOC 参考范围 | 12.00% 的判断 |
| --- | ---: | --- |
| 铝靶箭 | 7%–9% | 偏高 |
| A/C/C 靶箭 | 9%–11% | 偏高 |
| A/C/E 靶箭 | 11%–16% | 范围内 |
| 猎箭 | 10%–15% | 范围内 |

参考范围取自 [Easton 调弓指南第 32 页](https://eastonarchery.com/wp-content/uploads/2019/08/TuningGuideEaston.pdf#page=32)，上下限均计入范围。请按箭支类型选择，其他箭型可只看计算值。详见[测量方法与来源](docs/architecture.md#射箭工具)。

## Windows 模拟器界面

以下截图来自 Windows 版 LVGL 模拟器。示例选用复合弓 50 米半程训练，6 组共 36 箭，最终成绩为 324 环，平均每箭 9.00 环。成绩和电量均为模拟数据。

| 个人训练 · 选择预设 | 确认训练参数 | 快速记分 |
| :---: | :---: | :---: |
| ![选择复合弓 50 米训练预设](docs/screens/windows/preset.png) | ![确认 80 厘米靶面、6 组、每组 6 箭](docs/screens/windows/setup.png) | ![第一组已录入 5 箭，累计 48 环，第 6 箭候选值为 8 环](docs/screens/windows/score.png) |
| **训练总结** | **历史记录** | **电源管理** |
| ![完成 36 箭，累计 324 环，平均 9.00 环](docs/screens/windows/summary.png) | ![按日期查看已保存的复合弓 50 米训练记录](docs/screens/windows/history.png) | ![设置自动降亮、息屏、深度休眠和低电提醒](docs/screens/windows/power.png) |

## 已实现功能

### 个人训练

支持 **5 种弓、11 个弓种与距离组合**。反曲弓、复合弓、传统弓、光弓和美猎均支持 18 米、30 米，复合弓另支持 50 米。

| 距离 | 完整轮次 | 半程轮次 |
| --- | --- | --- |
| 18 米 | 60 箭，20 组 × 3 箭 | 30 箭，10 组 × 3 箭 |
| 30 米、50 米 | 72 箭，12 组 × 6 箭 | 36 箭，6 组 × 6 箭 |

- **训练设置**：选择完整轮次、半程或自由练习，支持自定义参数和复用上次设置。
- **记分**：逐箭录入、快速记分、撤销、更正、整组核对、暂停续练和提前结束。
- **总结与历史**：查看总环、平均环、逐组成绩、环值分布和趋势，支持筛选、标签和日期补录。
- **本地保存**：桌面与工牌分别离线存储。桌面版可读取旧存档，升级保存后旧版无法读取，需回退时请先备份。工牌容量限制见[设备说明](firmware/docs/archery.zh_CN.md)。

### 显示与电源

- 可设置昵称、亮度和屏幕方向。界面旋转 180° 后，上下键的短按和长按同时互换，始终长按逻辑 ↑ 返回或打开训练菜单。
- 默认空闲 30 秒降至 20% 亮度、60 秒息屏、5 分钟深睡。可在「系统设置 → 电源管理」调整时间。
- 息屏或深睡后的首次按键只唤醒。深睡前保存活动草稿，唤醒时恢复页面和候选环值。
- 电量低于 20% 时提醒，低于 5% 持续 10 秒后触发保存和休眠。工牌读取电量和电压，充电状态仅支持桌面模拟。

## 快速体验桌面模拟器

[下载 macOS Apple Silicon 安装包（DMG）](https://github.com/gzg0612/ArcheryPassport/releases/download/v0.3.0-beta.8/ArcheryPassport-v0.3.0-beta.8-macos-arm64.dmg)，将应用拖入“应用程序”后启动。Mac 键盘如默认控制系统功能，请配合 Fn 使用功能键。

[下载 Windows x64 模拟器（ZIP）](https://github.com/gzg0612/ArcheryPassport/releases/download/v0.3.0-beta.8/ArcheryPassport-v0.3.0-beta.8-win64.zip)，解压后双击 `passport_ui.exe`，或按 [Windows 构建说明](docs/windows.md) 从源码编译。

启动模拟器后进入「个人训练」，选择弓种、距离和轮次，在参数页确认开始。

| 操作 | 功能 |
| --- | --- |
| ↑ / ↓ / Enter | 选择与确认，记分页调节环值并录入一箭 |
| 长按逻辑 ↑ / ↓ | 返回或打开训练菜单 / 撤销本组上一箭 |
| 长按 Enter | 预览本组 |
| F5 / F6 | 模拟空闲 30 秒 / 5 分钟 |
| F7 / F8 | 切换模拟电量 / 模拟充电状态 |

在记分页按 F6 模拟深睡，再按一次 Enter 唤醒。确认箭数不变后，再按 Enter 录入下一箭。

[固件构建](docs/phase2.md) · [电源管理](docs/phase3.md) · [界面规范](docs/ui.md) · [架构与协议](docs/architecture.md) · [开发任务](docs/tasks.md)

## ESP32-C3 固件烧录

以下步骤适用于 **FoloToy AI Passport（ESP32-C3，8 MiB Flash）** 和本项目 `v0.3.0-beta.8` 合并镜像。推荐使用下方的网页刷机方法，无需安装 Python 或编译固件。两种方法任选一种即可。该版本已通过构建与镜像校验，尚未实机验收。

> [!WARNING]
> **仅在允许覆盖原固件及设备数据时继续。** 合并镜像从 `0x0` 写入，覆盖 NVS 和 PHY 数据区。请先另行保存训练历史、草稿和设置。设备不会自动保留旧固件用于回滚。
>
> 如需原地保留数据，请停止操作，先核对[分区布局与分段烧录条件](firmware/docs/development/engineering/firmware-layout.zh_CN.md)。不要把应用单体镜像写到 `0x0`，也不要将全片擦除作为常规步骤。

### 方法一 · FoloToy 官方 Web 刷机工具（推荐）

准备一台装有 **Chrome 或 Edge** 的电脑、一根支持数据传输的 USB-C 线和已开机的工牌。关闭串口监视器及其他可能占用设备的刷机页面。

#### 第一步 · 下载固件，打开刷机网页

[下载 ESP32-C3 合并固件](https://github.com/gzg0612/ArcheryPassport/releases/download/v0.3.0-beta.8/ArcheryPassport-v0.3.0-beta.8-esp32c3-full.bin)，将文件保存到电脑。文件名为 `ArcheryPassport-v0.3.0-beta.8-esp32c3-full.bin`。**无需解压，不要选 Windows 模拟器或源码 ZIP 包。**

用 USB-C 数据线连接工牌与电脑。在电脑浏览器打开 [FoloToy 官方 Web 刷机工具](https://tool.folotoy.cn/)，点击蓝色的 **「开始刷机」**，进入下方的操作区。这一步还不会写入固件。

![刷机工具首页，左侧蓝色按钮为开始刷机，右侧为查看日志](docs/screens/web-flasher/buttons.jpg)

#### 第二步 · 连接设备并选对串口

在网页 **「01 · 连接设备」** 区域保留默认波特率 `115200`，点击右侧的 **「连接设备」**。

![连接设备区域，右侧是连接设备按钮，左下方的波特率为 115200](docs/screens/web-flasher/connect.jpg)

浏览器会弹出串口列表。找到 **USB JTAG/serial debug unit**，选中后点击 **「连接」**。下图是官网给出的端口名称示例，具体编号以你的电脑为准。

![官方串口提示，Windows 显示 COM 编号，macOS 显示 cu.usbmodem 开头的设备名](docs/screens/web-flasher/port.jpg)

如果列表中有多个相似端口，先取消连接，拔插工牌并比较新增的端口。不能确定时请勿继续。

#### 第三步 · 选择一个 BIN 文件

在网页 **「02 · 选择固件」** 区域点击 **「选择 .bin 或 .zip 文件」**，只选择第一步下载的 `-esp32c3-full.bin` 文件。

![选择固件区域，中间的虚线框为文件选择入口，截图中尚未连接设备](docs/screens/web-flasher/select.jpg)

> 本教程的网页截图拍摄于未连接工牌时，因此文件选择框和写入按钮呈灰色。若无法选择文件，请先返回第二步，确认浏览器已获准连接工牌。

#### 第四步 · 核对地址，写入并等待重启

**点击前请核对三项内容**：只选了一个合并固件、写入地址为 `0x0`（即 `0x00000000`）、允许覆盖原固件和设备数据。若地址不符或无法确认，请停止操作。

在网页 **「03 · 写入与重启」** 区域点击右侧的 **「开始写入」**。下图显示按钮和进度条的位置，`0%` 表示尚未开始。

![写入与重启区域，右侧为开始写入按钮，下方为写入进度条](docs/screens/web-flasher/write.jpg)

等待进度达到 **100%** 且页面提示成功。期间不要拔线、刷新或关闭网页，也不要让电脑休眠。写入失败时可点击网页顶部的「查看日志」，再参考[常见问题](#常见问题)。

#### 第五步 · 检查工牌首页

工牌自动重启后，应显示「射箭助手」。下图为 v0.3.0-beta.5 Windows 模拟器的首页参考，实际昵称和电量可能不同。

![模拟器首页参考，显示个人训练、多人比赛、历史记录、射箭工具和系统设置](docs/screens/windows/home.png)

接下来请进行[烧录后检查](#烧录后检查)。**网页烧录成功后，无需再执行方法二。** 如果浏览器提示不支持连接，请先使用电脑上的最新版 Chrome 或 Edge 打开工具网址。

### 方法二 · Windows PowerShell 与 esptool 4.14.0

#### 1. 下载并校验合并镜像

从 [测试版发布页](https://github.com/gzg0612/ArcheryPassport/releases/tag/v0.3.0-beta.8) 下载以 `-esp32c3-full.bin` 结尾的文件和同一版本的 `SHA256SUMS.txt`，放入同一个目录。在下载目录打开 PowerShell，以下步骤使用同一窗口。若文件或哈希校验失败，请停止并重新下载。

```powershell
$bin = (Resolve-Path '.\ArcheryPassport-v0.3.0-beta.8-esp32c3-full.bin' -ErrorAction Stop).Path
$pattern = '^([0-9a-fA-F]{64})\s+' + [regex]::Escape((Split-Path -Leaf $bin)) + '$'
$entries = @(Select-String -LiteralPath '.\SHA256SUMS.txt' -Pattern $pattern -ErrorAction Stop)
if ($entries.Count -ne 1) { throw '请检查校验文件与固件版本是否一致' }
$expected = $entries[0].Matches[0].Groups[1].Value
if ((Get-FileHash -LiteralPath $bin -Algorithm SHA256).Hash -ne $expected) {
    throw '固件校验失败，请勿烧录'
}
'固件校验通过'
```

#### 2. 准备工具并确认设备

安装带 Python 启动器的 Python 3。先断开工牌，在独立环境中安装工具并查看现有串口。

```powershell
py -3 -m venv .venv-archery
$python = '.\.venv-archery\Scripts\python.exe'
& $python -m pip install 'esptool==4.14.0'
& $python -m serial.tools.list_ports -v
```

打开工牌电源，用支持数据传输的 USB-C 线连接电脑。再次运行下方命令，比较新增的端口，通常会显示 `USB JTAG/serial debug unit`。也可打开 Windows 设备管理器查看「端口 (COM 和 LPT)」。

```powershell
& $python -m serial.tools.list_ports -v
```

关闭占用串口的监视器和网页刷机工具。将示例 `COM7` 换成实际工牌端口，读取芯片和 Flash 信息。**无法确定目标端口、芯片不是 ESP32-C3 或容量不是 8 MB 时，请勿继续。**

```powershell
$port = 'COM7'
& $python -m esptool --chip esp32c3 --port $port flash_id
```

#### 3. 写入固件

确认数据可以覆盖后再执行。保持供电和 USB 连接稳定，避免电脑休眠。等待写入和校验完成，看到 `Hash of data verified` 且命令成功退出后再操作设备。

```powershell
& $python -m esptool --chip esp32c3 --port $port --baud 460800 write_flash 0x0 $bin
if ($LASTEXITCODE -ne 0) { throw '烧录失败，请检查上方错误信息' }
```

### 烧录后检查

- 等待设备自动重启。若写入成功后未自动启动，可手动关机再开机。
- 确认出现「射箭助手」首页，检查中文显示和上下键。进入「个人训练」试记一箭，再长按逻辑 ↓ 撤销。
- 默认空闲 60 秒后息屏，5 分钟后深睡。分别测试唤醒，确认首次按键不录箭、训练页面和箭数正确恢复。

### 常见问题

| 现象 | 处理方法 |
| --- | --- |
| 没有新增串口 | 确认工牌已开机，换用可传输数据的线缆或电脑直连 USB 口。 |
| 串口被占用或连接超时 | 关闭串口监视器，重新插拔并核对端口号。仍无法连接时查阅对应硬件版本的下载模式说明。 |
| 写入中断或校验失败 | 检查供电、线缆和文件哈希，确认端口后可将波特率降为 `115200` 重试。不要使用强制写入或全片擦除。 |

参考 [FoloToy 设备连接指南](https://ai-passport.folotoy.cn/guides/install-video-tutorial/) 和 [Espressif esptool 4.x 命令说明](https://docs.espressif.com/projects/esptool/en/release-v4/esp32c3/esptool/basic-commands.html)。

## HTML 参考原型

[浏览器原型](prototype/index.html) 用于演示早期界面和比赛流程。下方的模拟对手、排名和淘汰赛编排仅在原型中可用，正式应用使用 LVGL。

<details>
<summary>展开查看早期原型的操作路径和版本记录</summary>

### 试用界面

解压后双击 [prototype/index.html](prototype/index.html)。用 ↑、↓、Enter 或屏幕下方三个按钮操作。首页按确认，选择复合弓 50 米和 36 箭，确认进入记分页。试按「确认三次、下、确认两次、下、确认」，应得到 56 环。刷新清除演示记录。

### 模拟开赛流程 V0.4.2

首页 → 多人比赛 → 创建比赛 → 单一弓种 → 选择弓种及距离 → 比赛大厅 → 开始比赛。也可选择加入模拟房间，以参赛者身份选择房间并准备。按确认录完 6 箭，再确认提交。按个人实际成绩与三名模拟选手排序，确认查看 1 对 4、2 对 3 的半决赛。总环、10 含 X 和 X 数均相同时，示例抽签顺序为我、林风、夏禾、陈星。可从多人比赛重看上次榜单。长按上键可退出未完成比赛，须二次确认。比赛不写入训练历史。

本地演示仅覆盖排位和首轮编排，未连接其他设备。正式固件需执行架构中的入房、授权、复核、锁榜和晋级规则。

### 个人训练箭数预设 V0.4.3

选择弓种和距离后，再选择本次目标。50 米仅限复合弓。反曲弓切换时清除原有的 50 米选项，并提示重选。自定义距离、自由练习和复用上次设置均执行相同校验。

| 距离 | 完整轮次 | 半程轮次 |
|---|---|---|
| 18 米 | 60 箭，20 组 × 3 箭 | 30 箭，10 组 × 3 箭 |
| 30 米（两种弓）、50 米（仅复合弓） | 72 箭，12 组 × 6 箭 | 36 箭，6 组 × 6 箭 |

自由练习保留每组 6 箭，不限组数。记分页按每组箭数绘制箭位，显示当前组次和已录箭数。末组允许撤销，确认后自动结束并保存一次。提前结束保留实射箭数和原目标，不刷新该轮次纪录。历史按原场次参数渲染。多人比赛使用单独的赛事参数。

### 混合弓种个人赛 V0.5

- 创建比赛 → 混合弓种 → 18 米或 30 米 → 选择我的弓种 → 比赛大厅 → 开始比赛。保留单一弓种比赛。50 米仅开放复合弓单弓种赛。
- 加入模拟房间 → 选择混合房间 → 选择我的弓种 → 参赛大厅。组织者本人和每位参赛者独立选择反曲弓或复合弓。开赛前可更改自己的选择。大厅、排名和对阵逐人标注弓种。
- 俱乐部默认规则为统一距离、靶面、环值、箭数，同榜按原始总环排名，不加权。按同一张种子表跨弓种对阵。正式实现时混合赛所有淘汰场次统一为 15 箭累计制，同分加射，开赛前展示并锁定。单弓种赛沿用原赛制。
- 本地原型模拟其他三位选手，加入者确认准备后模拟房主启动比赛。演示范围为 6 箭排位到半决赛编排，不包含真实跨设备同步和淘汰赛记分。

</details>

## 自动发布

[查看 GitHub Actions 发布指南](docs/releases.md)，了解如何演练构建、推送版本标签和校验下载文件。
