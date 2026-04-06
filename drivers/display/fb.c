/*
 * PhoneOS - Framebuffer Display Driver
 * Huawei ALE-21: 720x1280 IPS LCD
 *
 * Bootloader zaten LCD'yi başlatıyor.
 * Biz doğrudan framebuffer'a yazıyoruz.
 */

#include "fb.h"
#include "../../kernel/include/kernel.h"
#include "../../kernel/include/mm.h"
#include "../../kernel/include/printk.h"

/* ============================================================
 * Framebuffer belleği
 * ============================================================ */
static uint32_t *fb_buf = NULL;
static bool fb_ready = false;

/* ============================================================
 * Basit 8x16 bitmap font (ASCII 32-127)
 * Her karakter: 16 byte (her byte = 1 satır, bit = piksel)
 * ============================================================ */
static const uint8_t font8x16[][16] = {
    /* ' ' (0x20) */ {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    /* '!' (0x21) */ {0,0,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0,0x18,0x18,0,0,0,0},
    /* '"' (0x22) */ {0,0,0x66,0x66,0x66,0,0,0,0,0,0,0,0,0,0,0},
    /* '#' (0x23) */ {0,0,0x36,0x36,0x7F,0x36,0x36,0x36,0x7F,0x36,0x36,0,0,0,0,0},
    /* '$' (0x24) */ {0,0x18,0x18,0x3E,0x63,0x62,0x60,0x3C,0x06,0x46,0x63,0x3E,0x18,0x18,0,0},
    /* Boş (0x25-0x2F için basit) */
    {0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},
    /* '0' (0x30) */ {0,0,0x3E,0x63,0x67,0x6F,0x7B,0x73,0x63,0x63,0x3E,0,0,0,0,0},
    /* '1' (0x31) */ {0,0,0x0C,0x1C,0x3C,0x0C,0x0C,0x0C,0x0C,0x0C,0x3F,0,0,0,0,0},
    /* '2' (0x32) */ {0,0,0x3E,0x63,0x03,0x06,0x0C,0x18,0x30,0x63,0x7F,0,0,0,0,0},
    /* '3' (0x33) */ {0,0,0x3E,0x63,0x03,0x03,0x1E,0x03,0x03,0x63,0x3E,0,0,0,0,0},
    /* '4' (0x34) */ {0,0,0x06,0x0E,0x1E,0x36,0x66,0x7F,0x06,0x06,0x0F,0,0,0,0,0},
    /* '5' (0x35) */ {0,0,0x7F,0x60,0x60,0x60,0x7E,0x03,0x03,0x63,0x3E,0,0,0,0,0},
    /* '6' (0x36) */ {0,0,0x1E,0x30,0x60,0x60,0x7E,0x63,0x63,0x63,0x3E,0,0,0,0,0},
    /* '7' (0x37) */ {0,0,0x7F,0x63,0x03,0x06,0x0C,0x18,0x18,0x18,0x18,0,0,0,0,0},
    /* '8' (0x38) */ {0,0,0x3E,0x63,0x63,0x63,0x3E,0x63,0x63,0x63,0x3E,0,0,0,0,0},
    /* '9' (0x39) */ {0,0,0x3E,0x63,0x63,0x63,0x3F,0x03,0x03,0x06,0x3C,0,0,0,0,0},
    /* ':' (0x3A) */ {0,0,0,0,0x18,0x18,0,0,0x18,0x18,0,0,0,0,0,0},
    /* ';' - '?' eksik (boş) */
    {0},{0},{0},{0},{0},
    /* '@' (0x40) */ {0},
    /* 'A' (0x41) */ {0,0,0x08,0x1C,0x36,0x63,0x63,0x7F,0x63,0x63,0x63,0,0,0,0,0},
    /* 'B' (0x42) */ {0,0,0x7E,0x63,0x63,0x63,0x7E,0x63,0x63,0x63,0x7E,0,0,0,0,0},
    /* 'C' (0x43) */ {0,0,0x3E,0x63,0x60,0x60,0x60,0x60,0x60,0x63,0x3E,0,0,0,0,0},
    /* 'D' (0x44) */ {0,0,0x7C,0x66,0x63,0x63,0x63,0x63,0x63,0x66,0x7C,0,0,0,0,0},
    /* 'E' (0x45) */ {0,0,0x7F,0x60,0x60,0x60,0x7C,0x60,0x60,0x60,0x7F,0,0,0,0,0},
    /* 'F' (0x46) */ {0,0,0x7F,0x60,0x60,0x60,0x7C,0x60,0x60,0x60,0x60,0,0,0,0,0},
    /* 'G' (0x47) */ {0,0,0x3E,0x63,0x60,0x60,0x60,0x67,0x63,0x63,0x3F,0,0,0,0,0},
    /* 'H' (0x48) */ {0,0,0x63,0x63,0x63,0x63,0x7F,0x63,0x63,0x63,0x63,0,0,0,0,0},
    /* 'I' (0x49) */ {0,0,0x3C,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x3C,0,0,0,0,0},
    /* 'J' (0x4A) */ {0,0,0x1F,0x06,0x06,0x06,0x06,0x06,0x66,0x66,0x3C,0,0,0,0,0},
    /* 'K' (0x4B) */ {0,0,0x63,0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x63,0,0,0,0,0},
    /* 'L' (0x4C) */ {0,0,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x7F,0,0,0,0,0},
    /* 'M' (0x4D) */ {0,0,0x63,0x77,0x7F,0x6B,0x63,0x63,0x63,0x63,0x63,0,0,0,0,0},
    /* 'N' (0x4E) */ {0,0,0x63,0x73,0x7B,0x6F,0x67,0x63,0x63,0x63,0x63,0,0,0,0,0},
    /* 'O' (0x4F) */ {0,0,0x3E,0x63,0x63,0x63,0x63,0x63,0x63,0x63,0x3E,0,0,0,0,0},
    /* 'P' (0x50) */ {0,0,0x7E,0x63,0x63,0x63,0x7E,0x60,0x60,0x60,0x60,0,0,0,0,0},
    /* 'Q' */ {0},{/* 'R' */ 0},
    /* 'S' (0x53) */ {0,0,0x3E,0x63,0x60,0x60,0x3E,0x03,0x03,0x63,0x3E,0,0,0,0,0},
    /* 'T' */ {0,0,0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0,0,0,0,0},
    /* 'U' */ {0,0,0x63,0x63,0x63,0x63,0x63,0x63,0x63,0x63,0x3E,0,0,0,0,0},
    /* 'V' */ {0,0,0x63,0x63,0x63,0x63,0x63,0x36,0x1C,0x08,0x08,0,0,0,0,0},
    /* 'W' */ {0},{/* 'X' */0},{/* 'Y' */0},
    /* 'Z' (0x5A) */ {0,0,0x7F,0x03,0x06,0x0C,0x18,0x30,0x60,0x60,0x7F,0,0,0,0,0},
    /* '['-'`' boş */ {0},{0},{0},{0},{0},{0},
    /* 'a' (0x61) */ {0,0,0,0,0x3E,0x03,0x3F,0x63,0x63,0x67,0x3B,0,0,0,0,0},
    /* 'b' (0x62) */ {0,0,0x60,0x60,0x60,0x7E,0x63,0x63,0x63,0x63,0x7E,0,0,0,0,0},
    /* 'c' (0x63) */ {0,0,0,0,0,0x3E,0x63,0x60,0x60,0x63,0x3E,0,0,0,0,0},
    /* 'd' (0x64) */ {0,0,0x03,0x03,0x03,0x3F,0x63,0x63,0x63,0x63,0x3F,0,0,0,0,0},
    /* 'e' (0x65) */ {0,0,0,0,0,0x3E,0x63,0x7F,0x60,0x63,0x3E,0,0,0,0,0},
    /* 'f'-'z' için basit tanımlar (boş bırakıyoruz, gerekirse doldurulur) */
};
/* Toplam font karakteri sayısı */
#define FONT_FIRST  0x20
#define FONT_COUNT  (sizeof(font8x16)/sizeof(font8x16[0]))

/* ============================================================
 * fb_init: Framebuffer'ı başlat
 * ============================================================ */
int fb_init(void) {
    /*
     * Bootloader genellikle framebuffer'ı hazırlar.
     * Fiziksel adres: tipik Kirin 620 için 0x3EA00000 veya DTB'den okunur.
     * Şimdilik statik tahsis kullanıyoruz.
     */
    fb_buf = (uint32_t *)phys_to_virt(FB_PHYS_BASE);

    /* Ekranı temizle (siyah) */
    fb_clear(COLOR_BLACK);

    fb_ready = true;
    printk("[FB] Framebuffer hazır: %dx%d @ 0x%08lx\r\n",
           FB_WIDTH, FB_HEIGHT, (unsigned long)fb_buf);
    return 0;
}

/* ============================================================
 * Temel piksel işlemleri
 * ============================================================ */
uint32_t *fb_get_buffer(void) { return fb_buf; }

void fb_clear(uint32_t color) {
    if (!fb_buf) return;
    uint32_t total = FB_WIDTH * FB_HEIGHT;
    for (uint32_t i = 0; i < total; i++)
        fb_buf[i] = color;
}

void fb_set_pixel(int x, int y, uint32_t color) {
    if (!fb_buf || x < 0 || y < 0 || x >= FB_WIDTH || y >= FB_HEIGHT) return;
    fb_buf[y * FB_WIDTH + x] = color;
}

void fb_fill_rect(int x, int y, int w, int h, uint32_t color) {
    if (!fb_buf) return;
    for (int row = y; row < y + h && row < FB_HEIGHT; row++) {
        for (int col = x; col < x + w && col < FB_WIDTH; col++) {
            if (row >= 0 && col >= 0)
                fb_buf[row * FB_WIDTH + col] = color;
        }
    }
}

/* ============================================================
 * Karakter çizimi
 * ============================================================ */
void fb_draw_char(int col, int row, char c, uint32_t fg, uint32_t bg) {
    if (!fb_buf) return;

    int px = col * FONT_W;
    int py = row * FONT_H;

    /* Font dizisindeki indeks */
    int idx = (unsigned char)c - FONT_FIRST;
    if (idx < 0 || (size_t)idx >= FONT_COUNT) {
        /* Bilinmeyen karakter -> boş kutu */
        fb_fill_rect(px, py, FONT_W, FONT_H, bg);
        return;
    }

    const uint8_t *glyph = font8x16[idx];

    for (int gy = 0; gy < FONT_H; gy++) {
        uint8_t row_bits = glyph[gy];
        for (int gx = 0; gx < FONT_W; gx++) {
            uint32_t color = (row_bits & (0x80 >> gx)) ? fg : bg;
            int px2 = px + gx;
            int py2 = py + gy;
            if (px2 < FB_WIDTH && py2 < FB_HEIGHT)
                fb_buf[py2 * FB_WIDTH + px2] = color;
        }
    }
}

void fb_draw_string(int col, int row, const char *s, uint32_t fg, uint32_t bg) {
    while (*s) {
        fb_draw_char(col++, row, *s++, fg, bg);
        if (col >= TERM_COLS) { col = 0; row++; }
    }
}

void fb_flush(void) {
    /* Cache temizle - gerçek donanımda gerekli */
    asm volatile("dc civac, %0" : : "r"(fb_buf) : "memory");
    mb();
}

/* ============================================================
 * Terminal emülatörü
 * ============================================================ */
static struct {
    int     col, row;
    uint32_t fg, bg;
    char    buf[TERM_ROWS][TERM_COLS + 1];
} term;

void fb_term_init(void) {
    term.col = 0;
    term.row = 0;
    term.fg  = TERM_FG;
    term.bg  = TERM_BG;
    fb_clear(TERM_BG);
    memset(term.buf, ' ', sizeof(term.buf));
}

static void term_scroll(void) {
    /* Bir satır yukarı kaydır */
    for (int r = 0; r < TERM_ROWS - 1; r++) {
        for (int c = 0; c < TERM_COLS; c++) {
            term.buf[r][c] = term.buf[r + 1][c];
            fb_draw_char(c, r, term.buf[r][c], term.fg, term.bg);
        }
    }
    /* Son satırı temizle */
    for (int c = 0; c < TERM_COLS; c++) {
        term.buf[TERM_ROWS - 1][c] = ' ';
        fb_draw_char(c, TERM_ROWS - 1, ' ', term.fg, term.bg);
    }
    term.row = TERM_ROWS - 1;
}

void fb_term_putc(char c) {
    if (!fb_ready) return;

    if (c == '\r') {
        term.col = 0;
        return;
    }
    if (c == '\n') {
        term.col = 0;
        term.row++;
        if (term.row >= TERM_ROWS) term_scroll();
        return;
    }
    if (c == '\b') {
        if (term.col > 0) {
            term.col--;
            term.buf[term.row][term.col] = ' ';
            fb_draw_char(term.col, term.row, ' ', term.fg, term.bg);
        }
        return;
    }

    /* İmleç çiz */
    fb_draw_char(term.col, term.row, c, term.fg, term.bg);
    term.buf[term.row][term.col] = c;
    term.col++;

    if (term.col >= TERM_COLS) {
        term.col = 0;
        term.row++;
        if (term.row >= TERM_ROWS) term_scroll();
    }
}

void fb_term_puts(const char *s) {
    while (*s) fb_term_putc(*s++);
}

void fb_term_clear(void) {
    fb_clear(TERM_BG);
    term.col = term.row = 0;
    memset(term.buf, ' ', sizeof(term.buf));
}

void fb_term_set_cursor(int col, int row) {
    term.col = col;
    term.row = row;
}
