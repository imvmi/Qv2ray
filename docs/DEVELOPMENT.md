# 开发文档

## 构建

需要一台 Mac、Xcode 命令行工具和 Qt 6.8（CI 使用 6.8.3）。

```bash
git clone --recursive https://github.com/imvmi/Qv2ray.git
cd Qv2ray
brew install cmake ninja node pkg-config
# QT_ROOT_DIR 指向 Qt 的 macos 目录
QT_ROOT_DIR=~/Qt/6.8.3/macos ./scripts/build-macos-arm64.sh
```

结果是 `build-macos-arm64/Qv2ray.dmg`。脚本会下载官方的 Xray 并核对 SHA-256；更换 Xray 版本时，需要同时修改脚本中的 `XRAY_VERSION` 和 `XRAY_SHA256`。

在 Apple 芯片 Mac 上，可以用下面的命令检查 DMG 的架构、依赖和签名，并试着启动应用：

```bash
./scripts/verify-macos-arm64.sh build-macos-arm64/Qv2ray.dmg
```

### CI

[`macos-arm64.yml`](../.github/workflows/macos-arm64.yml) 是唯一的工作流，只在创建标签时运行。它会构建 DMG，检查架构、依赖和签名，在 Apple 芯片机器上试着启动，然后把 DMG 和 SHA-256 校验文件上传到标签对应的 Release。任何一项检查失败都不会上传；如果 GitHub 没有空闲的 Apple 芯片机器，启动检查会被跳过，DMG 照常上传，并在运行页面给出警告。推送到分支或创建 PR 不会触发构建，合并前请在本地构建检查。

### 发布新版本

1. 修改 [`makespec/VERSION`](../makespec/VERSION) 并合并到 `dev`。版本号必须高于用户已安装的版本，应用的“检查更新”才会提示。
2. 在 `dev` 的最新提交上创建并推送标签，标签是 `v` 加版本号：

   ```bash
   git tag v2.8.0
   git push origin v2.8.0
   ```

3. 等待 [CI](https://github.com/imvmi/Qv2ray/actions/workflows/macos-arm64.yml) 完成。对应的 Release 不存在时会自动创建，也可以直接在 GitHub 上创建带新标签的 Release。

标签与 `makespec` 中的版本号不一致时，CI 会立即报错，不会构建。预发布版本在 [`makespec/VERSIONSUFFIX`](../makespec/VERSIONSUFFIX) 中填写后缀，例如 `-beta.1`，标签相应为 `v2.8.0-beta.1`，自动创建的 Release 会标记为预发布。

## 目录结构

| 路径 | 内容 |
| --- | --- |
| `src/core` | 连接与订阅管理、配置生成、核心进程控制 |
| `src/ui` | 界面 |
| `src/plugins` | 内置插件：协议编辑器、订阅解析等 |
| `cmake`、`scripts` | 构建配置、DMG 构建与检查脚本 |
| `translations` | 界面翻译 |
| `test` | 单元测试 |
