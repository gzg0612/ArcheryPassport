# 第一阶段验证报告

测试使用 Windows x64、Visual Studio 2022 Community、MSVC 19.44、CMake 4.1。命令见 [Windows 构建说明](windows.md)。

| 构建 | CTest | 覆盖 |
| --- | --- | --- |
| Debug，BUILD_UI_SIM=OFF | [23/23 通过](core-tests.log) | 计分、训练、时钟、文件和页面状态机 |
| Release，BUILD_UI_SIM=ON | [25/25 通过](windows-tests.log) | 前述测试及 Glyphs、SDL_smoke |

- S01、S02 验证 10 含 X、M、缺失值和非法环值。T01～T11 覆盖示例统计、加权均环、同修订更正、条件隔离、恢复、补日期、删除、写满、最佳和全部 11 种预设的两种目标与自由练习。T08 只验证两个独立存储之间的隔离。T11 未验证多人比赛。T12 验证旧存档升级、五种弓的统计隔离、选择记忆、自定义和 50 米限制。
- U02～U05、Preferences、HistoryUI 测试去抖、长按、失焦、八次快速输入、撤销、未满组、失败回滚、昵称亮度、历史筛选、趋势和删除。Calendar 检查跨年自然周和闰日。Disk 使用真实临时文件，验证中断残片、重载、删除和损坏拒写。
- U09 验证两种界面方向下的长短按、长按逻辑上键返回一级、旧版固定模式兼容、保存失败及重启。SDL_smoke 对 240 × 320 个像素逐个比对旋转、局部刷新和恢复后的结果，并通过系统设置切换方向并截图。
- Glyphs 扫描界面源码中的非 ASCII 字符，检查 13、16、20 px 字形和大号计分字符。SDL_smoke 使用 SDL dummy 视频驱动，直接派发页面动作，校验三档窗口大小、六箭核对、总结、单点与两点趋势、取消删除和 100 次往返。错误截图使用注入提示，实际存储失败由无图形测试覆盖。
- 初版另以 Windows 窗口驱动启动可执行文件，用窗口消息发送数字键、Enter、方向键和 F12。原始截图显示已选中第二个预设，窗口正常退出。未进行真人长时间试用。命令行示例连续两次得到 9 箭 74 环、18 箭 148 环，均环均为 8.22。
- 编译时 LVGL 9.5.0 的 lv_obj_style.c 产生 MSVC C5287 枚举类型警告。未改动第三方源码。未测试 Linux、真实掉电、实机资源、联网或赛事。桌面模拟器不包含固件、对局或选举逻辑。

## 原始画面

![界面方向](screens/direction.png) ![上下颠倒](screens/inverted.png) ![倒置后长按实体下键返回首页](screens/controls.png)

![主页](screens/home.png) ![预设](screens/preset.png) ![新增弓种](screens/bows.png) ![确认](screens/setup.png)

![逐箭](screens/score.png) ![核对](screens/review.png) ![总结](screens/summary.png)

![趋势](screens/line.png) ![分布](screens/hits.png) ![删除](screens/delete.png)

![空记录](screens/empty.png) ![失败提示](screens/error.png) ![昵称](screens/nickname.png)

![单点](screens/trend.png) ![键盘输入](screens/keyboard.png)

