# 第二阶段 · 官方工程规范化

本阶段先保留 Windows 模拟器、训练规则和 APTRAIN3 存档，再在 firmware/ 建立独立的官方工程。从 [FoloToy 官方 main](https://gitee.com/FoloToy/ai-passport) 创建 feature/archery-passport。遵循[官方创建指南](https://ai-passport.folotoy.cn/create/index.md)。本阶段仅构建和离线验证，禁止烧录、擦除、推送或发布。

## 开发边界

- 核实 passport-develop、passport-setup、passport-build、passport-device-test 和 passport-debug 五个官方 Skill 的来源、安装位置及可读性。仅在授权范围内使用。
- 配置 ESP-IDF 5.5.3、ESP32-C3、8 MiB Flash、无 PSRAM。保留官方 BSP、锁定依赖与默认分区。硬件适配和应用任务放在固件工程，射箭界面继续使用 LVGL，与 SDL2 分离。
- 训练复用原计分、五种弓、11 个预设、逐箭录入、历史与方向逻辑。按键回调只入队，显示访问受 LVGL 锁保护。工牌和 Windows 各自存储，设备不可直接使用桌面快照配额。
- 后续实机阶段验证电源管理、按键手感、资源峰值、训练记录恢复及不同硬件版本。本阶段不扩展赛事功能。

## 验收

最终交付执行完整 ./tools/validate.sh，包含静态验证和固件验证。--static 和 --firmware 用于单项排查。随后验证本轮 full.bin 对应的归档与 ELF。不得将原厂演示通过当作应用通过。保留完整失败或跳过项。
按 [Windows 构建说明](windows.md) 重跑核心 Debug 和模拟器 Release 构建及 CTest。分开记录构建、主机测试、设备测试及未验证项。

## Windows 复现

同一时间运行一轮验证。PowerShell 入口使用独占文件锁避免重复启动，新的 Windows Ninja 配置限制同时编译的任务数为 4。本轮已确认锁文件创建，Ninja 生成的编译池深度为 4。若固件构建未完成，不得将主机测试通过视作固件通过。

本机使用 D:\esp\ap553\idf 下的 ESP-IDF v5.5.3 和同级 tools 下的官方工具及 Python 环境。固件仓库来自官方 main 的 b2c65ce162dfe18803af60040a038ff136132af3，使用 feature/archery-passport。锁文件保留 LVGL 9.5.0 和 esp_lvgl_port 2.9.0。分区沿用 24 KiB NVS 和 0x10000 起始的 factory。Windows 模拟器仍按 docs/windows.md 独立构建。

新环境需要 Git for Windows、Python、Visual Studio 2022 的桌面 C++ 工作负载。在 PowerShell 7 执行以下命令。已有环境可从最后一条命令开始。

~~~powershell
$root = 'D:\esp\ap553'
git clone --recursive --branch v5.5.3 https://github.com/espressif/esp-idf.git "$root\idf"
$env:IDF_TOOLS_PATH = "$root\tools"
& "$root\idf\install.ps1" esp32c3
python -m pip install --target "$root\zigpkg" ziglang==0.13.0
./tools/validate-firmware.ps1
~~~

脚本从项目根目录调用 Git Bash 和官方 tools/validate.sh。Windows 适配器用 Zig 编译 C 测试，使用原生 Python 子进程启动 IDF，避免 MSYSTEM 令 idf.py 只打印警告便退出。增加的 C++17 用例运行固件目录中的训练、按键和编解码源码。官方原有测试保留，移除原厂演示后，演示专用测试按其原有条件跳过。固件输出为 firmware/build/FoloToy-AI-Passport-full.bin，按镜像 SHA-256 定位 build/firmware/ 下的归档并验证。

共享代码在上层 core、ports 和 ui 中修改。运行 python tools/sync-firmware.py --write 更新固件源码副本，默认不带参数只校验一致性。设备 AP 版本 1 的容量和恢复策略详见 [设备说明](../firmware/docs/archery.zh_CN.md)。在 firmware 目录使用 python tools/install_passport_skills.py --install 安装五个仓库级 Skill，再用 --check 验证。请在 firmware 打开新的 Codex 会话加载这些 Skill。
