#ifndef __UART_H_
#define __UART_H_

extern volatile uint16_t cmdBuf_i_wr;
extern uint16_t cmdBuf_i_rd;
extern volatile BOOL cmdEnd;

void uart_setControlLine(BOOL rts, BOOL dtr);
void uart_usbReset(void);
bit uart_is_legacy_running(void);
void uart_cmdRecv();
void uart_cmdHandler();

#endif