/*
 * PhoneOS - Sistem Çağrısı Numaraları
 * SVC #0 ile EL0 -> EL1 geçişi yapılır
 * x8 = syscall numarası
 * x0-x5 = argümanlar
 * x0 = dönüş değeri
 */

#ifndef _SYSCALL_H
#define _SYSCALL_H

#include "types.h"

/* ============================================================
 * Sistem çağrısı numaraları
 * ============================================================ */
#define SYS_exit        0
#define SYS_write       1
#define SYS_read        2
#define SYS_open        3
#define SYS_close       4
#define SYS_sleep       5
#define SYS_getpid      6
#define SYS_fork        7   /* Phase 3 */
#define SYS_exec        8   /* Phase 3 */
#define SYS_waitpid     9   /* Phase 3 */
#define SYS_mmap        10  /* Phase 3 */
#define SYS_munmap      11  /* Phase 3 */
#define SYS_brk         12  /* Phase 3 */
#define SYS_stat        13
#define SYS_fstat       14
#define SYS_mkdir       15
#define SYS_rmdir       16
#define SYS_unlink      17
#define SYS_rename      18
#define SYS_getdents    19
#define SYS_ioctl       20
#define SYS_uptime      21
#define SYS_reboot      22

#define NR_SYSCALLS     32

/* ============================================================
 * Syscall handler
 * ============================================================ */
void syscall_init(void);
long do_syscall(unsigned long nr, unsigned long a0, unsigned long a1,
                unsigned long a2, unsigned long a3, unsigned long a4,
                unsigned long a5);

/* ============================================================
 * Kullanıcı alanı sistem çağrısı makroları (userspace kodu için)
 * ============================================================ */
static inline long syscall0(unsigned long nr) {
    long ret;
    asm volatile(
        "mov x8, %1\n"
        "svc #0\n"
        "mov %0, x0\n"
        : "=r"(ret) : "r"(nr) : "x0", "x8", "memory"
    );
    return ret;
}

static inline long syscall1(unsigned long nr, unsigned long a0) {
    long ret;
    asm volatile(
        "mov x0, %2\n"
        "mov x8, %1\n"
        "svc #0\n"
        "mov %0, x0\n"
        : "=r"(ret) : "r"(nr), "r"(a0) : "x0", "x8", "memory"
    );
    return ret;
}

static inline long syscall3(unsigned long nr, unsigned long a0,
                             unsigned long a1, unsigned long a2) {
    long ret;
    asm volatile(
        "mov x0, %2\n"
        "mov x1, %3\n"
        "mov x2, %4\n"
        "mov x8, %1\n"
        "svc #0\n"
        "mov %0, x0\n"
        : "=r"(ret)
        : "r"(nr), "r"(a0), "r"(a1), "r"(a2)
        : "x0", "x1", "x2", "x8", "memory"
    );
    return ret;
}

/* Kullanışlı sarmalayıcılar */
static inline void sys_exit(int code) {
    syscall1(SYS_exit, (unsigned long)code);
}

static inline long sys_write(int fd, const void *buf, size_t len) {
    return syscall3(SYS_write, (unsigned long)fd, (unsigned long)buf, (unsigned long)len);
}

static inline long sys_read(int fd, void *buf, size_t len) {
    return syscall3(SYS_read, (unsigned long)fd, (unsigned long)buf, (unsigned long)len);
}

static inline void sys_sleep(unsigned int ms) {
    syscall1(SYS_sleep, (unsigned long)ms);
}

static inline int sys_getpid(void) {
    return (int)syscall0(SYS_getpid);
}

#endif /* _SYSCALL_H */
