# OneKVM DDNS Extension

English | [简体中文](README.zh-CN.md)

Update public DNS with ddns-go in -noweb mode. Supports Cloudflare, Aliyun, DNSPod, Tencent Cloud, and Huawei Cloud. inadyn is archived as of October 2025 and is not used.

> **Build note:** Release packages are built by the OpenEmbedded recipes in
> `onekvm-distro`; this repository does not provide a standalone release build.

## Install and enable

```sh
onekvm-plugin-manager enable ddns
onekvm-plugin-manager disable ddns
```

## License

GNU General Public License v3.0, see [`LICENSE`](LICENSE). Upstream binaries
keep their own licenses.
