#include <string.h>
#include "main.h"
#include "usb.h"
#include "uart.h"
#include "cart_adapter.h"
#ifdef FLASHGBX_COMPAT
#include "flashgbx.h"
#define UART_RX_EP_INDEX 4
#define UART_RX_FIFO FIFO4
#else
#define UART_RX_EP_INDEX 1
#define UART_RX_FIFO FIFO1
#endif
#define UART_EP_INDEX 1
#define UART_FIFO FIFO1

#define SIZE_CMD_HEADER 3
#define SIZE_RESPON_HEADER 2
#define SIZE_BASE_ADDRESS 4
#define SIZE_BYTE_COUNT 2
#define SIZE_CRC 2
#define SIZE_BUFF_SIZE 2
#define SIZE_LATENCY 1

// // 命令头
// typedef struct
// {
//     uint16_t cmdSize;
//     uint8_t cmdCode;
//     uint8_t payload[]; // 最后两个字节是crc
// } Desc_cmdHeader_t;

// // 命令身 写
// typedef struct
// {
//     uint32_t baseAddress;
//     uint8_t payload[]; // 最后两个字节是crc
// } Desc_cmdBody_write_t;

// // 命令身 读
// typedef struct
// {
//     uint32_t baseAddress;
//     uint16_t readSize;
//     uint16_t crc16;
// } Desc_cmdBody_read_t;

// // 响应包
// typedef struct
// {
//     uint16_t crc16;
//     uint8_t payload[];
// } Desc_respon_t;

volatile uint16_t cmdBuf_i_wr = 0;
uint16_t cmdBuf_i_rd = 0;
uint8_t xdata cmdBuf[5500];

uint8_t xdata responCrc[2] = {0, 0};
uint8_t xdata responBuf[EP1IN_SIZE];

volatile BOOL cmdEnd = 0;
BOOL currentRts = 0;
BOOL currentDtr = 0;

/* 整帧执行期间保持 OUT 端点关闭，不能让下一帧覆盖当前缓冲。 */
static volatile bit legacy_running;
static volatile bit legacy_flush_out;
static volatile bit rx_pending;
static bit legacy_power_off;
#ifdef FLASHGBX_COMPAT
void lk_delay_us(uint16_t us) __reentrant;
#endif
#ifdef __SDCC
#define UART_STACK __reentrant
#else
#define UART_STACK
#endif

// Desc_cmdHeader_t *uart_cmd[0] = (Desc_cmdHeader_t *)cmdBuf;
void endpointClear(void) UART_STACK;
void uart_clearRecvBuf();

bit uart_is_legacy_running(void)
{
    return legacy_running;
}

void romGetID();
void romEraseChip();
// void romEraseBlock();
// void romEraseSector();
void romProgram();
void romWrite();
void romRead();
void ramWrite();
void ramRead();
void ramProgramFlash();
void ramWrite_forFram();
void ramRead_forFram();

void gbcWrite();
void gbcRead();
void gbcRomProgram();
void gbcWrite_forFram();
void gbcRead_forFram();
#ifdef GBC_READ_DIAGNOSTICS
void gbcBusProbe();
#endif

void cart_power();
void cart_phi();

static void uart_abort(bit is_usb_reset)
{
    LED_ACT = 1;
    cmdEnd = 1;
    CART_CS1 = 1;
    CART_CS2 = 1;
    CART_RD = 1;
    CART_WR = 1;
#ifdef FLASHGBX_COMPAT
    flashgbx_reset();
#endif
    if (!is_usb_reset)
    {
        usb_write_reg(INDEX, UART_EP_INDEX);
#ifdef FLASHGBX_COMPAT
        /* CDC 控制线变化不重置主机的数据序号，清 FIFO 时必须保留 DATA0/DATA1。
           只有 USB 复位或 CLEAR_FEATURE 等标准请求才能同步重置序号。 */
        usb_write_reg(INCSR1, INFLUSH);
#endif
    }
    if (!legacy_running)
    {
        cmdBuf_i_wr = 0;
        cmdBuf_i_rd = 0;
        rx_pending = 0;
        legacy_flush_out = 0;
        if (!is_usb_reset)
        {
            usb_write_reg(INDEX, UART_RX_EP_INDEX);
#ifdef FLASHGBX_COMPAT
            usb_write_reg(OUTCSR1, OUTFLUSH);
#endif
            usb_write_reg(OUTCSR1, 0);
        }
    }
    else if (!is_usb_reset)
    {
        /* 旧事务仍持有 cmdBuf：CDC 取消不得立即 OUTFLUSH 破坏背压，交给主循环唯一出口处理。 */
        legacy_flush_out = 1;
    }
}

void uart_usbReset(void)
{
    currentRts = 0;
    currentDtr = 0;
    legacy_power_off = 0;
    uart_abort(1);
}

// 流控回调
void uart_setControlLine(BOOL rts, BOOL dtr)
{
    if (((currentRts == 0) && (rts != 0)) ||
        ((currentDtr == 0) && (dtr != 0))
#ifdef FLASHGBX_COMPAT
        || (currentRts != rts) || (currentDtr != dtr)
#endif
        )
    {
        uart_abort(0);
    }

    currentRts = rts;
    currentDtr = dtr;
}

// usb 接收回调
#if defined(__SDCC) && defined(USB_RX_PACKET_FAST) && defined(FLASHGBX_COMPAT)
/* 仅在 USB ISR 内调用。DPTR 连续复制 FIFO1 到 XRAM，保留两次外设忙检查。
   内嵌汇编显式保留所用寄存器，不依赖编译器推断修改集合。 */
static void uart_fifo_to_xram(uint8_t xdata *target,uint8_t count) __naked
{
    (void)target; (void)count;
    __asm
        push acc
        push psw
        push dpl
        push dph
        push ar0
        push ar1
        push ar7
        mov r0,dpl
        mov r1,dph
        mov dptr,#_uart_fifo_to_xram_PARM_2
        movx a,@dptr
        mov r7,a
        mov dpl,r0
        mov dph,r1
        jz 00983$
    00981$:
        mov a,_USBADR
        jb acc.7,00981$
        mov _USBADR,#0xa4
    00982$:
        mov a,_USBADR
        jb acc.7,00982$
        mov a,_USBDAT
        movx @dptr,a
        inc dptr
        djnz r7,00981$
    00983$:
        pop ar7
        pop ar1
        pop ar0
        pop dph
        pop dpl
        pop psw
        pop acc
        ret
    __endasm;
}
#endif
/* 复制期间由 USB ISR 独占间接接口；入口等待遗留事务，每字节保留读就绪检查。
   使用普通读取，每组四字节减少循环，不启用 AUTORD。 */
#if defined(__SDCC) && defined(FLASHGBX_COMPAT)
static void uart_fifo_to_xram_burst(uint8_t xdata *target,uint8_t count) __naked {
    (void)target;(void)count;
    __asm
        push acc
        push psw
        push dpl
        push dph
        push ar0
        push ar1
        push ar6
        push ar7
        mov r0,dpl
        mov r1,dph
        mov dptr,#_uart_fifo_to_xram_burst_PARM_2
        movx a,@dptr
        mov r7,a
        mov dpl,r0
        mov dph,r1
        jz 00973$
    00970$:
        mov a,_USBADR
        jb acc.7,00970$
        mov a,r7
        anl a,#3
        mov r6,a
        mov a,r7
        rr a
        rr a
        anl a,#0x3f
        mov r7,a
        jz 00972$
    00971$:
        mov _USBADR,#0xa4
    00974$:
        mov a,_USBADR
        jb acc.7,00974$
        mov a,_USBDAT
        movx @dptr,a
        inc dptr
        mov _USBADR,#0xa4
    00975$:
        mov a,_USBADR
        jb acc.7,00975$
        mov a,_USBDAT
        movx @dptr,a
        inc dptr
        mov _USBADR,#0xa4
    00976$:
        mov a,_USBADR
        jb acc.7,00976$
        mov a,_USBDAT
        movx @dptr,a
        inc dptr
        mov _USBADR,#0xa4
    00977$:
        mov a,_USBADR
        jb acc.7,00977$
        mov a,_USBDAT
        movx @dptr,a
        inc dptr
        djnz r7,00971$
    00972$:
        mov a,r6
        jz 00973$
    00978$:
        mov _USBADR,#0xa4
    00979$:
        mov a,_USBADR
        jb acc.7,00979$
        mov a,_USBDAT
        movx @dptr,a
        inc dptr
        djnz r6,00978$
    00973$:
        pop ar7
        pop ar6
        pop ar1
        pop ar0
        pop dph
        pop dpl
        pop psw
        pop acc
        ret
    __endasm;
}
#endif
static void uart_rx_fault_flush(void)
{
#ifdef FLASHGBX_COMPAT
    flashgbx_proto = PROTO_FAULT;
#endif
    cmdBuf_i_wr = 0;
    cmdBuf_i_rd = 0;
    usb_write_reg(INDEX, UART_RX_EP_INDEX);
#ifdef FLASHGBX_COMPAT
    usb_write_reg(OUTCSR1, OUTFLUSH);
#endif
    usb_write_reg(OUTCSR1, 0);
}

void uart_cmdRecv()
{
    uint8_t cnt1, cnt2;
    uint16_t cnt;
    uint16_t remainSize;
    uint16_t packSize;
#if defined(__SDCC) && defined(USB_RX_PACKET_FAST)
    uint16_t received;
    uint8_t __xdata *writePtr;
#endif

    if (legacy_running)
    {
        rx_pending = 1;
        return;
    }
#ifdef FLASHGBX_COMPAT
    if (flashgbx_proto == PROTO_FAULT)
    {
        uart_rx_fault_flush();
        return;
    }
#endif

    remainSize = sizeof(cmdBuf) - cmdBuf_i_wr;

    cnt1 = usb_read_reg(OUTCOUNT1);
    cnt2 = usb_read_reg(OUTCOUNT2);
    cnt = ((cnt2 & 0x07) << 8) | cnt1;

    if (cnt > remainSize)
    {
        uart_rx_fault_flush();
        return;
    }

#if defined(__SDCC) && defined(USB_RX_PACKET_FAST)
    // 主循环在 USB ISR 返回前不会运行，一次发布整包计数与逐字更新等价。
    // 保留原 USB 间接寄存器的两次忙检测，消除每字节函数调用和计数搬运。
    received = cnt;
    writePtr = cmdBuf + cmdBuf_i_wr;
#if defined(FLASHGBX_COMPAT)
    if(cnt<=255) {
        if(flashgbx_rx_burst) uart_fifo_to_xram_burst(writePtr,(uint8_t)cnt);
        else uart_fifo_to_xram(writePtr,(uint8_t)cnt);
    }
    else if(cnt==256) {
        /* OUT4 的 FIFO 可容纳更多数据，仍通过已验证的普通读取路径复制。 */
        if(flashgbx_rx_burst) {
            uart_fifo_to_xram_burst(writePtr,128);
            uart_fifo_to_xram_burst(writePtr+128,128);
        } else {
            uart_fifo_to_xram(writePtr,128);
            uart_fifo_to_xram(writePtr+128,128);
        }
    }
    else
#endif
    while (cnt--)
    {
        while (USBADR & 0x80)
            ;
        USBADR = UART_RX_FIFO | 0x80;
        while (USBADR & 0x80)
            ;
        *writePtr++ = USBDAT;
    }
    cmdBuf_i_wr += received;
#else
    while (cnt--)
    {
        cmdBuf[cmdBuf_i_wr] = usb_read_reg(UART_RX_FIFO);
        cmdBuf_i_wr++;
    }
#endif

#ifdef FLASHGBX_COMPAT
    /* FlashGBX 命令必须在 USB FIFO 已经复制到 cmdBuf 后再解析。 */
    flashgbx_mark_receive();
    if (flashgbx_proto == PROTO_FAULT)
    {
        uart_rx_fault_flush();
        return;
    }
    if (flashgbx_proto == PROTO_FLASHGBX || flashgbx_proto == PROTO_A1_PENDING)
    {
        if (!flashgbx_packet_complete())
            endpointClear();
        return;
    }
#endif

    /* USB 是字节流：长度头自身也可能拆成一字节或两字节。 */
    if (cmdBuf_i_wr < SIZE_CMD_HEADER)
    {
        endpointClear();
        return;
    }
    packSize = (uint16_t)cmdBuf[0] | ((uint16_t)cmdBuf[1] << 8);
    if (packSize < 5 || packSize > sizeof(cmdBuf) || cmdBuf_i_wr > packSize)
    {
        uart_rx_fault_flush();
        return;
    }
    if (cmdBuf_i_wr < packSize)
        endpointClear();
}

void endpointClear(void) UART_STACK
{
    uint8_t saved_ie;
    if (legacy_running) return;
    /* 主循环和 ISR 共用 INDEX/USBADR/USBDAT，整组访问不可被 USB 中断插入。 */
    saved_ie = IE2;
    IE2 &= ~EUSB;
    usb_write_reg(INDEX, UART_RX_EP_INDEX);
    usb_write_reg(OUTCSR1, 0);
    IE2 = saved_ie;
}

/* 使用硬件 FIFO 状态等待；等待期间允许控制线复位取消当前操作。 */
static bit uart_waitTx(void) UART_STACK
{
    uint8_t saved_ie, csr;
    while (!cmdEnd)
    {
        saved_ie = IE2;
        IE2 &= ~EUSB;
        usb_write_reg(INDEX, UART_EP_INDEX);
        csr = usb_read_reg(INCSR1);
        IE2 = saved_ie;
        if (!(csr & (INFIFONE | INIPRDY))) return 1;
    }
    return 0;
}

void uart_responAck()
{
    uint8_t saved_ie;
    if (!uart_waitTx()) return;
    saved_ie = IE2;
    IE2 &= ~EUSB;
    if (!cmdEnd)
    {
        usb_write_reg(INDEX, UART_EP_INDEX);
        usb_write_reg(UART_FIFO, 0xaa);
        usb_write_reg(INCSR1, INIPRDY);
        ep1Busy = 1;
    }
    IE2 = saved_ie;
}

void uart_responData(uint8_t *dat, uint8_t len)
{
    uint8_t saved_ie;
    if (!uart_waitTx()) return;
    saved_ie = IE2;
    IE2 &= ~EUSB;
    if (!cmdEnd)
    {
        usb_write_reg(INDEX, UART_EP_INDEX);
        while (len--) usb_write_reg(UART_FIFO, *dat++);
        usb_write_reg(INCSR1, INIPRDY);
        ep1Busy = 1;
    }
    IE2 = saved_ie;
}

void uart_clearRecvBuf()
{
    cmdBuf_i_wr = 0;
    cmdBuf_i_rd = 0;
    // memset(cmdBuf, 0, sizeof(cmdBuf));
}

static bit legacy_power_on(uint8_t mode)
{
    uint8_t prev = board_getPower();
    board_setPower(mode);
#ifdef FLASHGBX_COMPAT
    if (cmdEnd || flashgbx_cancelled() || board_getPower() != mode)
        return 0;
    if (mode && prev != mode)
    {
        /* 复用现有可取消稳定窗口，覆盖 FM18W08 tPU >= 10ms 等慢启动器件。 */
        lk_delay_us(50000);
        lk_delay_us(50000);
        lk_delay_us(50000);
        if (cmdEnd || flashgbx_cancelled() || board_getPower() != mode)
            return 0;
    }
#else
    (void)prev;
    if (cmdEnd || board_getPower() != mode)
        return 0;
#endif
    return 1;
}

static bit legacy_prepare_power(bit is_gba)
{
    uint8_t pwr = board_getPower();
    if (pwr == 0)
    {
        if (legacy_power_off)
            return 0;
        return legacy_power_on(1);
    }
    if (is_gba && pwr == 2)
        return legacy_power_on(1);
    return 1;
}

static void rom_cmd(uint32_t addr, uint16_t val)
{
    uint8_t cmd[2];
    cmd[0] = (uint8_t)val;
    cmd[1] = (uint8_t)(val >> 8);
    cart_romWrite(addr, cmd, 1);
}

static void rom_unlock(void)
{
    rom_cmd(0x555, 0xaa);
    rom_cmd(0x2aa, 0x55);
}

static void gbc_cmd(uint32_t addr, uint8_t val)
{
    cart_gbcWrite(addr, &val, 1);
}

static void gbc_unlock(void)
{
    gbc_cmd(0xaaa, 0xaa);
    gbc_cmd(0x555, 0x55);
}

static void ram_cmd(uint16_t addr, uint8_t val)
{
    cart_ramWrite(addr, &val, 1);
}

static bit legacy_frame_valid(uint8_t cmdCode, uint16_t frame_size)
{
    uint8_t min_len, flags;
    switch (cmdCode)
    {
    case 0xf0:
    case 0xf1:
        min_len = 5; flags = 1;
        break;
    case 0xf4:
        min_len = 13; flags = 2;
        break;
    case 0xf5:
        min_len = 11; flags = 2;
        break;
    case 0xf6:
    case 0xf8:
    case 0xfb:
#ifdef GBC_READ_DIAGNOSTICS
    case 0xec:
#endif
        min_len = 11; flags = 1;
        break;
    case 0xf7:
    case 0xfa:
        min_len = 9; flags = 0;
        break;
    case 0xf9:
    case 0xe7:
    case 0xea:
        min_len = 10; flags = 0;
        break;
    case 0xfc:
        min_len = 12; flags = 0;
        break;
    case 0xe8:
    case 0xeb:
        min_len = 12; flags = 1;
        break;
    case 0xa0:
        if (cmdBuf[3] > 2) return 0;
        min_len = 6; flags = 1;
        break;
    case 0xa1:
        if (cmdBuf[3] > 127) return 0;
        min_len = 6; flags = 1;
        break;
    default:
        return 0;
    }
    if (frame_size < min_len) return 0;
    if ((flags & 1) && frame_size != min_len) return 0;
    if ((flags & 2) && !(frame_size & 1)) return 0;
    return 1;
}

void uart_cmdHandler()
{
    uint8_t cmdCode, saved_ie;
    uint16_t received, frame_size;

#ifdef FLASHGBX_COMPAT
    /* 在协议入口覆盖所有动作，包括无普通读写包装的原生 CRC 内核。 */
    if (cmdBuf_i_wr) LED_ACT = 0;
    if (flashgbx_handle()) {
        LED_ACT = 1;
        return;
    }
    LED_ACT = 1;
#endif

    /* 先原子读取长度并认领事务，收齐整帧后再读地址或执行动作。 */
    saved_ie = IE2;
    IE2 &= ~EUSB;
#ifdef FLASHGBX_COMPAT
    if (flashgbx_proto != PROTO_LEGACY)
    {
        IE2 = saved_ie;
        return;
    }
#endif
    received = cmdBuf_i_wr;
    frame_size = received >= SIZE_CMD_HEADER ? ((uint16_t)cmdBuf[0] | ((uint16_t)cmdBuf[1] << 8)) : 0;
    if (received < SIZE_CMD_HEADER || frame_size < 5 ||
        frame_size > sizeof(cmdBuf) || received != frame_size)
    {
        IE2 = saved_ie;
        return;
    }
    legacy_running = 1;
    legacy_flush_out = 0;
    rx_pending = 0;
#ifdef FLASHGBX_COMPAT
    flashgbx_begin_transaction();
#else
    cmdEnd = 0;
#endif
    IE2 = saved_ie;

    LED_ACT = 0;
    cmdCode = cmdBuf[2];
    if (legacy_frame_valid(cmdCode, frame_size))
    {
        switch (cmdCode)
        {
        case 0xf0: // rom id获取
            if (legacy_prepare_power(1)) romGetID();
            break;

        case 0xf1: // rom chip擦除
            if (legacy_prepare_power(1)) romEraseChip();
            break;

        case 0xf4: // rom program
            romProgram();
            break;

        case 0xf5: // rom 写入透传
            if (legacy_prepare_power(1)) romWrite();
            break;

        case 0xf6: // rom 读取透传
            romRead();
            break;

        case 0xf7: // ram 写入透传
            ramWrite();
            break;

        case 0xf8: // ram 读取透传
            ramRead();
            break;

        case 0xf9: // 编程flash存档
            if (legacy_prepare_power(1)) ramProgramFlash();
            break;

        case 0xe7: // ram 带延迟写入
            ramWrite_forFram();
            break;

        case 0xe8: // ram 带延迟读取
            ramRead_forFram();
            break;

        case 0xfa: // gbc 写入透传
            gbcWrite();
            break;

        case 0xfb: // gbc 读取透传
            gbcRead();
            break;

        case 0xfc: // gbc rom编程
            if (legacy_prepare_power(0)) gbcRomProgram();
            break;

        case 0xea: // gbc 带延迟写入
            gbcWrite_forFram();
            break;

        case 0xeb: // gbc 带延迟读取
            gbcRead_forFram();
            break;

#ifdef GBC_READ_DIAGNOSTICS
        case 0xec: // 只读采样与端口状态排查，不参与正常烧录。
            if (legacy_prepare_power(0)) gbcBusProbe();
            break;
#endif

        case 0xa0: // 卡带电源
            cart_power();
            break;

        case 0xa1: // phi分频输出
            cart_phi();
            break;

        default:
            break;
        }
    }

    /* 唯一出口：统一清缓冲、恢复状态、处理取消期间挂起的新包或 flush。 */
    saved_ie = IE2;
    IE2 &= ~EUSB;
    cmdBuf_i_wr = 0;
    cmdBuf_i_rd = 0;
#ifdef FLASHGBX_COMPAT
    if (flashgbx_proto == PROTO_LEGACY)
        flashgbx_proto = PROTO_DETECT;
#endif
    legacy_running = 0;
    if (rx_pending)
    {
        rx_pending = 0;
        usb_write_reg(INDEX, UART_RX_EP_INDEX);
        if (usb_read_reg(OUTCSR1) & OUTOPRDY)
        {
            legacy_flush_out = 0;
            uart_cmdRecv();
            goto exit_done;
        }
    }
    usb_write_reg(INDEX, UART_RX_EP_INDEX);
    if (legacy_flush_out)
    {
        legacy_flush_out = 0;
#ifdef FLASHGBX_COMPAT
        usb_write_reg(OUTCSR1, OUTFLUSH);
#endif
    }
    usb_write_reg(OUTCSR1, 0);
exit_done:
    IE2 = saved_ie;
    LED_ACT = 1;
}

static bit romWaitForDone(uint32_t addr, uint16_t expectedValue)
{
    uint16_t value;
    while (1)
    {
        if (cmdEnd)
            return 0;
        cart_romRead(addr, (uint8_t *)(&value), 1);
        value = reverse2(value);

        if ((value & 0x0080) == (expectedValue & 0x0080))
        {
            if (cmdEnd)
                return 0;
            cart_romRead(addr, (uint8_t *)(&value), 1);
            return !cmdEnd;
        }
    }
}

// 获取rom id
// i 2B.包大小 0xf0 2B.CRC
//   05 00 f0 61 85
// o 2B.CRC 8B.数据
void romGetID()
{
    uint8_t id[8];

    /* Issue Autoselect Command Sequence */
    rom_unlock();
    rom_cmd(0x555, 0x90);

    //                                   e.g        S29GL256S  JS28F256
    cart_romRead(0x00, id + 0, 1); // Manufacture ID  0001h      0089h
    cart_romRead(0x01, id + 2, 1); // Device ID       227Eh      227Eh
    cart_romRead(0x0e, id + 4, 1); // Device ID       2222h      2222h = 256 Mb
    cart_romRead(0x0f, id + 6, 1); // Device ID       2201h      2201h

    /* Write Software RESET command */
    rom_cmd(0, 0xf0);

    if (cmdEnd) return;
    uart_responData(responCrc, 2);
    uart_responData(id, 8);
}

// 全片抹除
// i 2B.包大小 0xf1 2B.CRC
//   05 00 f1 a0 45
// o 0xaa
void romEraseChip()
{
    /* Issue inlock sequence command */
    rom_unlock();
    rom_cmd(0x555, 0x80);
    rom_unlock();
    /* Write Chip Erase Command to Base Address */
    rom_cmd(0x555, 0x10);

    if (!cmdEnd) uart_responAck();
}

// rom program
// i 2B.包大小 0xf4 4B.始地址 2B.buffer大小 nB.数据 2B.CRC
// o 0xaa
void romProgram()
{
    uint16_t packSize;
    uint32_t baseAddress;
    uint16_t byteCount;
    uint16_t bufferWriteBytes;
#if defined(__SDCC) && defined(ROM_WRITE_XDATA_FAST)
    uint8_t __xdata *dataBuf;
#else
    uint8_t *dataBuf;
#endif
    uint16_t wrLen, writtenCount;

    packSize = (uint16_t)cmdBuf[0] | ((uint16_t)cmdBuf[1] << 8);
    // 基地址
    baseAddress = reverse4(*((uint32_t *)(cmdBuf + SIZE_CMD_HEADER)));
    // 写入总数量
    byteCount = packSize - SIZE_CMD_HEADER - SIZE_BASE_ADDRESS - SIZE_BUFF_SIZE - SIZE_CRC;
    // 编程buff大小
    bufferWriteBytes = reverse2(*((uint16_t *)(cmdBuf + SIZE_CMD_HEADER + SIZE_BASE_ADDRESS)));
    if ((baseAddress & 1) ||
        (bufferWriteBytes != 0 && ((bufferWriteBytes & 1) || bufferWriteBytes > 512)))
        return;
    if (!legacy_prepare_power(1))
        return;
    // 数据
    dataBuf = cmdBuf + SIZE_CMD_HEADER + SIZE_BASE_ADDRESS + SIZE_BUFF_SIZE;
    writtenCount = 0;

    while (writtenCount < byteCount && !cmdEnd)
    {
        if (bufferWriteBytes == 0)
        {
            rom_unlock();
            rom_cmd(0x555, 0xa0);

            cart_romWrite_data(baseAddress >> 1, dataBuf, 1);

            if (!romWaitForDone(baseAddress >> 1, reverse2(*((uint16_t *)dataBuf))))
                return;

            baseAddress += 2;
            dataBuf += 2;
            writtenCount += 2;
        }
        else
        {
            wrLen = min(byteCount - writtenCount, bufferWriteBytes);

            rom_unlock();
            rom_cmd(baseAddress >> 1, 0x25);
            rom_cmd(baseAddress >> 1, wrLen / 2 - 1);

            cart_romWrite_data(baseAddress >> 1, dataBuf, wrLen / 2);

            rom_cmd(baseAddress >> 1, 0x29);

            if (!romWaitForDone((baseAddress + wrLen - 2) >> 1,
                                reverse2(*((uint16_t *)(dataBuf + wrLen - 2)))))
                return;

            baseAddress += wrLen;
            dataBuf += wrLen;
            writtenCount += wrLen;
        }
    }

    if (!cmdEnd) uart_responAck();
}

// rom写入透传
// i 2B.包大小 0xf5 4B.始地址 nB.数据 2B.CRC
// o 0xaa
void romWrite()
{
    uint32_t baseAddress;
    uint16_t byteCount;
    uint8_t *dataBuf;
    uint16_t packSize;

    packSize = (uint16_t)cmdBuf[0] | ((uint16_t)cmdBuf[1] << 8);
    // 基地址
    baseAddress = reverse4(*((uint32_t *)(cmdBuf + SIZE_CMD_HEADER)));
    // 写入总数量
    byteCount = packSize - SIZE_CMD_HEADER - SIZE_BASE_ADDRESS - SIZE_CRC;
    // 数据
    dataBuf = cmdBuf + SIZE_CMD_HEADER + SIZE_BASE_ADDRESS;

    cart_gbaRomAddrSetup(baseAddress);
    if (!cmdEnd)
        cart_romWrite_continuous(baseAddress, dataBuf, byteCount / 2);
    CART_CS1 = 1;
    cart_setDirection_a(0);
    cart_setDirection_ad(0);

    if (!cmdEnd) uart_responAck();
}

// rom 读取透传
// i 2B.包大小 0xf6 4B.始地址 2B.读取数量 2B.CRC
// o 2B.CRC nB.数据
void romRead()
{
    uint32_t baseAddress; // 基地址
    uint16_t byteCount;   // 读取总数量
    uint16_t rdLen, i, words;
    uint8_t skip;

    // 基地址
    baseAddress = reverse4(*((uint32_t *)(cmdBuf + SIZE_CMD_HEADER)));
    // 读取总数量
    byteCount = reverse2(*((uint16_t *)(cmdBuf + SIZE_CMD_HEADER + SIZE_BASE_ADDRESS)));
    if (baseAddress >= 0x2000000UL || byteCount > 0x2000000UL - baseAddress)
        return;
    if (byteCount > 0 && !legacy_prepare_power(1))
        return;

    uart_responData(responCrc, 2);

    for (i = 0; i < byteCount && !cmdEnd;)
    {
        skip = (uint8_t)(baseAddress & 1);
        rdLen = min(byteCount - i, (sizeof(responBuf) - 2)); // 保留 62B 短包上限，skip=1 时至多占满 64B
        words = (rdLen + skip + 1) >> 1;

        cart_romRead(baseAddress >> 1, responBuf, words);
        if (cmdEnd) return;
        uart_responData(responBuf + skip, rdLen);

        baseAddress += rdLen;
        i += rdLen;
    }
}

static void memWrite(uint8_t mode)
{
    uint32_t baseAddress;
    uint16_t byteCount;
    uint16_t wrLen, writtenCount;
    uint8_t *dataBuf;
    uint16_t packSize;
    uint8_t hdrSize, latency = 0, ii;

    packSize = (uint16_t)cmdBuf[0] | ((uint16_t)cmdBuf[1] << 8);
    hdrSize = (mode & 2) ? (SIZE_CMD_HEADER + SIZE_BASE_ADDRESS + SIZE_LATENCY)
                         : (SIZE_CMD_HEADER + SIZE_BASE_ADDRESS);
    byteCount = packSize - hdrSize - SIZE_CRC;
    if (byteCount == 0)
    {
        if (!cmdEnd) uart_responAck();
        return;
    }
    if (!legacy_prepare_power(!(mode & 1)))
        return;

    baseAddress = reverse4(*((uint32_t *)(cmdBuf + SIZE_CMD_HEADER)));
    if (mode & 2)
        latency = *(cmdBuf + SIZE_CMD_HEADER + SIZE_BASE_ADDRESS);
    dataBuf = cmdBuf + hdrSize;
    writtenCount = 0;

    while (writtenCount < byteCount && !cmdEnd)
    {
        wrLen = (mode & 2) ? 1 : (byteCount - writtenCount);

        if (mode & 1)
            cart_gbcWrite(baseAddress, dataBuf, wrLen);
        else
            cart_ramWrite(baseAddress, dataBuf, wrLen);

        if (mode & 2)
        {
            for (ii = 0; ii < latency; ii++)
                NOP(1);
        }

        baseAddress += wrLen;
        dataBuf += wrLen;
        writtenCount += wrLen;
    }

    if (!cmdEnd) uart_responAck();
}

static void memRead(uint8_t mode)
{
    uint32_t baseAddress;
    uint16_t byteCount;
    uint16_t rdLen, readCount, i;
    uint8_t latency = 0, ii;

    baseAddress = reverse4(*((uint32_t *)(cmdBuf + SIZE_CMD_HEADER)));
    byteCount = reverse2(*((uint16_t *)(cmdBuf + SIZE_CMD_HEADER + SIZE_BASE_ADDRESS)));
    if (byteCount > 0 && !legacy_prepare_power(!(mode & 1)))
        return;
    if (mode & 2)
        latency = *(cmdBuf + SIZE_CMD_HEADER + SIZE_BASE_ADDRESS + SIZE_BYTE_COUNT);

    uart_responData(responCrc, 2);

    for (readCount = 0; readCount < byteCount && !cmdEnd;)
    {
        rdLen = min(byteCount - readCount, (sizeof(responBuf) - 1));

        if (mode & 2)
        {
            for (i = 0; i < rdLen && !cmdEnd; i++)
            {
                if (mode & 1)
                    cart_gbcRead(baseAddress, responBuf + i, 1);
                else
                    cart_ramRead(baseAddress, responBuf + i, 1);
                for (ii = 0; ii < latency; ii++)
                    NOP(1);
                baseAddress++;
            }
        }
        else
        {
            if (mode & 1)
                cart_gbcRead(baseAddress, responBuf, rdLen);
            else
                cart_ramRead(baseAddress, responBuf, rdLen);
            baseAddress += rdLen;
        }

        if (cmdEnd) return;
        uart_responData(responBuf, rdLen);
        readCount += rdLen;
    }
}

// ram写入
// i 2B.包大小 0xf7 4B.基地址 nB.写入数据 2B.CRC
// o 0xaa
void ramWrite() { memWrite(0); }

// ram 读取
// i 2B.包大小 0xf8 4B.基地址 2B.读取数量 2B.CRC
// o 2B.CRC nB.数据
void ramRead() { memRead(0); }

void ramWrite_forFram() { memWrite(2); }

void ramRead_forFram() { memRead(2); }

void ramProgramFlash()
{
    uint16_t packSize;
    uint32_t baseAddress;
    uint16_t byteCount;
    uint8_t *dataBuf;
    uint16_t writtenCount;
    uint8_t cmd;

    packSize = (uint16_t)cmdBuf[0] | ((uint16_t)cmdBuf[1] << 8);
    // 基地址
    baseAddress = reverse4(*((uint32_t *)(cmdBuf + SIZE_CMD_HEADER)));
    // 写入总数量
    byteCount = packSize - SIZE_CMD_HEADER - SIZE_BASE_ADDRESS - SIZE_CRC;
    // 数据
    dataBuf = cmdBuf + SIZE_CMD_HEADER + SIZE_BASE_ADDRESS;
    writtenCount = 0;

    while (writtenCount < byteCount && !cmdEnd)
    {
        ram_cmd(0x5555, 0xaa);
        ram_cmd(0x2aaa, 0x55);
        ram_cmd(0x5555, 0xa0); // FLASH_COMMAND_PROGRAM
        cart_ramWrite((uint16_t)(baseAddress), dataBuf, 1);

        // wait for done
        do
        {
            if (cmdEnd) return;
            cart_ramRead((uint16_t)(baseAddress), &cmd, 1);
        } while (cmd != *dataBuf);

        baseAddress++;
        dataBuf++;
        writtenCount++;
    }

    if (!cmdEnd) uart_responAck();
}

////////////////////////////////////////////////////////////
/// 下面是gbc的功能
////////////////////////////////////////////////////////////

void gbcWrite() { memWrite(1); }

void gbcRead() { memRead(1); }

void gbcRomProgram()
{
    uint16_t packSize;
    uint32_t baseAddress;
    uint16_t byteCount;
    uint16_t bufferWriteBytes;
    uint8_t *dataBuf;
    uint16_t wrLen, writtenCount;
    uint8_t cmd;

    packSize = (uint16_t)cmdBuf[0] | ((uint16_t)cmdBuf[1] << 8);
    // 基地址
    baseAddress = reverse4(*((uint32_t *)(cmdBuf + SIZE_CMD_HEADER)));
    // 写入总数量
    byteCount = packSize - SIZE_CMD_HEADER - SIZE_BASE_ADDRESS - SIZE_BUFF_SIZE - SIZE_CRC;
    // 编程buff大小
    bufferWriteBytes = reverse2(*((uint16_t *)(cmdBuf + SIZE_CMD_HEADER + SIZE_BASE_ADDRESS)));
    if (bufferWriteBytes > 256)
        return;
    // 数据
    dataBuf = cmdBuf + SIZE_CMD_HEADER + SIZE_BASE_ADDRESS + SIZE_BUFF_SIZE;
    writtenCount = 0;

    while (writtenCount < byteCount && !cmdEnd)
    {
        if (bufferWriteBytes == 0)
        {
            gbc_unlock();
            gbc_cmd(0xaaa, 0xa0); // FLASH_COMMAND_PROGRAM
            cart_gbcWrite(baseAddress, dataBuf, 1);

            do
            {
                if (cmdEnd) return;
                cart_gbcRead(baseAddress, &cmd, 1);
            } while (cmd != *dataBuf);

            baseAddress += 1;
            dataBuf += 1;
            writtenCount += 1;
        }
        else
        {
            wrLen = min(byteCount - writtenCount, bufferWriteBytes);

            gbc_unlock();
            gbc_cmd(baseAddress, 0x25);
            gbc_cmd(baseAddress, (uint8_t)(wrLen - 1));

            cart_gbcWrite(baseAddress, dataBuf, wrLen);

            gbc_cmd(baseAddress, 0x29);

            do
            {
                if (cmdEnd) return;
                cart_gbcRead(baseAddress + wrLen - 1, &cmd, 1);
            } while (cmd != *(dataBuf + wrLen - 1));

            baseAddress += wrLen;
            dataBuf += wrLen;
            writtenCount += wrLen;
        }
    }

    if (!cmdEnd) uart_responAck();
}

void gbcWrite_forFram() { memWrite(3); }

void gbcRead_forFram() { memRead(3); }

#ifdef GBC_READ_DIAGNOSTICS
// 本次排查使用 11 字节帧：长度、EC、地址 4 字节、保留 2 字节、CRC 2 字节。
void gbcBusProbe()
{
    uint32_t address;
    uint8_t i;
    address = reverse4(*((uint32_t *)(cmdBuf + SIZE_CMD_HEADER)));
    cart_gbcProbe(address, responBuf, cmdBuf[7]);
    for (i = 0; i < 3; i++)
        responBuf[i + 3] = board_reverse_table[responBuf[i]];
    if (!cmdEnd)
    {
        uart_responData(responCrc, 2);
        uart_responData(responBuf, 16);
    }
}
#endif

// 卡带电源
// i 2B.包大小 0xa0 1B.pwr 2B.CRC
//   06 00 a0 xx 00 00
// o 无返回
void cart_power()
{
    uint8_t val = cmdBuf[3];
    if (val == 0)
    {
        legacy_power_off = 1;
        board_setPower(0);
    }
    else
    {
        legacy_power_off = 0;
        legacy_power_on(val);
    }
}

// phi分频输出
// i 2B.包大小 0xa1 1B.div 2B.CRC
//   06 00 a1 xx 00 00
// o 无返回
void cart_phi()
{
    CLK_SYSCLKO_Divider(cmdBuf[3]); // 分频系数 0~127, 0:不输出
}
