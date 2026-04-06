/*
 * PhoneOS - printk ve string fonksiyonları
 * Standart kütüphane kullanmadan sıfırdan yazılmış
 */

#include "../include/printk.h"
#include "../include/uart.h"
#include "../include/types.h"

/* ============================================================
 * String fonksiyonları
 * ============================================================ */
size_t strlen(const char *s) {
    size_t n = 0;
    while (*s++) n++;
    return n;
}

size_t strnlen(const char *s, size_t max) {
    size_t n = 0;
    while (n < max && *s++) n++;
    return n;
}

char *strcpy(char *dst, const char *src) {
    char *d = dst;
    while ((*d++ = *src++));
    return dst;
}

char *strncpy(char *dst, const char *src, size_t n) {
    size_t i = 0;
    for (; i < n && src[i]; i++)
        dst[i] = src[i];
    for (; i < n; i++)
        dst[i] = '\0';
    return dst;
}

char *strcat(char *dst, const char *src) {
    char *d = dst + strlen(dst);
    while ((*d++ = *src++));
    return dst;
}

int strcmp(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return (unsigned char)*a - (unsigned char)*b;
}

int strncmp(const char *a, const char *b, size_t n) {
    for (; n && *a && *a == *b; n--, a++, b++);
    if (n == 0) return 0;
    return (unsigned char)*a - (unsigned char)*b;
}

char *strchr(const char *s, int c) {
    while (*s) {
        if (*s == (char)c) return (char *)s;
        s++;
    }
    return (c == 0) ? (char *)s : NULL;
}

char *strrchr(const char *s, int c) {
    const char *last = NULL;
    while (*s) {
        if (*s == (char)c) last = s;
        s++;
    }
    return (c == 0) ? (char *)s : (char *)last;
}

/* ============================================================
 * Sayı -> string dönüşüm yardımcıları
 * ============================================================ */

/* Unsigned integer'ı verilen tabanda string'e çevir */
static int uint_to_str(char *buf, size_t buf_size, unsigned long val,
                        int base, int width, bool zero_pad, bool uppercase) {
    static const char digits_lower[] = "0123456789abcdef";
    static const char digits_upper[] = "0123456789ABCDEF";
    const char *digits = uppercase ? digits_upper : digits_lower;
    char tmp[64];
    int  len = 0, total = 0;
    int  i;

    if (val == 0) {
        tmp[len++] = '0';
    } else {
        while (val > 0) {
            tmp[len++] = digits[val % (unsigned)base];
            val /= (unsigned)base;
        }
    }

    /* Genişlik dolgusu */
    int padding = width - len;
    char pad_char = zero_pad ? '0' : ' ';

    if ((size_t)(total + padding) < buf_size - 1 && padding > 0) {
        for (i = 0; i < padding && total < (int)buf_size - 1; i++, total++)
            buf[total] = pad_char;
    }

    /* Rakamları ters çevirerek yaz */
    for (i = len - 1; i >= 0 && total < (int)buf_size - 1; i--, total++)
        buf[total] = tmp[i];

    return total;
}

/* ============================================================
 * vsnprintk: Format string'i buf'a yaz
 * Desteklenen format belirteçleri:
 *   %d, %i   - İşaretli decimal
 *   %u       - İşaretsiz decimal
 *   %x, %X  - Hexadecimal (küçük/büyük harf)
 *   %p       - Pointer (0x prefix'li hex)
 *   %s       - String
 *   %c       - Karakter
 *   %lu, %lx - Unsigned long
 *   %%       - Literal yüzde işareti
 *   %05d     - Sıfır dolgulu genişlik
 * ============================================================ */
static int vsnprintk_impl(char *buf, size_t size, const char *fmt, va_list args) {
    int pos = 0;
    int remaining = (int)size - 1;

#define PUT(c) do { if (pos < remaining) buf[pos++] = (c); } while(0)
#define PUTS(s) do { \
    const char *_s = (s); \
    while (*_s && pos < remaining) buf[pos++] = *_s++; \
} while(0)

    while (*fmt && pos < remaining) {
        if (*fmt != '%') {
            PUT(*fmt++);
            continue;
        }
        fmt++; /* '%' geç */

        /* Bayraklar */
        bool zero_pad = false;
        bool is_long  = false;
        int  width    = 0;

        if (*fmt == '0') {
            zero_pad = true;
            fmt++;
        }

        /* Genişlik */
        while (*fmt >= '1' && *fmt <= '9') {
            width = width * 10 + (*fmt++ - '0');
        }

        /* Uzunluk belirteci */
        if (*fmt == 'l') {
            is_long = true;
            fmt++;
            if (*fmt == 'l') fmt++; /* 'll' desteği */
        }

        char tmp[64];
        int  tmp_len;

        switch (*fmt) {
        case 'd':
        case 'i': {
            long val = is_long ? va_arg(args, long) : (long)va_arg(args, int);
            if (val < 0) { PUT('-'); val = -val; }
            tmp_len = uint_to_str(tmp, sizeof(tmp), (unsigned long)val,
                                  10, width, zero_pad, false);
            for (int i = 0; i < tmp_len; i++) PUT(tmp[i]);
            break;
        }
        case 'u': {
            unsigned long val = is_long ? va_arg(args, unsigned long)
                                        : (unsigned long)va_arg(args, unsigned int);
            tmp_len = uint_to_str(tmp, sizeof(tmp), val, 10, width, zero_pad, false);
            for (int i = 0; i < tmp_len; i++) PUT(tmp[i]);
            break;
        }
        case 'x': {
            unsigned long val = is_long ? va_arg(args, unsigned long)
                                        : (unsigned long)va_arg(args, unsigned int);
            tmp_len = uint_to_str(tmp, sizeof(tmp), val, 16, width, zero_pad, false);
            for (int i = 0; i < tmp_len; i++) PUT(tmp[i]);
            break;
        }
        case 'X': {
            unsigned long val = is_long ? va_arg(args, unsigned long)
                                        : (unsigned long)va_arg(args, unsigned int);
            tmp_len = uint_to_str(tmp, sizeof(tmp), val, 16, width, zero_pad, true);
            for (int i = 0; i < tmp_len; i++) PUT(tmp[i]);
            break;
        }
        case 'p': {
            unsigned long val = (unsigned long)va_arg(args, void *);
            PUT('0'); PUT('x');
            tmp_len = uint_to_str(tmp, sizeof(tmp), val, 16, 16, true, false);
            for (int i = 0; i < tmp_len; i++) PUT(tmp[i]);
            break;
        }
        case 's': {
            const char *s = va_arg(args, const char *);
            if (!s) s = "(null)";
            PUTS(s);
            break;
        }
        case 'c': {
            char c = (char)va_arg(args, int);
            PUT(c);
            break;
        }
        case '%':
            PUT('%');
            break;
        default:
            PUT('%');
            PUT(*fmt);
            break;
        }
        fmt++;
    }

    buf[pos] = '\0';
    return pos;
#undef PUT
#undef PUTS
}

/* ============================================================
 * Dışarıya açık API
 * ============================================================ */
int vprintk(const char *fmt, va_list args) {
    char buf[512];
    int  len = vsnprintk_impl(buf, sizeof(buf), fmt, args);
    uart_puts(buf);
    return len;
}

int printk(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int len = vprintk(fmt, args);
    va_end(args);
    return len;
}

int snprintk(char *buf, size_t size, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int len = vsnprintk_impl(buf, size, fmt, args);
    va_end(args);
    return len;
}
