# ChisFlash Carbonate（碳酸钙）

ChisFlash Carbonate is a GB, GBC and GBA cartridge flasher. It uses its own USB identity and connects to FlashGBX through the [FlashGBX Rescue plugin](https://github.com/ChisLightyear/flashgbx-rescue/releases/latest).

## PCB naming

| PCB | Name in WaterClient | Firmware file | USB product string | Version suffix (`55 AA`) |
| --- | --- | --- | --- | --- |
| Modified PCB (new revision) | `chisflash newflasher` (since `2.046_r39`) | `*_Modified_PCB.hex` | `ChisFlash Carbonate` | No `-O` (e.g. `RC39.04`) |
| Original PCB | `chisflash newflasher` (native protocol) | `*_Original_PCB.hex` | `ChisFlash Carbonate Original` | `-O` (e.g. `RC39.04-O`) |

To stay compatible with WaterClient and FlashGBX Rescue auto-detection, the firmware keeps the existing USB product strings and `55 AA` / `A1` protocol identifiers (`ChisFlash Carbonate` / `ChisFlash Carbonate Original`). The two PCBs have different hardware mappings — **do not flash the wrong HEX**.

<details>
<summary>中文</summary>

## 新旧板型叫法说明

| 板型 | 水线上位机（WaterClient）显示名 | 刷写文件 | USB 产品名 | `55 AA` 版本号 |
| --- | --- | --- | --- | --- |
| 改版 PCB（新板子） | **`chisflash newflasher`**（自 `2.046_r39` 起） | `*_Modified_PCB.hex` | `ChisFlash Carbonate` | 无 `-O`（如 `RC39.04`） |
| 原版 PCB | `chisflash newflasher`（共用原生协议入口） | `*_Original_PCB.hex` | `ChisFlash Carbonate Original` | 带 `-O`（如 `RC39.04-O`） |

为保持与水线上位机及 FlashGBX Rescue 自动识别兼容，固件底层 USB 产品名与 `55 AA` / `A1` 协议身份串仍沿用 `ChisFlash Carbonate` / `ChisFlash Carbonate Original`。两套板型硬件映射不同，**切勿混刷**。

</details>

## RC39.04 firmware

Adds GBA FRAM commands (`0xE7`/`0xE8`), hardens RAM bus timing for both FRAM and SRAM, fixes power recovery and 5 V protection, and tightens protocol detection and cancellation handling. The modified PCB reports `RC39.04` and the original PCB reports `RC39.04-O`. [Download the HEX for your PCB and read the release notes](https://github.com/ChisLightyear/ChisFlash-Carbonate/releases/tag/RC39.04).

<details>
<summary>中文</summary>

补齐 GBA 铁电（FRAM）命令（`0xE7`/`0xE8`），强化底层 RAM 读写时序以同时兼容正版 FRAM 与普通 SRAM，完善供电恢复与 5V 硬保护，并收紧协议识别与取消竞态处理。改版板上报 `RC39.04`，原版板上报 `RC39.04-O`。[下载对应板型的 HEX 并查看更新日志](https://github.com/ChisLightyear/ChisFlash-Carbonate/releases/tag/RC39.04)。

</details>

## RC39.03 firmware

The modified PCB reports `RC39.03` and the original PCB reports `RC39.03-O`. [Download the HEX for your PCB and read the release notes](https://github.com/ChisLightyear/ChisFlash-Carbonate/releases/tag/RC39.03).

<details>
<summary>中文</summary>

改版板上报 `RC39.03`，原版板上报 `RC39.03-O`。[下载对应板型的 HEX 并查看更新日志](https://github.com/ChisLightyear/ChisFlash-Carbonate/releases/tag/RC39.03)。

</details>

## RC39-SYNC firmware preview

[Download RC39-SYNC for the original or modified PCB](https://github.com/ChisLightyear/ChisFlash-Carbonate/releases/tag/RC39-SYNC). This build reduces GPIO direction changes during GBA AMD buffered programming and streamlines the existing GBA write and verification routines. Choose the HEX for your PCB and flash it with STC-ISP. FlashGBX still displays `RC39-JRBASE` on the modified PCB and `RC39-O-JRBASE` on the original PCB.

Both board variants build with SDCC 4.6.0. An ISP log records a successful flash of the modified PCB. Cartridge read/write and performance tests remain pending for this preview. The [RC39 JRBASE stable release](https://github.com/ChisLightyear/ChisFlash-Carbonate/releases/tag/RC39) remains available.

<details>
<summary>中文</summary>

[下载 RC39-SYNC 预览固件](https://github.com/ChisLightyear/ChisFlash-Carbonate/releases/tag/RC39-SYNC)。本版减少了 GBA AMD 缓冲写入时重复切换 GPIO 方向的次数，并精简了已有的 GBA 写入和校验指令。按实际板型选择 HEX，用 STC-ISP 刷写。FlashGBX 仍会将改版板显示为 `RC39-JRBASE`，将原版板显示为 `RC39-O-JRBASE`。

两种板型均已用 SDCC 4.6.0 构建。现有 ISP 日志记录了改版板刷入成功，预览版的卡带实机读写和提速幅度仍待验证。[RC39 JRBASE 正式版](https://github.com/ChisLightyear/ChisFlash-Carbonate/releases/tag/RC39) 仍可下载。

</details>

ChisFlash 碳酸钙 GB／GBC／GBA 卡带烧录器固件源码与发布文件。保留碳酸钙本名 USB 身份，通过插件接入官方 [FlashGBX](https://github.com/Lesserkuma/FlashGBX)。

> **插件维护迁移：RC39 JRBASE 正式版是本仓库最后一次随附插件。** 随附 `chisflash_native.py` **0.3.3**；后续插件版本与下载统一移至 [FlashGBX Rescue](https://github.com/ChisLightyear/flashgbx-rescue)，请关注其[最新发布页](https://github.com/ChisLightyear/flashgbx-rescue/releases/latest)。本仓库继续维护碳酸钙固件。

## RC39 JRBASE 正式版与下载

- 固件：改版板 `RC39-JRBASE`／原版板 `RC39-O-JRBASE`。
- 本仓库最后附带的插件：`0.3.3`，对应官方 FlashGBX `5.2.1`。
- USB：`0483:0721`，产品名 `ChisFlash Carbonate`／`ChisFlash Carbonate Original`，协议身份 C15。
- [下载 RC39 固件及本次最后附带的插件](https://github.com/ChisLightyear/ChisFlash-Carbonate/releases/tag/RC39)。
- [之后的插件更新：FlashGBX Rescue](https://github.com/ChisLightyear/flashgbx-rescue)。

| 板型 | 固件文件 |
| --- | --- |
| 原版 PCB | `releases/RC39/ChisFlash_RC39_O_JRBASE_Original_PCB.hex` |
| 改版 PCB | `releases/RC39/ChisFlash_RC39_JRBASE_Modified_PCB.hex` |

按实际 PCB 使用对应 HEX，沿用原有 STC 刷写工具。已刷 RC39 的设备无须重复刷写。旧 [RC33 发布](https://github.com/ChisLightyear/ChisFlash-Carbonate/releases/tag/v0.2.1)及文件保留为历史版本。

## RC39 的运行基线

固件以既有 RC32 JR 适配版为基线，保留碳酸钙本名与 GBA 大容量合卡高位地址兼容。插件沿用官方 JR 后端处理卡带读写、分页、擦除、ACK、校验、供电与自动断电设置，保留额外上电等待 500 ms。

试验性的超大单次传输、长 CRC、任意命令值、Bank 参数范围放宽、超宽变量截断、可写供电缓存及更长自动断电计数均未包含。现有配置使用的普通命令、Intel 数据位交换及既有特殊卡带算法保留。

固件继续使用碳酸钙 C15 身份，未伪造 JR 的 L 系列身份。插件关闭不适用于碳酸钙的 JR 固件升级入口。

## 安装本次随附插件

将 `plugin/chisflash_native.py` 或 RC39 发布附件中的同名文件放入以下目录，重启 FlashGBX 并启用插件：

| FlashGBX 版本 | 插件目录 |
| --- | --- |
| 官方免安装版 | 解压目录中的 `FlashGBX/config/plugins/` |
| 官方安装版（Windows） | `%LOCALAPPDATA%/FlashGBX/plugins/` |

**此处的插件文件冻结在本次最后提供的 0.3.3。以后请从 [FlashGBX Rescue](https://github.com/ChisLightyear/flashgbx-rescue/releases/latest) 更新。** 官方 FlashGBX 程序、启动器和运行环境沿用原版。

## S70GL02GS Legacy 02G 配置

`flashgbx/cartridge-profiles/fc_AGB_ChisFlash_02G_S70GL02GS.txt` 对应 256 MiB、8 个 32 MiB Bank、512 字节缓冲和 128 KiB 扇区。将其放入插件目录的上一级配置目录。

配置按手册提取 S70GL02GS 扩展 ID，并保持 CFI 读取起点正确。插件 0.3.3 使用已有 ID 和 CFI 结果解决 01G／02G 同时匹配时的选择，不增加设备事务。两个 Die 的命令 A26 由卡带原有 Legacy Bank 映射产生。

## RC39 JRBASE 正式版的验证状态

当前两板型实际 HEX 已通过离线回归，包括配置命令表、Bank 参数、Intel 位交换和特殊编程路径。02G 独立双 Die 模型覆盖 8 个 Bank、两个 Die 的单字／缓冲编程、跨 128 MiB 边界和容量末端的选定扇区。

模型通过不代表全部卡型已逐卡实测。RC39／02G 尚未完成本轮实卡验收，未实际写满 256 MiB；此前群友存档导入异常的根因仍未确定。历史 RC33 的实机连接与只读结果不作为 RC39 擦写验收。

## 从源码构建

需要 Python 3.11+ 和 SDCC 4.6.0。默认 SDCC 路径为 `C:\dev\sdcc-4.6.0`，可通过 `SDCC_ROOT` 指定。

```bash
python firmware/modified/build.py --variant pcb_bus_flashgbx_20261028
python firmware/original/build.py --variant original_flashgbx_rc32
```

产物进入对应目录的 `build_<variant>/`。构建脚本和原有生成步骤保留，详见 [firmware/README.md](firmware/README.md)。

## 目录

```text
firmware/modified/             改版 PCB 固件源码与构建输入
firmware/original/             原版 PCB 固件源码与构建输入
firmware/*/upstream_lk/        上游算法源文件、固定提交与许可证
releases/RC39-SYNC/           RC39-SYNC 预览版两板型 HEX
releases/RC39/                RC39 JRBASE 正式版两板型 HEX
releases/RC33-NATIVE/         历史 RC33 文件
plugin/                      本次最后提供的 0.3.3 与原有安装助手
flashgbx/cartridge-profiles/  卡带配置
```

## 许可与来源

本仓库以 GPL-3.0 发布。固件包含 Lesserkuma `FlashGBX_LK_Firmware`（GPL-3.0-only，固定提交 `5ad328bf222646f58e9f531fc52da1d89cacbf3c`）的特殊卡带算法移植；插件使用 Lesserkuma `FlashGBX` 的设备流程。原始文件与许可证保留在 `firmware/*/upstream_lk/`，详见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。

感谢 Lesserkuma 与 FlashGBX 贡献者。本项目与 BennVenn 无关；Joey Jr 名称用于说明兼容后端。
