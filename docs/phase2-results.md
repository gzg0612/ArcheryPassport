# 第二阶段验证记录

## 已完成

- 官方仓库基线 b2c65ce162dfe18803af60040a038ff136132af3，应用分支 feature/archery-passport。未提交或推送。
- 在 firmware 中执行 python tools/install_passport_skills.py --install 和 --check，五项链接与 SKILL.md 均可读。新 Codex 进程发现五项仓库 Skill，均启用。
- ESP-IDF v5.5.3、ESP32-C3、RISC-V GCC 14.2.0、LVGL 9.5.0、esp_lvgl_port 2.9.0。官方 BSP、分区和依赖锁未改。
- python tools/sync-firmware.py 核对共享源码通过。使用 IDF 生成的编译参数对五个 C++ 源文件执行 -fsyntax-only 通过。

| 验证 | 结果 | 本机日志 |
| --- | --- | --- |
| build-core Debug | 24/24 | [CTest](../build-deps/phase2-win.log) |
| build-vs Release | 26/26，含字体与 SDL 冒烟测试 | [CTest](../build-deps/phase2-win.log) |
| ./tools/validate.sh --static | PASS，含仓库、字形、actionlint、射箭应用、BSP 及 Python 工具测试 | [静态验证](../build-deps/phase2-static.log) |
| ./tools/validate.sh --all | PASS，主机测试、固件构建、镜像合并及分区验证 | [完整日志](../build-deps/resume.log) |
| python tools/archive_firmware.py verify | PASS，已再次核对清单内各文件哈希和 ELF 身份 | [清单](../firmware/build/firmware/b7c908a91b1595f57ccd2d4a82248b8638bd45faa3fc26d2144071f645af25ff/manifest.json) |

## 构建与交付

本次使用 PowerShell 7 在项目根目录执行 ./tools/validate-firmware.ps1 -Mode all。已通过官方完整验证。factory 分区从 0x10000 开始，应用占 767744 / 8323072 字节。合并镜像为 833280 字节，起始地址 0x0，合并写入可能重置原有数据。应用单体不能写入 0x0。

- 合并镜像 SHA-256 为 b7c908a91b1595f57ccd2d4a82248b8638bd45faa3fc26d2144071f645af25ff
- 归档 ELF 与固件内嵌 ELF SHA-256 均为 e5033f0fb14aa005dedb6c4e981d145080ee230a0ea8cb99f064928969090387
- 归档目录为 firmware/build/firmware/b7c908a91b1595f57ccd2d4a82248b8638bd45faa3fc26d2144071f645af25ff
- 版本标识 b2c65ce-dirty 表示在官方基线上有未提交修改。校验后仅整理了两份 CMakeLists.txt 的文件末尾换行及更新交付文档。

早先两轮并发构建分别停在 864 和 25 步。恢复后单独执行完整门禁，包含相同的固件检查。已确认独占锁文件及深度为 4 的编译池。配置期间 IDF 提示 Missing kconfig option 并自动重新配置，最终通过。原厂演示已替换，演示专用测试按官方脚本跳过。

## 未验证

Device tests 未运行。未操作串口、烧录或擦除。实体按键、翻转显示、训练全流程、NVS 断电恢复、内存峰值、电量和休眠均需实机确认。无外部校时的日期显示为未知。设备快照上限 4096 字节，最多 32 场含草稿，每场最多 600 箭。
