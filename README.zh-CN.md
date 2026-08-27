# OneKVM DDNS 扩展

[English](README.md) | 简体中文

用 ddns-go 的 -noweb 模式更新公网 DNS。支持 Cloudflare、阿里云、DNSPod、腾讯云、华为云。inadyn 已于 2025 年 10 月归档，本扩展不使用它。

> **构建说明：** 正式软件包由 `onekvm-distro` 中的 OE 配方构建；本仓库不提供
> 独立的正式构建流程。

## 安装与启用

```sh
onekvm-plugin-manager enable ddns
onekvm-plugin-manager disable ddns
```

## 许可证

GNU General Public License v3.0，见 [`LICENSE`](LICENSE)。随包提供的上游二进制
继续使用各自许可证。
