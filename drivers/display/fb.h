/*
 * PhoneOS - Framebuffer Display Driver Header
 * Huawei ALE-21: 720x1280 IPS LCD, MIPI DSI
 */

#ifndef _FB_H
#define _FB_H

#include "../../kernel/include/types.h"

/* Ekran çözünürlüğü */
#define FB_WIDTH        720
#define FB_HEIGHT       1280
#define FB_BPP          32          /* bit per pixel: ARGB8888 */
#define FB_STRIDE       (FB_WIDTH * (FB_BPP / 8))   /* byte/satır */
#define FB_SIZE         (FB_STRIDE * FB_HEIGHT)      /* toplam byte */

/* Renk sabitler (ARGB format) */
#define COLOR_BLACK     0xFF000000
#define COLOR_WHITE     0xFFFFFFFF
#define COLOR_RED       0xFFFF0000
#define COLOR_GREEN     0xFF00FF00
#define COLOR_BLUE      0xFF0000FF
#define COLOR_YELLOW    0xFFFFFF00
#define COLOR_CYAN      0xFF00FFFF
#define COLOR_MAGENTA   0xFFFF00FF
#define COLOR_GRAY      0xFF808080
#define COLOR_DARK_GRAY 0xFF404040

/* Terminal renkleri */
#define TERM_BG         0xFF1E1E2E  /* Koyu mavi-gri arka plan */
#define TERM_FG         0xFFCDD6F4  /* Açık mavi metin */
#define TERM_CURSOR     0xFF89B4FA  /* Mavi imleç */

/*
 * Kirin 620 Display Controller (DPC/LDI)
 * Gerçek adres Device Tree'den doğrulanmalı
 */
#define FB_PHYS_BASE        0x20000000UL  /* Framebuffer fiziksel adresi (DDR'de) */

/* Kirin 620 LDI (LCD Display Interface) */
#define LDI_BASE            0xF4100000UL
#define LDI_CTRL            0x000
#define LDI_WORK_MODE       0x018
#define LDI_HRZ_CTRL0       0x020
#define LDI_HRZ_CTRL1       0x024
#define LDI_VRT_CTRL0       0x028
#define LDI_VRT_CTRL1       0x02C
#define LDI_PLR_CTRL        0x030
#define LDI_DSP_SIZE        0x044
#define LDI_INT_STATUS      0x054
#define LDI_CTRL1           0x05C
#define LDI_FRM_MSK         0x06C
#define LDI_CH_CTRL         0x070

/* ============================================================
 * Font (8x16 basit bitmap font)
 * ============================================================ */
#define FONT_W  8
#define FONT_H  16

/* Terminal boyutu */
#define TERM_COLS   (FB_WIDTH  / FONT_W)    /* 90 sütun */
#define TERM_ROWS   (FB_HEIGHT / FONT_H)    /* 80 satır */

/* ============================================================
 * API
 * ============================================================ */
int  fb_init(void);

/* Temel çizim */
void fb_clear(uint32_t color);
void fb_set_pixel(int x, int y, uint32_t color);
void fb_fill_rect(int x, int y, int w, int h, uint32_t color);
void fb_draw_char(int col, int row, char c, uint32_t fg, uint32_t bg);
void fb_draw_string(int col, int row, const char *s, uint32_t fg, uint32_t bg);
void fb_flush(void);         /* Değişiklikleri ekrana gönder */

/* Terminal (VT100 benzeri) */
void fb_term_init(void);
void fb_term_putc(char c);
void fb_term_puts(const char *s);
void fb_term_clear(void);
void fb_term_set_cursor(int col, int row);

/* Framebuffer adresi */
uint32_t *fb_get_buffer(void);

#endif /* _FB_H */
