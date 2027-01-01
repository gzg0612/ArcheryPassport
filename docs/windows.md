# Windows x64 桌面版

## 运行

解压 Windows 发布包，保留同目录的 SDL2.dll，双击 passport_ui.exe。程序离线运行，每个用户同时只打开一个窗口。默认显示为 480 × 640，逻辑分辨率固定 240 × 320。按数字 1、2、3 切换整数倍，F12 保存原始 BMP，标题栏显示路径。数据位于 %APPDATA%\ArcheryPassport\Training。测试及命令行示例使用独立文件。

| 操作 | 结果 |
| --- | --- |
| ↑、↓、Enter | 菜单选择与确认。记分时上下增减，Enter 记一箭 |
| 长按 ↑ | 返回。记分页和核对页打开训练菜单 |
| 长按 ↓ | 撤销本组上一箭。编辑日期时设为待补 |
| 长按 Enter | 预览本组。总结页添加标签 |
| 窗口关闭 | 自动暂停，重新启动后选择继续训练 |

短按需至少 30 ms，长按为 650 ms。失焦会取消按键。首页的多人比赛仅提示暂未开放。设置可切换快速记分、修改昵称、调整显示亮度、查看存储余量或二次确认清空。昵称限 12 位大写英文字母、数字及短横线，上下选字符、确认追加、长按下撤销、长按确认保存。

## 界面方向和操作模式

在「系统设置」第 4 项按 Enter 翻转 180°，再次确认恢复。操作模式自动跟随界面，无法独立反转。所有页面始终以逻辑方向显示提示，长按逻辑 ↑ 返回，记分与核对页长按逻辑 ↑ 打开菜单，长按逻辑 ↓ 撤销。

| 界面 | 逻辑 ↑（返回或菜单） | 逻辑 ↓（撤销） |
| --- | --- | --- |
| 正向 | 实体 ↑ | 实体 ↓ |
| 上下颠倒 | 实体 ↓ | 实体 ↑ |

实体上下键的短按和长按同时互换，Enter、缩放键与 F12 保持不变。保存后立即生效，重启保留。截图保留实际显示方向。

## 试记 56 环

1. 进入个人训练，选复合弓 50 米、36 箭。确认页可向下查看弓种、距离、靶面、X 规则、日期、每组箭数与目标。回到首项确认开始。
2. 按 Enter 三次、↓、Enter 两次、↓、Enter。核对页应显示 10、10、10、9、9、8，组分 56、均环 9.33。再按确认封组。末组确认时自动保存一次。
3. 长按 ↑ 可暂停、更正指定组和箭、结束或放弃。提前结束可保留或放弃未满尾组。总结页上下翻组，长按确认添加标签，短按确认回首页。
4. 历史记录前两项提供条件筛选和训练量统计。选中场次后上下翻组，确认进入场次操作，查看趋势、个人最佳和命中分布，修改日期和标签或删除。趋势中上下选点，确认回看。

训练预设共 11 项，按下表顺序滚动选择。每种组合都提供完整轮次、半程和自由练习。18 米可选 60 或 30 箭，每组 3 箭。30 米、50 米可选 72 或 36 箭，每组 6 箭。自由练习每组 6 箭。

| 弓种 | 预设距离 | 列表序号 |
| --- | --- | --- |
| 反曲弓 | 18、30 米 | 1、2 |
| 复合弓 | 18、30、50 米 | 3～5 |
| 传统弓 | 18、30 米 | 6、7 |
| 光弓 | 18、30 米 | 8、9 |
| 美猎 | 18、30 米 | 10、11 |

18 米默认 40 cm 靶面，30 和 50 米默认 80 cm，可自行修改。靶面只作统计条件。自定义距离 1～100 米，50 米仅限复合弓。靶面 1～200 cm，每组 1～6 箭，目标 1～100 组。目标为 0 时进入每组 6 箭的自由练习。预设进入确认页后仍可编辑。上次参数复用时日期默认今天。

## 从源码构建

安装 Visual Studio 2022 的「使用 C++ 的桌面开发」、Windows SDK 和 CMake 3.20 或以上。在包含 CMakeLists.txt 的 ArcheryPassport 目录打开 PowerShell。依赖和生成的字体已随源码提供，无需网络、Node.js 或 ESP-IDF。

~~~powershell
cmake -S . -B build-vs -G "Visual Studio 17 2022" -A x64 -DBUILD_UI_SIM=ON
cmake --build build-vs --config Release --parallel 3
ctest --test-dir build-vs -C Release --output-on-failure --no-tests=error
.\build-vs\Release\passport_ui.exe
~~~

无图形构建默认关闭 BUILD_UI_SIM。以下命令独立测试核心、存储和导航。

~~~powershell
cmake -S . -B build-core -G "Visual Studio 17 2022" -A x64
cmake --build build-core --config Debug --parallel 3
ctest --test-dir build-core -C Debug --output-on-failure --no-tests=error
.\build-core\Debug\training_demo.exe
~~~

training_demo 在当前目录使用 demo.ap1，模拟两次创建引擎和草稿恢复，重复运行会累计历史。首次为 9 箭 74 环。Linux 核心构建可省略 -G 和 -A，尚未实测。

## 工程边界和依赖

- core/scoring 是纯头文件计分库。core/training 管理训练和统计。ports/platform.h 提供时钟，ITrainingStore 注入存储。ui/model 无图形依赖。ui/pages 和 ui/widgets 复用 LVGL 控件，platform/windows 保留 WinMain 和单实例互斥锁，platform/desktop 负责 SDL 输入和显示，platform/host 提供主机文件和时钟适配。
- [官方 BSP 锁文件](https://github.com/FoloToy/ai-passport/blob/c4072edd0be930b39f6d6c1e72c75012ee4c5a8a/dependencies.lock) 对应 ESP-IDF 5.5.3、esp_lvgl_port 2.9.0 和 LVGL 9.5.0。[组件声明](https://github.com/FoloToy/ai-passport/blob/c4072edd0be930b39f6d6c1e72c75012ee4c5a8a/components/bsp/idf_component.yml) 允许 ^9.5.0。桌面固定 [LVGL v9.5.0](https://github.com/lvgl/lvgl/tree/85aa60d18b3d5e5588d7b247abf90198f07c8a63) 的源码子集，MIT 许可。SDL 使用 [2.32.10 VC 开发包](https://github.com/libsdl-org/SDL/releases/tag/release-2.32.10) 的头文件、x64 导入库及 DLL，zlib 许可。许可文本在 third_party。
- [官方显示实现](https://github.com/FoloToy/ai-passport/blob/c4072edd0be930b39f6d6c1e72c75012ee4c5a8a/components/bsp/src/bsp_display_lvgl.c) 通过 bsp_lvgl_init 和 bsp_lvgl_lock/unlock 管理显示，使用单块 40 行缓冲。桌面 LVGL 使用 RGB565、20 ms 刷新周期、单块 20 行缓冲共 9600 字节。完整像素表面仅用于 SDL 缩放和截图。移植时应复用 BSP 缓冲，通过 bsp_button_init 回调投递事件。
- [官方分区](https://github.com/FoloToy/ai-passport/blob/c4072edd0be930b39f6d6c1e72c75012ee4c5a8a/partitions.csv) 的 NVS、PHY、factory 大小分别为 0x6000、0x1000、0x7f0000，没有训练专用分区。本阶段未修改分区。桌面存储会复制训练快照并在内存中保留历史，移植需改成分页和增量写入，另行实测无 PSRAM 设备上的堆、栈、Flash 磨损和断电恢复。
- 字体为 [Noto Sans CJK SC Medium](https://github.com/notofonts/noto-cjk/blob/main/Sans/OTF/SimplifiedChinese/NotoSansCJKsc-Medium.otf) 裁剪版，SIL OFL 1.1，许可见 ui/fonts/OFL.txt。源字体 SHA256 为 CA094F6B0001FB048CA39DDD797A0CDB0179E1E55C6561E111C49C3E6A61D7B7。更新文字后可在 PowerShell 7 用 npm install --prefix build-deps lv_font_conv@1.5.3，放置字体到 build-deps/medium.otf，执行 ./ui/assets/fonts.ps1，再构建并运行 Glyphs。

## 本地格式 APTRAIN3

沿用 training.ap1 文件。可读 APTRAIN1 和 APTRAIN2，首次成功写入后升级为 APTRAIN3，旧版程序无法读取升级后的文件。若需回退，请在运行新版前备份。弓种按上表顺序编码为 0～4，APTRAIN1 仅支持 0、1。首行是 APTRAIN3、空格、正文的 32 位 FNV-1a 十进制校验值，换行使用 LF。正文逐字段编码，依次为本地递增序号、快速模式、亮度、昵称、历史条数、倒置开关（0 或 1）、兼容模式位（写入 0，旧值 1、2 均按跟随处理）、上次计划、唯一草稿、按序号递增的历史场次。计划保存弓种、距离、靶面、X 开关、每组箭数、目标组数。场次保存序号、日期 YYYYMMDD（0 待补）、标签、修订、有效毫秒数、封组箭数、计划、实射数和箭值串。A 到 L 对应 M、1～10、X。无草稿时序号为 0。日期待补场次排在有日期的场次之后，按序号倒序。

每次操作先写同目录临时文件，刷新并关闭后替换正式文件。成功才更改内存状态。启动忽略临时残片，恢复草稿时处于暂停状态。校验失败或版本未知会禁止写入，保留原文件供人工恢复。关闭程序后可自行复制正式文件备份。桌面快照配额 16 MiB，写入时还需临时文件空间。未实现云端备份、损坏文件修复或其他版本迁移。

## 第三阶段电源模拟

首页从首项按 ↑、Enter 进入末项「系统设置」。按两次 ↑、Enter 可从首页首项进入「射箭工具」。进入系统设置后再按两次 ↑、Enter 进入电源管理（倒置时交换上下键）。确认循环调整并保存，长按逻辑上键返回。默认 30 秒降亮，60 秒息屏，5 分钟休眠，计时均从最后一次操作开始。息屏和休眠后第一次按键仅唤醒。窗口标题显示当前模拟状态，Windows 本身不会睡眠。

| 按键 | 模拟结果 |
| --- | --- |
| F5 | 空闲时间增加 30 秒。默认设置下按两次可测试息屏 |
| F6 | 空闲时间增加 5 分钟。默认设置下暂停、保存草稿并深睡 |
| F7 | 82%、19%、4%、未知之间循环。4% 持续 10 秒后触发保护 |
| F8 | 切换充电模拟，电量前加 +，充电时暂停低电保护 |

电源偏好单独保存在训练目录的 power1.txt。模拟电量不会写入个人数据。可在记分页按 F6，然后按一次 Enter，检查箭数不变，第二次 Enter 才会录箭。强制关闭窗口后再启动走冷启动草稿恢复流程。设备上的实际充电状态不可从官方 BSP 直接获得。
