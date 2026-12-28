# 第三阶段电源管理验收

## 离线验证

- Build 通过。ESP-IDF v5.5.3、ESP32-C3、LVGL 9.5.0，基于官方 b2c65ce 的未提交应用修改。上轮在 323/1441 中断，重新运行 ./tools/validate-firmware.ps1 -Mode all，执行官方 ./tools/validate.sh --all 并验证归档。配置时 IDF 提示 Missing kconfig option 并重新配置，最终成功。[完整日志](../build-deps/phase3-final.log)
- Host tests 通过。仓库检查、232 个非 ASCII 字符覆盖、actionlint、共享训练与电源策略、BSP 和 Python 工具测试通过。原厂演示专用测试因已替换演示而跳过。
- Windows 核心 Debug 25/25，模拟器 Release 27/27。覆盖偏好落盘、异常值回退、临界电量、降亮、息屏、深睡、保存失败与记分页恢复。SDL 测试验证首次唤醒不录箭。[CTest 日志](../build-deps/win3.log)
- Device tests 未运行。未烧录、擦除或访问串口。
- Unverified 实际电量、功耗、外设休眠、唤醒键、RTC 保留与断电恢复尚待硬件验证。充电状态限模拟器。详见[策略与操作](phase3.md)。

## 固件

合并镜像 869856 字节，地址 0x0。合并写入可能重置设备数据。应用单体为 804320 字节，位于 0x10000，factory 容量 8323072 字节。ELF 符号表中 retained 位于 0x5000001c，占 240 字节。

- 合并 SHA-256 为 2d16942c198fc70a4f16b2539adee34a10f6cf82c541e51e47cc7dadae471b03
- ELF SHA-256 为 8bf4166d34e605cee47aa82193901ce36d2f07f7a088f5a83084177b0822bf77，与应用内嵌值一致
- [调试归档清单](../firmware\build\firmware\2d16942c198fc70a4f16b2539adee34a10f6cf82c541e51e47cc7dadae471b03/manifest.json)，逐文件复核通过

## 本机复验

~~~powershell
cmake --build build-core --config Debug
ctest --test-dir build-core -C Debug --output-on-failure
cmake --build build-vs --config Release
ctest --test-dir build-vs -C Release --output-on-failure
./tools/validate-firmware.ps1 -Mode all
python firmware/tools/archive_firmware.py verify firmware/build/firmware/2d16942c198fc70a4f16b2539adee34a10f6cf82c541e51e47cc7dadae471b03
~~~
