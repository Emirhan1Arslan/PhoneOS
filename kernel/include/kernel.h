/*
 * PhoneOS - Ana Kernel Header
 */

#ifndef _KERNEL_H
#define _KERNEL_H

#include "types.h"

/* Kernel panic makrosu */
#define PANIC(msg) kernel_panic((msg), __FILE__, __LINE__)
#define ASSERT(cond) do { if (!(cond)) PANIC("Assert failed: " #cond); } while(0)

/* Derleme zamanı dizi boyutu */
#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))

/* Hizalama */
#define ALIGN_UP(x, a)   (((x) + (a) - 1) & ~((a) - 1))
#define ALIGN_DOWN(x, a) ((x) & ~((a) - 1))
#define IS_ALIGNED(x, a) (((x) & ((a) - 1)) == 0)

/* Min / Max */
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* Bellek erişim yardımcıları (memory-mapped I/O) */
static inline void mmio_write32(unsigned long addr, unsigned int val) {
    volatile unsigned int *p = (volatile unsigned int *)addr;
    *p = val;
}

static inline unsigned int mmio_read32(unsigned long addr) {
    volatile unsigned int *p = (volatile unsigned int *)addr;
    return *p;
}

static inline void mmio_write64(unsigned long addr, unsigned long val) {
    volatile unsigned long *p = (volatile unsigned long *)addr;
    *p = val;
}

static inline unsigned long mmio_read64(unsigned long addr) {
    volatile unsigned long *p = (volatile unsigned long *)addr;
    return *p;
}

/* Memory barrier */
#define mb()    asm volatile("dsb sy" : : : "memory")
#define rmb()   asm volatile("dsb ld" : : : "memory")
#define wmb()   asm volatile("dsb st" : : : "memory")
#define isb()   asm volatile("isb"    : : : "memory")

/* Görev öncelik seviyeleri */
#define TASK_PRIORITY_IDLE      0
#define TASK_PRIORITY_LOW       1
#define TASK_PRIORITY_NORMAL    2
#define TASK_PRIORITY_HIGH      3
#define TASK_PRIORITY_REALTIME  4

/* Kernel fonksiyon prototipleri */
void kernel_main(unsigned long fdt_phys);
void kernel_panic(const char *msg, const char *file, int line);

/* Exception handler'ları (entry.S'den çağrılır) */
struct regs {
    unsigned long x[31];    /* x0-x30 */
    unsigned long elr;      /* Exception Link Register */
    unsigned long spsr;     /* Saved Program Status Register */
};

void handle_sync_exception(struct regs *regs, unsigned long esr, unsigned long far);
void handle_irq(struct regs *regs);
void handle_fiq(void);
void handle_serror(void);
void handle_syscall(struct regs *regs);

#endif /* _KERNEL_H */
