# GitHub 自动发布

在 [Release 工作流](https://github.com/gzg0612/ArcheryPassport/actions/workflows/release.yml) 点击 **Run workflow** 并选择 main，可演练构建、验证和打包。从运行页的 Artifacts 下载 release-files。手动运行使用 v0.0.0-preview 作为文件名示例，即使选择已有标签也不会发布。

推送 main、提交拉取请求或手动运行 [Desktop parity](https://github.com/gzg0612/ArcheryPassport/actions/workflows/desktop.yml) 时，会测试 Windows 和 macOS，并在运行页提供独立的 `macos-arm64` 构建产物。

按 [AGENTS.md 的签名流程](../AGENTS.md#git-签名推送与发布)登录 GitHub CLI 并配置 HTTPS 凭据。先同步 main，完成测试和 README 更新，用 `git commit -S` 签名提交。确认当前分支是 main、工作区干净，且目标版本未被占用。将下面的示例版本号替换为本次版本，在仓库根目录执行。

```sh
tag=v1.2.3-beta.1
sha=$(git rev-parse HEAD)
git verify-commit "$sha" &&
  git tag -s "$tag" "$sha" -m "ArcheryPassport $tag" &&
  git verify-tag "$tag" &&
  test "$(git rev-parse "refs/tags/$tag^{commit}")" = "$sha" &&
  git push --atomic origin "${sha}:refs/heads/main" "refs/tags/${tag}:refs/tags/${tag}"
```

- `v1.2.3` 发布正式版，`v1.2.3-beta.1`、`v1.2.3-rc.1` 等带后缀的标签发布预发布版。推送后用 `gh` 分别[核对提交和标签的 Verified 状态](../AGENTS.md#github-验签验收)，再跟踪 Release 工作流，无需手工创建 Release。
- Windows Server 2022 用 VS 2022 x64 编译 Release，运行全部 CTest 后打包。Linux 检查共享源码，执行官方 `./tools/validate.sh --static` 和 ESP-IDF 5.5.3 的 `--firmware`，合并并复核固件归档。流程不会连接设备或烧录，实机验收需单独进行。
- macOS 15 ARM64 运行无图形和桌面两套 CTest。打包脚本检查架构、临时签名和动态依赖，生成并验证 DMG。应用未使用 Developer ID 签名或公证，下载后可能受到 Gatekeeper 限制。详见 [macOS 说明](macos.md)。
- 三个平台均通过后生成 Windows ZIP、`ArcheryPassport-<标签>-macos-arm64.dmg`、ESP32-C3 合并 BIN、源码 ZIP、LICENSE 和 SHA256SUMS.txt。在附件目录中可用 `sha256sum -c SHA256SUMS.txt` 核对文件，macOS 可用 `shasum -a 256 -c SHA256SUMS.txt`。
- 发布任务用 GitHub 自动提供的令牌创建草稿，回读验证附件后公开。只有该任务需要 contents: write。已有 Release 不覆盖。若上传中断，请检查同名草稿，确认可丢弃后删除草稿并保留标签，再重新运行失败的任务。不要移动已发布的标签。
