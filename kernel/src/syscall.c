/*
 * PhoneOS - Sistem Çağrısı Implementasyonu
 * EL0 (userspace) -> EL1 (kernel) köprüsü
 */

#include "../include/syscall.h"
#include "../include/kernel.h"
#include "../include/sched.h"
#include "../include/printk.h"
#include "../include/uart.h"

/* ============================================================
 * Dosya tanımlayıcıları (basit)
 * fd 0 = stdin  (UART RX)
 * fd 1 = stdout (UART TX)
 * fd 2 = stderr (UART TX)
 * ============================================================ */
#define FD_STDIN    0
#define FD_STDOUT   1
#define FD_STDERR   2

/* Hata kodları */
#define EBADF       9
#define EINVAL      22
#define ENOSYS      38

/* ============================================================
 * Syscall implementasyonları
 * ============================================================ */

static long sys_impl_exit(int code) {
    task_exit(code);
    return 0; /* ulaşılmaz */
}

static long sys_impl_write(int fd, const void *buf, size_t len) {
    if (fd != FD_STDOUT && fd != FD_STDERR)
        return -EBADF;
    if (!buf || len == 0)
        return -EINVAL;

    const char *p = (const char *)buf;
    for (size_t i = 0; i < len; i++) {
        if (p[i] == '\n')
            uart_putc('\r');
        uart_putc(p[i]);
    }
    return (long)len;
}

static long sys_impl_read(int fd, void *buf, size_t len) {
    if (fd != FD_STDIN)
        return -EBADF;
    if (!buf || len == 0)
        return -EINVAL;

    char *p = (char *)buf;
    size_t n = 0;
    while (n < len) {
        char c = uart_getc();
        p[n++] = c;
        if (c == '\n' || c == '\r') break;
    }
    return (long)n;
}

static long sys_impl_sleep(unsigned int ms) {
    task_sleep(ms);
    return 0;
}

static long sys_impl_getpid(void) {
    struct task *t = current_task();
    return t ? (long)t->pid : 0;
}

static long sys_impl_uptime(void) {
    extern volatile uint64_t jiffies;
    return (long)(jiffies / 1000); /* saniye */
}

static long sys_impl_reboot(void) {
    printk("[SYSCALL] Sistem yeniden başlatılıyor...\r\n");
    asm volatile(
        "mov x0, #0x84000000\n"
        "movk x0, #0x9\n"
        "hvc #0\n"
    );
    for (;;) asm volatile("wfi");
    return 0;
}

/* ============================================================
 * Syscall tablosu
 * ============================================================ */
typedef long (*syscall_fn_t)(unsigned long, unsigned long, unsigned long,
                              unsigned long, unsigned long, unsigned long);

static long sys_notimpl(unsigned long nr, unsigned long a0, unsigned long a1,
                         unsigned long a2, unsigned long a3, unsigned long a4,
                         unsigned long a5) {
    UNUSED(a0); UNUSED(a1); UNUSED(a2); UNUSED(a3); UNUSED(a4); UNUSED(a5);
    printk("[SYSCALL] Implementsyon yok: %lu\r\n", nr);
    return -ENOSYS;
}

long do_syscall(unsigned long nr, unsigned long a0, unsigned long a1,
                unsigned long a2, unsigned long a3, unsigned long a4,
                unsigned long a5) {
    UNUSED(a3); UNUSED(a4); UNUSED(a5);

    switch (nr) {
    case SYS_exit:
        return sys_impl_exit((int)a0);

    case SYS_write:
        return sys_impl_write((int)a0, (const void *)a1, (size_t)a2);

    case SYS_read:
        return sys_impl_read((int)a0, (void *)a1, (size_t)a2);

    case SYS_sleep:
        return sys_impl_sleep((unsigned int)a0);

    case SYS_getpid:
        return sys_impl_getpid();

    case SYS_uptime:
        return sys_impl_uptime();

    case SYS_reboot:
        return sys_impl_reboot();

    default:
        return sys_notimpl(nr, a0, a1, a2, a3, a4, a5);
    }
}

/* ============================================================
 * handle_syscall: exception handler'dan çağrılır
 * AArch64 SVC: x8 = nr, x0-x5 = args, x0 = return
 * ============================================================ */
void handle_syscall(struct regs *regs) {
    unsigned long nr = regs->x[8];
    long ret = do_syscall(
        nr,
        regs->x[0], regs->x[1], regs->x[2],
        regs->x[3], regs->x[4], regs->x[5]
    );
    regs->x[0] = (unsigned long)ret;
}

void syscall_init(void) {
    printk("[SYSCALL] %d sistem çağrısı hazır\r\n", NR_SYSCALLS);
}
