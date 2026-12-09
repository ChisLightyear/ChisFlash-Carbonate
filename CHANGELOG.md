# Changelog

## RC39.03 · 2026-12-09

RC39.03 carries forward the RC39-SYNC firmware and updates the version returned by the existing `55 AA` query. The result identifies both the release and the PCB.

| PCB | Version reported by RC39 and RC39-SYNC | Version reported by this release | HEX for STC-ISP |
| --- | --- | --- | --- |
| Modified | `RC39-JRBASE` | `RC39.03` | `ChisFlash_RC39.03_Modified_PCB.hex` |
| Original | `RC39-O-JRBASE` | `RC39.03-O` | `ChisFlash_RC39.03-O_Original_PCB.hex` |

Choose the HEX for your PCB. Connect with FlashGBX Rescue to see the firmware version. In a WaterClient build with Carbonate version detection, click **Refresh** and read the version next to the COM port or in the log.

This is the third organization release after RC39 and RC39-SYNC. Minor revisions advance to `RC39.04`, and the next major feature release starts at `RC40.01`. The original PCB carries the `-O` suffix.

Both images were built with SDCC 4.6.0. WaterClient passed 263 offline checks, including parsing the new replies from both boards. Hardware flashing and cartridge testing are pending for this release.

<details>
<summary>中文</summary>

## 固件版本识别

RC39.03 沿用 RC39-SYNC 固件，更新了现有 `55 AA` 查询返回的版本号。现在可以从设备回包看出发布版本和板型。

| 板型 | RC39 和 RC39-SYNC 的回包版本 | 本版回包版本 | STC-ISP 烧录文件 |
| --- | --- | --- | --- |
| 改版板 | `RC39-JRBASE` | `RC39.03` | `ChisFlash_RC39.03_Modified_PCB.hex` |
| 原版板 | `RC39-O-JRBASE` | `RC39.03-O` | `ChisFlash_RC39.03-O_Original_PCB.hex` |

按实际板型选择 HEX。使用 FlashGBX Rescue 时，连接后即可查看固件号。使用已支持碳酸钙版本识别的水线上位机时，点击**刷新**，即可在 COM 端口旁或日志里查看。

这是组织仓库继 RC39 和 RC39-SYNC 后的第三次发布。后续小修改从 `RC39.04` 继续，大功能更新从 `RC40.01` 开始。原版板追加 `-O`。

两款 HEX 均由 SDCC 4.6.0 编译。水线上位机通过 263 项离线检查，覆盖两种板型的新版本回包解析。本版尚未实机刷板或测试卡带读写。

</details>
