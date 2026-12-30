<p align="center">
  <img width="128" height="128" src="assets/icons/qv2ray.png" alt="Qv2ray" />
</p>

<h1 align="center">Qv2ray for Apple Silicon</h1>

<p align="center">Apple 芯片 Mac 上的 Xray 图形客户端，核心和路由数据均已内置，安装后即可使用</p>

## 安装

需要 Apple 芯片的 Mac 和 macOS 13 或更高版本。

1. 从 [Releases](https://github.com/imvmi/Qv2ray/releases) 下载 DMG。如果列表为空，说明还没有发布版本。
2. 打开 DMG，把 `qv2ray.app` 拖到“应用程序”。
3. 首次打开时如果被系统拦截，请在“系统设置 → 隐私与安全性”中点击“仍要打开”。如果仍然打不开，在终端执行：

   ```bash
   xattr -dr com.apple.quarantine /Applications/qv2ray.app
   ```

## 使用

### 添加节点

- **分享链接或二维码**：点击主窗口的“导入”，粘贴链接（每行一个）或选择二维码图片。支持 `vless://`、`vmess://`、`trojan://`、`hysteria2://`、`ss://` 和 `ssd://`。
- **订阅**：点击“分组”，添加订阅并填写订阅地址，选择订阅类型后点击“更新订阅”。
- **手动填写**：点击“新建”。

支持 VLESS、VMess、Trojan、Hysteria2、Shadowsocks、SOCKS 和 HTTP 节点，不支持 SSR。

### 连接

双击节点即可连接，连接后会自动设置系统代理。通过菜单栏图标可以断开连接、开关系统代理，以及切换“绕过中国大陆”（默认开启）。

需要手动设置代理的软件，请使用以下默认地址，端口可以在“首选项 → 入站设置”中修改：

| 类型 | 地址 |
| --- | --- |
| HTTP | `127.0.0.1:8889` |
| SOCKS5 | `127.0.0.1:1089` |

### 更新

应用会检查新版本并提示。更新时下载新的 DMG，覆盖“应用程序”中的旧版本即可，节点和设置会保留。

## 常见问题

**旧节点无法连接**

Xray 不再支持 HTTP/2 传输、QUIC 传输和旧版 XTLS，请向服务商索取新的节点。

**使用自签名证书的节点无法连接**

Xray 不再支持“允许不安全的证书”。请编辑节点，在“固定证书 SHA-256”中填写服务器证书的 SHA-256。

**提示核心无法启动**

在“首选项 → 内核设置”中点击“恢复默认内核设置”，改用内置核心。

## 许可证

本项目源自已停止维护的 [Qv2ray](https://github.com/Qv2ray/Qv2ray)，以 [GPL-3.0](LICENSE) 发布。内置的 [Xray](https://github.com/XTLS/Xray-core) 使用 MPL-2.0，其他第三方组件见 [assets/credit.html](assets/credit.html)。

构建和发布步骤见[开发文档](docs/DEVELOPMENT.md)。
