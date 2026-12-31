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

1. 在 `dev` 的最新提交上创建并推送标签，标签是 `v` 加版本号，不需要修改任何文件：

   ```bash
   git tag v2.8.0
   git push origin v2.8.0
   ```

2. 等待 [CI](https://github.com/imvmi/Qv2ray/actions/workflows/macos-arm64.yml) 完成。对应的 Release 不存在时会自动创建，也可以直接在 GitHub 上创建带新标签的 Release。

应用的版本号取自标签，必须高于用户已安装的版本，“检查更新”才会提示。后缀可以省略；带后缀的标签（例如 `v2.8.0-beta.1`）是预发布版本，自动创建的 Release 会标记为预发布。标签格式不对时，CI 会立即报错，不会构建。

内部构建号是 7000 加上 CI 的运行序号，每个新标签都会自动增加，重跑同一次构建时不变。重命名工作流文件会让序号从 1 重新开始，届时需要调大 `macos-arm64.yml` 中的 7000。

本地构建使用当前提交之前最近的标签作为版本号，构建号为 0。没有标签时版本号是 0.0.0，可以先运行 `git fetch --tags`，或用环境变量 `_QV2RAY_VERSION_TAG_=v2.8.0` 指定。

## 目录结构

| 路径 | 内容 |
| --- | --- |
| `src/core` | 连接与订阅管理、配置生成、核心进程控制 |
| `src/ui` | 界面 |
| `src/plugins` | 内置插件：协议编辑器、订阅解析等 |
| `cmake`、`scripts` | 构建配置、DMG 构建与检查脚本 |
| `translations` | 界面翻译 |
| `test` | 单元测试 |
