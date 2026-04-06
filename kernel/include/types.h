/*
 * PhoneOS - Temel Tip Tanımlamaları
 * Standart kütüphane yok, her şeyi kendimiz tanımlıyoruz
 */

#ifndef _TYPES_H
#define _TYPES_H

/* Temel integer tipler */
typedef unsigned char       uint8_t;
typedef unsigned short      uint16_t;
typedef unsigned int        uint32_t;
typedef unsigned long long  uint64_t;

typedef signed char         int8_t;
typedef signed short        int16_t;
typedef signed int          int32_t;
typedef signed long long    int64_t;

/* Pointer boyutunda integer (64-bit AArch64) */
typedef unsigned long       uintptr_t;
typedef signed long         intptr_t;
typedef unsigned long       size_t;
typedef signed long         ssize_t;
typedef signed long         ptrdiff_t;

/* Boolean */
typedef int bool;
#define true  1
#define false 0

/* NULL */
#define NULL ((void *)0)

/* stdarg benzeri (derleyici built-in kullanıyoruz) */
typedef __builtin_va_list va_list;
#define va_start(ap, last)  __builtin_va_start(ap, last)
#define va_arg(ap, type)    __builtin_va_arg(ap, type)
#define va_end(ap)          __builtin_va_end(ap)
#define va_copy(dst, src)   __builtin_va_copy(dst, src)

/* Fiziksel ve sanal adres tipleri */
typedef unsigned long phys_addr_t;
typedef unsigned long virt_addr_t;

/* Sayfa adresi (4KB hizalı) */
#define PAGE_SHIFT  12
#define PAGE_SIZE   (1UL << PAGE_SHIFT)    /* 4096 */
#define PAGE_MASK   (~(PAGE_SIZE - 1))

#define PAGE_ALIGN(x)   ALIGN_UP(x, PAGE_SIZE)
#define PAGE_ALIGN_DOWN(x) ALIGN_DOWN(x, PAGE_SIZE)

/* Volatile erişim (MMIO için) */
#define READ_ONCE(x)    (*(const volatile typeof(x) *)&(x))
#define WRITE_ONCE(x,v) (*(volatile typeof(x) *)&(x) = (v))

/* unused parametreler için */
#define UNUSED(x) ((void)(x))

/* Inline / always inline */
#define __always_inline __attribute__((always_inline)) inline
#define __noinline      __attribute__((noinline))
#define __noreturn      __attribute__((noreturn))
#define __packed        __attribute__((packed))
#define __aligned(x)    __attribute__((aligned(x)))
#define __section(s)    __attribute__((section(s)))
#define __weak          __attribute__((weak))

#endif /* _TYPES_H */
