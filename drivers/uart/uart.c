/*
 * PhoneOS - UART Driver
 * HiSilicon PL011 uyumlu UART (Kirin 620)
 *
 * Debug konsolu için UART6 kullanıyoruz.
 * Telefonda bu UART test pinlerine bağlı.
 */

#include "uart.h"
#include "../../kernel/include/kernel.h"

/* UART base adresini global sakla (init'te ayarlanabilir) */
static unsigned long uart_base = UART_BASE;

/* ============================================================
 * Register erişim yardımcıları
 * ============================================================ */
static inline void uart_writel(unsigned int offset, unsigned int val) {
    volatile unsigned int *reg = (volatile unsigned int *)(uart_base + offset);
    *reg = val;
}

static inline unsigned int uart_readl(unsigned int offset) {
    volatile unsigned int *reg = (volatile unsigned int *)(uart_base + offset);
    return *reg;
}

/* ============================================================
 * uart_init: UART donanımını başlat
 * 115200 baud, 8N1, FIFO etkin
 * ============================================================ */
void uart_init(void) {
    /* UART'ı devre dışı bırak */
    uart_writel(UART_CR, 0);

    /* TX bitmesini bekle */
    while (uart_readl(UART_FR) & UART_FR_BUSY);

    /* FIFO'yu temizle */
    uart_writel(UART_LCR_H, 0);

    /* Baud rate ayarla: 115200 @ 19.2MHz
     * Divisor = 19200000 / (16 * 115200) = 10.4167
     * IBRD = 10, FBRD = round(0.4167 * 64) = 27
     */
    uart_writel(UART_IBRD, UART_IBRD_VAL);
    uart_writel(UART_FBRD, UART_FBRD_VAL);

    /* Line control: 8 bit, no parity, 1 stop bit, FIFO etkin */
    uart_writel(UART_LCR_H, UART_LCR_8N1 | UART_LCR_FEN);

    /* Interrupt'ları maskele (polling modu) */
    uart_writel(UART_IMSC, 0);

    /* Interrupt flag'lerini temizle */
    uart_writel(UART_ICR, 0x7FF);

    /* UART, TX ve RX'i etkinleştir */
    uart_writel(UART_CR, UART_CR_UARTEN | UART_CR_TXE | UART_CR_RXE);
}

/* ============================================================
 * uart_putc: Tek karakter gönder
 * ============================================================ */
void uart_putc(char c) {
    /* TX FIFO doluysa bekle */
    while (uart_readl(UART_FR) & UART_FR_TXFF);
    uart_writel(UART_DR, (unsigned int)(unsigned char)c);
}

/* ============================================================
 * uart_puts: String gönder
 * \n karakterini \r\n olarak gönderir (terminal için)
 * ============================================================ */
void uart_puts(const char *s) {
    while (*s) {
        if (*s == '\n')
            uart_putc('\r');
        uart_putc(*s++);
    }
}

/* ============================================================
 * uart_getc: Karakter al (blocking)
 * ============================================================ */
char uart_getc(void) {
    /* RX FIFO dolana kadar bekle */
    while (uart_readl(UART_FR) & UART_FR_RXFE);
    return (char)(uart_readl(UART_DR) & 0xFF);
}

/* ============================================================
 * uart_getc_nonblock: Karakter al (non-blocking)
 * Dönüş: 1 = karakter var, 0 = karakter yok
 * ============================================================ */
int uart_getc_nonblock(char *c) {
    if (uart_readl(UART_FR) & UART_FR_RXFE)
        return 0;
    *c = (char)(uart_readl(UART_DR) & 0xFF);
    return 1;
}

/* ============================================================
 * Durum kontrol fonksiyonları
 * ============================================================ */
bool uart_tx_ready(void) {
    return !(uart_readl(UART_FR) & UART_FR_TXFF);
}

bool uart_rx_ready(void) {
    return !(uart_readl(UART_FR) & UART_FR_RXFE);
}
