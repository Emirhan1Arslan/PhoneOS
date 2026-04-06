/*
 * PhoneOS - Kernel Print Header
 */

#ifndef _PRINTK_H
#define _PRINTK_H

#include "types.h"

/* Ana print fonksiyonu */
int printk(const char *fmt, ...);
int snprintk(char *buf, size_t size, const char *fmt, ...);
int vprintk(const char *fmt, va_list args);

/* String fonksiyonları */
size_t strlen(const char *s);
size_t strnlen(const char *s, size_t max);
char  *strcpy(char *dst, const char *src);
char  *strncpy(char *dst, const char *src, size_t n);
char  *strcat(char *dst, const char *src);
int    strcmp(const char *a, const char *b);
int    strncmp(const char *a, const char *b, size_t n);
char  *strchr(const char *s, int c);
char  *strrchr(const char *s, int c);

#endif /* _PRINTK_H */
