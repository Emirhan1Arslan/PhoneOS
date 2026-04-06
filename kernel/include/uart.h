/*
 * PhoneOS - UART Driver Header
 * Kirin 620 / HiSilicon UART (PL011 uyumlu)
 */

#ifndef _UART_H
#define _UART_H

#include "types.h"

/*
 * Kirin 620 UART6 - Debug konsol
 * Gerçek adresi Device Tree'den doğrulamak gerekir.
 * Tipik HiSilicon değer: 0xFDF02000
 */
#ifndef UART_BASE
#define UART_BASE       0xFDF02000UL    /* Kirin 620 - gerçek donanım */
#endif

/* PL011 UART Register offsets */
#define UART_DR         0x000   /* Data Register */
#define UART_RSR        0x004   /* Receive Status / Error Clear */
#define UART_FR         0x018   /* Flag Register */
#define UART_IBRD       0x024   /* Integer Baud Rate */
#define UART_FBRD       0x028   /* Fractional Baud Rate */
#define UART_LCR_H      0x02C   /* Line Control */
#define UART_CR         0x030   /* Control Register */
#define UART_IMSC       0x038   /* Interrupt Mask */
#define UART_MIS        0x040   /* Masked Interrupt Status */
#define UART_ICR        0x044   /* Interrupt Clear */

/* Flag Register bitleri */
#define UART_FR_RXFE    (1 << 4)    /* RX FIFO boş */
#define UART_FR_TXFF    (1 << 5)    /* TX FIFO dolu */
#define UART_FR_RXFF    (1 << 6)    /* RX FIFO dolu */
#define UART_FR_TXFE    (1 << 7)    /* TX FIFO boş */
#define UART_FR_BUSY    (1 << 3)    /* UART meşgul */

/* Line Control Register bitleri */
#define UART_LCR_FEN    (1 << 4)    /* FIFO etkinleştir */
#define UART_LCR_8N1    (3 << 5)    /* 8 bit, no parity, 1 stop */

/* Control Register bitleri */
#define UART_CR_UARTEN  (1 << 0)    /* UART etkinleştir */
#define UART_CR_TXE     (1 << 8)    /* TX etkinleştir */
#define UART_CR_RXE     (1 << 9)    /* RX etkinleştir */

/* Baud rate: 115200 @ 19.2 MHz clock
 * IBRD = floor(19200000 / (16 * 115200)) = 10
 * FBRD = round((0.4167) * 64) = 27
 */
#define UART_IBRD_VAL   10
#define UART_FBRD_VAL   27

/* API */
void uart_init(void);
void uart_putc(char c);
void uart_puts(const char *s);
char uart_getc(void);
int  uart_getc_nonblock(char *c);   /* 0 = karakter yok */
bool uart_tx_ready(void);
bool uart_rx_ready(void);

#endif /* _UART_H */
