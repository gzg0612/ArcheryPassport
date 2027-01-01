# FoloToy AI Passport 射箭比赛系统

本文件供 Codex 在本仓库开发时使用。当前交付包含 Windows 和 macOS 模拟器、ESP32-C3 固件和浏览器参考原型。开发 UI 前阅读 [界面规范](docs/ui.md) 和任务中的 UI 专项路线。

## 开始工作

1. 阅读 [架构与协议](docs/architecture.md) 和 [开发任务与验收](docs/tasks.md)。检查现有代码、构建脚本和工作区改动。保留用户已有实现及无关改动。
2. 按用户指定的任务工作。若用户要求从头开发，先完成 M1，实际运行测试，再按依赖顺序推进。用中文报告已实现范围、测试命令、结果和未验证项。
3. 若仓库已有构建规范，沿用现有目标并同步更新任务中的命令。新仓库默认 C++17、CMake、CTest。首阶段无需安装 ESP-IDF。
4. 将比赛规则、复制协议写成可在 Windows 和 Linux 上运行的纯 C++。通过接口注入单调时钟、随机源、存储和传输。硬件回调只复制有界数据并投递队列。
5. 仅在固件层引用 ESP-IDF、FoloToy BSP 和 FreeRTOS。LVGL 可由桌面和工牌共用的 UI 层及平台适配层引用。SDL2 仅用于桌面，核心逻辑不依赖图形库。接入前核对官方仓库实际接口、版本和分区，记录固定版本。没有实机时明确标记未验证。
6. 每次改变比赛规则或协议都补充对应测试。修改磁盘或线上格式时更新版本号、兼容策略和文档。序列化逐字段编码，禁止直接发送或落盘整个 C++ 结构体。

## Git 签名、推送与发布

本仓库所有新提交和版本标签都必须签名，推送后逐一确认 GitHub 显示 **Verified**。沿用 Mac 发布 `v0.3.0-beta.7` 的流程。由本地 Git 创建并保留 SSH 签名，统一通过 GitHub CLI（`gh`）认证推送、跟踪 Actions 和管理 Release。仅在用户要求推送或发布时执行相应的远端操作。

### 身份与凭据

- 确认 `git remote get-url --push origin` 为 `https://github.com/gzg0612/ArcheryPassport.git`，用 `gh api user --jq .login` 核对账号 `gzg0612`。缺少登录时使用 `gh auth login --hostname github.com --git-protocol https --web`，由用户完成授权。首次配置或凭据助手失效时运行 `gh auth setup-git --hostname github.com`。
- 这台 Mac 使用 `AndrewGao` 和 `12960747+gzg0612@users.noreply.github.com`。核对 Git 生效配置 `gpg.format=ssh`、`user.signingkey` 指向本机已登记为 GitHub Signing Key 的公钥、`commit.gpgsign=true`、`tag.gpgsign=true`。保留本机钥匙串、SSH 代理及 `gpg.ssh.allowedSignersFile` 配置。禁止将私钥、口令、令牌或验证码写入仓库或日志。
- 认证或签名失败时停止推送，修复后重试。禁止关闭签名、用 Deploy Key 替代 CLI 登录、通过 API 重建提交、临时改写发布工作流或强推覆盖历史。

### 提交与推送

1. 检查 `git status -sb`，推送前执行 `git fetch origin --tags` 并核对目标分支。只暂存本次任务文件，运行相关测试、`git diff --cached --check` 并审阅暂存差异。
2. 用 `git commit -S -m "提交说明"` 创建签名提交。执行 `git verify-commit HEAD`，对本次将推送的每个新提交也要逐一验签。变基或修改提交后重新签名并复验。
3. 普通推送用 `git push origin HEAD:refs/heads/$branch`，其中 `branch` 为已确认的目标分支，Git 通过 `gh` 获取 HTTPS 凭据。发布时改用下方原子推送。推送后核对远端分支与预期提交 SHA，并按下方规则检查 GitHub 验签结果。

### 版本发布

1. 从同步的 `main` 开始，检查 `gh release list`、本地及远端标签，确认新版本 `tag` 未占用。更新 README 的下载链接、版本说明及示例文件名，保留历史版本记录。按上述步骤测试并签名提交，确认工作区干净。
2. 按[发布指南](docs/releases.md)创建签名附注标签并原子推送。标签必须指向已验签的发布提交。仅靠推送版本标签触发 `release.yml`，不要手工创建同名 Release。
3. 用 `gh run list --workflow release.yml --event push --commit "$sha"` 找到对应标签的运行，执行 `gh run watch "$run_id" --exit-status`。用 `gh release view "$tag" --json url,isDraft,isPrerelease,assets` 核对公开状态、正式版或预发布标记、六个附件和 README 链接。确认工作流回读附件并通过 SHA-256 校验。

### GitHub 验签验收

对每个新提交设置 `sha` 为其完整 SHA。发布时再核对远端标签对象，不能只验证标签指向的提交。以下命令在仓库根目录执行，后两条仅用于版本发布，届时 `sha` 应为发布提交。

```sh
gh api "repos/{owner}/{repo}/commits/$sha" --jq '[.sha, .commit.verification.verified, .commit.verification.reason]'
gh api "repos/{owner}/{repo}/git/ref/tags/$tag" --jq '[.object.type, .object.sha]'
gh api "repos/{owner}/{repo}/git/tags/$(git rev-parse "refs/tags/$tag")" --jq '[.object.sha, .verification.verified, .verification.reason]'
```

提交与标签的验签结果都必须是 `true` 和 `valid`。远端标签类型须为 `tag`，对象 SHA 须与本地标签对象一致，标签目标须与发布提交 SHA 一致。只有本地验签和 GitHub 验签都通过才能报告 Verified。失败时说明具体原因，禁止移动已发布标签。交付时给出提交、标签、Actions 和 Release 的适用链接及未验证项。

## 必须保持的行为

- 本地草稿、待确认请求、已提交记录分别存储。只有已提交记录影响排名、晋级和冠军。
- 正式提交要求固定三台投票设备中的多数持久化。单机演示适配器仅用于模拟测试。
- 同一请求重传只生效一次。换主、重启和快照恢复后仍要去重。
- 赛制、名单、投票成员和种子表均有明确版本。以已提交的输入重放时，各设备得到相同结果。
- 投票资格与参赛资格分开。首版禁止自动替换投票成员或失去多数后强制开赛。
- 示例成绩均为合成数据。禁止把真实选手资料、设备密钥写入代码、测试夹具或日志。

## 个人训练

按架构第 8 节和任务 P1、P2 实现。用户要求个人训练时优先 P1。只有计分规则可与赛事共用，本人训练数据不得写入赛事日志或随赛事复制。保持单台设备离线可用。跨场均环按实际箭数加权。
