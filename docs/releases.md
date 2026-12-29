# GitHub 自动发布

在 [Release 工作流](https://github.com/gzg0612/ArcheryPassport/actions/workflows/release.yml) 点击 **Run workflow** 并选择 main，可演练构建、验证和打包。从运行页的 Artifacts 下载 release-files。手动运行使用 v0.0.0-preview 作为文件名示例，即使选择已有标签也不会发布。

确认目标提交后，从干净的 main 分支推送一个新标签。以下版本号仅作示例。

```sh
git pull --ff-only origin main
git tag -a v0.3.0-beta.2 -m "ArcheryPassport v0.3.0-beta.2"
git push origin refs/tags/v0.3.0-beta.2
```

- `v1.2.3` 发布正式版，`v1.2.3-beta.1`、`v1.2.3-rc.1` 等带后缀的标签发布预发布版。请用 Git 推送标签，无需手工创建 Release。
- Windows Server 2022 用 VS 2022 x64 编译 Release，运行全部 CTest 后打包。Linux 检查共享源码，执行官方 `./tools/validate.sh --static` 和 ESP-IDF 5.5.3 的 `--firmware`，合并并复核固件归档。流程不会连接设备或烧录，实机验收需单独进行。
- 两项均通过后生成 Windows ZIP、ESP32-C3 合并 BIN、源码 ZIP、LICENSE 和 SHA256SUMS.txt。在附件目录中可用 `sha256sum -c SHA256SUMS.txt` 核对文件。
- 发布任务用 GitHub 自动提供的令牌创建草稿，回读验证附件后公开。只有该任务需要 contents: write。已有 Release 不覆盖。若上传中断，请检查同名草稿，确认可丢弃后删除草稿并保留标签，再重新运行失败的任务。不要移动已发布的标签。
