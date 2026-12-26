# Changelog

## RC39.04 · 2026-12-26

RC39.04 adds GBA FRAM read/write commands (`0xE7`/`0xE8`), hardens cartridge RAM bus timing for both FRAM and standard SRAM, strengthens power recovery and 5 V protection, and closes protocol detection and cancellation race conditions on both PCB variants.

| PCB | Previous version | Version reported by this release | HEX for STC-ISP | SHA-256 |
| --- | --- | --- | --- | --- |
| Modified | `RC39.03` | `RC39.04` | `ChisFlash_RC39.04_Modified_PCB.hex` | `92c311367364da75ea5589b2e11dc6fbd22666f7802f147ef052a37dc6634ac4` |
| Original | `RC39.03-O` | `RC39.04-O` | `ChisFlash_RC39.04-O_Original_PCB.hex` | `ade06fe8dcb4fdd022d7031833f56dd08bfe6cb0569cab827792558f6dd6522e` |

### Changes

1. **GBA FRAM support and RAM timing**
   - Enabled legacy GBA FRAM commands `0xE7` (write) and `0xE8` (read) with per-byte latency support, matching `0xEA`/`0xEB` (GBC FRAM).
   - Hardened `cart_ramRead()` and `cart_ramWrite()` (shared by `0xE7`/`0xE8`, `0xF7`/`0xF8`, and `0xC3`/`0xC4`) with address/data pre-setup (`NOP3`), single-byte cancellation guard, `NOP20` pulse width, sample-before-release, `NOP4` precharge, and pull-up restoration on exit (`P2PU` on modified PCB, `P0PU` on original PCB).
   - Kept full backward compatibility with standard 32 KiB SRAM.
2. **Power recovery and 5 V protection**
   - Legacy commands automatically restore 3.3 V with a cancellable `3 × 50 ms` stabilization wait after `F3`/auto power-off, and drop residual 5 V back to 3.3 V on GBA commands while preserving explicit `A0 00` power-off semantics.
   - Blocked 5 V switching across all FlashGBX entry points (`A5`, `F2`, `F5`/`set_pins`, and `AF` state restore) outside GB/GBC mode (`MODE != 1`).
3. **Protocol detection, framing, and cancellation safety**
   - Restricted cold-start protocol detection to explicit `55 AA` / `A1` handshakes and added a 5-state machine (`PROTO_DETECT`, `PROTO_A1_PENDING`, `PROTO_LEGACY`, `PROTO_FLASHGBX`, `PROTO_FAULT`) to reject ambiguous splits and fault oversized/malformed frames.
   - Closed cancellation races across `flashgbx_handle()` (`0xAF` snapshot handling, `select_power()`, `set_pins()` / `0xF5`, and pin/control commands `A0`/`A8`/`AB`/`AC`/`B4`), `usb_isr()` (`RSTIF`), and legacy `uart_abort()` / `uart_usbReset()` transitions.
   - Added complete legacy frame-length validation, `F6` odd-address/odd-length read support, and stricter `F9`/`FC` zero-length checks.

Both images were built reproducibly with SDCC 4.6.0 (keeping the existing `--code-size 61440` and `0xE000..0xE3FF` / `0xE400` layout unchanged). Offline 8051 machine-code verification passed **28/28** checks (14 suites × 2 PCBs), including 1,024 low-byte length cases and 144 high-risk split-packet cases. Hardware flashing, oscilloscope waveform measurements, and physical cartridge testing remain pending for this release.

<details>
<summary>中文</summary>

## GBA 铁电（FRAM）支持与协议安全修复

RC39.04 在原版与改版双板型上补齐了 GBA 铁电（FRAM）读写命令（`0xE7`/`0xE8`），强化了底层 RAM 总线时序以同时兼容正版 FRAM 与普通 SRAM，完善了供电恢复与 5V 硬保护，并封堵了协议识别与会话取消中的竞态漏洞。

| 板型 | 上版版本 | 本版回包版本 | STC-ISP 烧录文件 | SHA-256 |
| --- | --- | --- | --- | --- |
| 改版板 | `RC39.03` | `RC39.04` | `ChisFlash_RC39.04_Modified_PCB.hex` | `92c311367364da75ea5589b2e11dc6fbd22666f7802f147ef052a37dc6634ac4` |
| 原版板 | `RC39.03-O` | `RC39.04-O` | `ChisFlash_RC39.04-O_Original_PCB.hex` | `ade06fe8dcb4fdd022d7031833f56dd08bfe6cb0569cab827792558f6dd6522e` |

### 主要改动

1. **GBA FRAM 命令与 RAM 时序强化**
   - 启用老协议 GBA FRAM 专用命令 `0xE7`（写）/ `0xE8`（读），支持逐字节 `latency` 延时，与现有 GBC FRAM 命令 `0xEA`/`0xEB` 对齐。
   - 统一强化 `cart_ramRead()` 与 `cart_ramWrite()`（`0xE7`/`0xE8`、`0xF7`/`0xF8`、`0xC3`/`0xC4` 共用）：地址/数据预建立（`NOP3`）、单字节临界区取消校验、`NOP20` 脉宽、先采样再释放总线、`NOP4` 预充电，以及退出恢复对应板型上拉（改版板 `P2PU`，原版板 `P0PU`）。
   - 严格时序向下兼容普通 32 KiB SRAM。
2. **供电恢复与 5V 硬保护**
   - 老协议在 `F3`/自动断电后自动恢复 3.3V 并执行可取消的 `3 × 50 ms` 稳定等待；残留 5V 下发 GBA 命令时自动切回 3.3V，同时保留 `A0 00` 主动断电语义。
   - FlashGBX 全部 5V 入口（`A5`、`F2`、`F5`/`set_pins`、`AF` 状态快照恢复）在非 GB/GBC 模式（`MODE != 1`）下一律硬拦截。
3. **协议识别、帧校验与取消竞态收口**
   - 收紧冷启动协议识别，仅允许经由 `55 AA` / `A1` 握手进入 FlashGBX，并引入五态协议机（`PROTO_DETECT` / `PROTO_A1_PENDING` / `PROTO_LEGACY` / `PROTO_FLASHGBX` / `PROTO_FAULT`），隔离异常拆包与超长帧。
   - 封堵 `flashgbx_handle()`（`0xAF` 快照、`select_power()`、`set_pins()` / `0xF5` 及 `A0`/`A8`/`AB`/`AC`/`B4` 引脚控制分支）、`usb_isr()`（`RSTIF`）和老协议 `uart_abort()` / `uart_usbReset()` 的取消竞态。
   - 补齐老协议完整帧长校验、`F6` 奇地址/奇长度兼容及 `F9`/`FC` 禁零数据检查。

两款 HEX 均由 SDCC 4.6.0 可重复编译生成（保持原有 `--code-size 61440` 与 `0xE000..0xE3FF` / `0xE400` 布局不变），并通过 **28/28** 项 8051 离线机器码仿真回归（14 套脚本 × 双板型，含 1,024 项长度低字节穷举与 144 项高危拆包检查）。**本版尚未实机刷板、未实测示波器真实管脚波形及实体卡带读写。**

</details>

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
