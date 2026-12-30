<p align="center">
  <img width="128" height="128" src="assets/icons/qv2ray.png" alt="Qv2ray" />
</p>

<h1 align="center">Qv2ray for Apple Silicon</h1>

<p align="center">内置 Xray 核心的 Qv2ray，只面向 Apple 芯片 Mac</p>

<p align="center">
  <a href="https://github.com/imvmi/Qv2ray/actions/workflows/macos-arm64.yml"><img src="https://github.com/imvmi/Qv2ray/actions/workflows/macos-arm64.yml/badge.svg?branch=dev" alt="macOS arm64 DMG" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPL%20v3-blue.svg" alt="License: GPL v3" /></a>
</p>

## 关于本仓库

[Qv2ray](https://github.com/Qv2ray/Qv2ray) 是用 C++ 和 Qt 编写的 V2Ray 图形客户端，上游已于 2021 年 8 月停止维护，最后的版本是 v2.7.0。

本仓库从上游的 `dev` 分支继续，目标只有一个：生成能在 Apple 芯片 Mac 上原生运行的 DMG。与上游的主要区别：

| | 上游 Qv2ray | 本仓库 |
| --- | --- | --- |
| 平台 | Windows、Linux、macOS | 仅 macOS (arm64) |
| 核心 | V2Ray，需要自行安装 | [Xray](https://github.com/XTLS/Xray-core)，内置在 DMG 中 |
| `geoip.dat`、`geosite.dat` | 需要自行准备 | 随 Xray 一起内置 |
| Qt | 主要为 Qt 5 | Qt 6 |

> [!NOTE]
> 项目仍在开发中，还没有发布正式版本，也还没有在日常使用中验证过。

## 功能

- **协议**：VLESS、VMess、Shadowsocks（含 2022 加密方式）、SOCKS、HTTP
- **传输方式**：TCP、WebSocket、gRPC、XHTTP、HTTPUpgrade、mKCP
- **安全**：TLS、REALITY，以及 VLESS 的 `xtls-rprx-vision` 流控
- **导入**：分享链接（`vless://`、`vmess://`、`ss://`、`ssd://`）和订阅（Base64、SIP008）
- **路由**：基于 `geoip.dat` 和 `geosite.dat` 的分流规则

Trojan、SSR 等其他协议依赖 Qv2ray 插件，本仓库不提供这些插件。为 Intel Mac 编译的插件无法加载。

### 不再支持的旧节点

Xray 已移除 HTTP/2 传输、QUIC 传输和旧版 XTLS（`security: xtls`），使用它们的节点无法启动。`allowInsecure` 也已移除：这类节点现在会校验证书，使用自签名证书时请改为填写证书的 SHA-256。

## 安装

需要 Apple 芯片的 Mac 和 macOS 13 或更高版本，不支持 Intel Mac。

1. 获取 DMG。目前没有正式版本，可以登录 GitHub 后打开 [Actions](https://github.com/imvmi/Qv2ray/actions/workflows/macos-arm64.yml) 中成功的构建，下载 `Qv2ray-macOS-arm64`，或者[自行构建](#构建)。
2. 打开 DMG，把 `qv2ray.app` 拖到“应用程序”。
3. DMG 使用 ad-hoc 签名，没有经过 Apple 公证。如果首次打开时被系统拦截，请在“系统设置 → 隐私与安全性”中选择“仍要打开”，或执行：

   ```bash
   xattr -dr com.apple.quarantine /Applications/qv2ray.app
   ```

不需要另外安装核心。如果想使用其他核心，可以在首选项中指定路径。

## 构建

需要一台 Mac、Xcode 命令行工具和 Qt 6.8（CI 使用 6.8.3）。

```bash
git clone --recursive https://github.com/imvmi/Qv2ray.git
cd Qv2ray
brew install cmake ninja node pkg-config
# QT_ROOT_DIR 指向 Qt 的 macos 目录
QT_ROOT_DIR=~/Qt/6.8.3/macos ./scripts/build-macos-arm64.sh
```

结果是 `build-macos-arm64/Qv2ray.dmg`。脚本会下载 vcpkg 并编译 gRPC，所以首次构建较慢；它还会下载官方的 Xray 并核对 SHA-256。Xray 的版本由脚本中的 `XRAY_VERSION` 指定。

在 Apple 芯片 Mac 上，可以用下面的命令检查 DMG 的架构、依赖和签名，并试着启动应用：

```bash
./scripts/verify-macos-arm64.sh build-macos-arm64/Qv2ray.dmg
```

### CI

[`macos-arm64.yml`](.github/workflows/macos-arm64.yml) 是唯一的工作流。推送到 `dev`、创建或更新 PR 时，它会构建并检查 DMG；发布 Release 时，还会把 DMG 和 SHA-256 校验文件附加到该 Release。

### 发布新版本

应用的“检查更新”读取[本仓库的 Releases](https://github.com/imvmi/Qv2ray/releases)。发布时先修改 [`makespec/VERSION`](makespec/VERSION)，再用对应的标签（例如 `v2.8.0`）创建 Release。版本号必须高于用户已安装的版本，应用才会提示更新。

## 目录结构

| 路径 | 内容 |
| --- | --- |
| `src/core` | 连接与订阅管理、配置生成、核心进程控制 |
| `src/ui` | 界面 |
| `src/plugins` | 内置插件：协议编辑器、订阅解析等 |
| `cmake`、`scripts` | 构建配置、DMG 构建与检查脚本 |
| `translations` | 界面翻译 |
| `test` | 单元测试 |

## 致谢

感谢 [Qv2ray](https://github.com/Qv2ray/Qv2ray) 的开发者、翻译者和贡献者，以及 [Project X](https://github.com/XTLS) 和 [V2Fly](https://github.com/v2fly) 社区。

## 许可证

Qv2ray 以 [GPL-3.0](LICENSE) 发布。DMG 内置的 Xray 使用 MPL-2.0，其他第三方库和资源见 [assets/credit.html](assets/credit.html)。
