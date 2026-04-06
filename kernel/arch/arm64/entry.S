/*
 * PhoneOS - ARM64 (AArch64) Kernel Entry Point
 * Target: Huawei ALE-21 / Kirin 620 / Cortex-A53
 *
 * Bu dosya çekirdeğin ilk çalışan kodu.
 * Bootloader buradan kontrolü bize devreder.
 */

#include "sysregs.h"

.section ".text.boot"
.global _start

/* ============================================================
 * _start: Kernel giriş noktası
 * Bootloader bizi EL2 veya EL1'de başlatır.
 * x0 = FDT (Flattened Device Tree) fiziksel adresi
 * ============================================================ */
_start:
#ifdef KERNEL_TEST_BOOT
    /* ============================================================
     * ULTRA MINIMAL BOOT TEST
     * Hicbir setup yok - sadece bekle ve kapat
     * Bootloader bizi calistiriyorsa telefon kapanacak
     * ============================================================ */

    /* Busy-wait ~3 saniye */
    mov     x1, #0
    ldr     x2, =150000000
1:
    add     x1, x1, #1
    cmp     x1, x2
    b.lt    1b

    /* PSCI SYSTEM_OFF (0x84000008) - HVC cagri */
    ldr     x0, =0x84000008
    hvc     #0

    /* SMC de dene (bazi bootloaderlar EL1'de baslatir) */
    ldr     x0, =0x84000008
    smc     #0

    /* Hicbiri calismadiysa sonsuz dongu */
2:  wfi
    b       2b
#endif

    /* x0'ı (FDT) hemen sakla - sonraki komutlar bozabilir */
    mov     x21, x0

    /* Sadece ilk core (CPU0) çalışsın, diğerleri beklesin */
    mrs     x1, mpidr_el1
    and     x1, x1, #0xFF           /* Cluster-local CPU ID */
    cbz     x1, 1f                  /* CPU0 ise devam et */

secondary_hang:
    /* CPU1-7: interrupt gelene kadar bekle (WFI) */
    wfi
    b       secondary_hang

1:
    /* Exception Level kontrolü */
    mrs     x0, CurrentEL
    lsr     x0, x0, #2
    cmp     x0, #2
    beq     el2_setup           /* EL2'deyiz -> EL1'e geç */
    b       el1_setup           /* Zaten EL1'deyiz */

/* ============================================================
 * EL2 -> EL1 geçişi (hypervisor seviyesinden kernel seviyesine)
 * ============================================================ */
el2_setup:
    /* HCR_EL2: EL1'i AArch64 modunda çalıştır */
    mov     x0, #(1 << 31)          /* RW bit: EL1 = AArch64 */
    msr     hcr_el2, x0

    /* SCTLR_EL1: varsayılan değer */
    mov     x0, #0x0800
    movk    x0, #0x30d0, lsl #16
    msr     sctlr_el1, x0

    /* EL1'e dönüş için SPSR ayarla */
    mov     x0, #0x3C5              /* EL1h, tüm interrupt'lar maskeli */
    msr     spsr_el2, x0

    /* EL1 stack pointer'ı ayarla - ldr ile absolute adres (adr menzil sınırı yok) */
    ldr     x0, =__boot_stack_top
    msr     sp_el1, x0

    /* EL1'e geç (eret ile) */
    adr     x0, el1_setup
    msr     elr_el2, x0
    eret

/* ============================================================
 * EL1 kurulumu: MMU kapalı, doğrudan fiziksel adres modu
 * ============================================================ */
el1_setup:
    /* Stack pointer'ı ayarla - ldr ile (BSS uzakta olabilir) */
    ldr     x0, =__boot_stack_top
    mov     sp, x0

    /* BSS bölümünü sıfırla */
    ldr     x0, =__bss_start
    ldr     x1, =__bss_end
    sub     x1, x1, x0
    cbz     x1, 2f
clear_bss:
    str     xzr, [x0], #8
    subs    x1, x1, #8
    b.gt    clear_bss
2:

    /* CPACR_EL1: FPU/SIMD erişimini etkinleştir */
    mrs     x0, cpacr_el1
    orr     x0, x0, #(0x3 << 20)   /* FPEN: trap yok */
    msr     cpacr_el1, x0

    /* Cache ve branch predictor temizle */
    ic      iallu                   /* Instruction cache invalidate */
    tlbi    vmalle1                 /* TLB invalidate */
    dsb     nsh
    isb

    /* FDT adresini ilk argüman olarak geçir, kernel_main'i çağır */
    mov     x0, x21
    bl      kernel_main

    /* kernel_main dönmemeli; dönerse sonsuz döngü */
halt:
    wfi
    b       halt

/* ============================================================
 * Exception Vector Table (AArch64)
 * ARM mimarisinde 4 exception seviyesi × 4 tip = 16 vektör
 * Her vektör 128 byte (0x80) aralıklı
 * ============================================================ */
.section ".text.vectors"
.global exception_vectors
.balign 0x800                       /* 2KB hizalama zorunlu */

exception_vectors:

/* ---- EL1t (SP_EL0 kullanarak) ---- */
.balign 0x80
vector_el1t_sync:
    b       sync_exception_handler

.balign 0x80
vector_el1t_irq:
    b       irq_handler

.balign 0x80
vector_el1t_fiq:
    b       fiq_handler

.balign 0x80
vector_el1t_serror:
    b       serror_handler

/* ---- EL1h (SP_EL1 kullanarak - normal kernel modu) ---- */
.balign 0x80
vector_el1h_sync:
    b       sync_exception_handler

.balign 0x80
vector_el1h_irq:
    b       irq_handler

.balign 0x80
vector_el1h_fiq:
    b       fiq_handler

.balign 0x80
vector_el1h_serror:
    b       serror_handler

/* ---- AArch64 EL0 (64-bit userspace) ---- */
.balign 0x80
vector_el0_64_sync:
    b       syscall_handler

.balign 0x80
vector_el0_64_irq:
    b       irq_handler

.balign 0x80
vector_el0_64_fiq:
    b       fiq_handler

.balign 0x80
vector_el0_64_serror:
    b       serror_handler

/* ---- AArch32 EL0 (32-bit compat - şimdilik kullanmıyoruz) ---- */
.balign 0x80
vector_el0_32_sync:
    b       not_implemented_handler

.balign 0x80
vector_el0_32_irq:
    b       not_implemented_handler

.balign 0x80
vector_el0_32_fiq:
    b       not_implemented_handler

.balign 0x80
vector_el0_32_serror:
    b       not_implemented_handler

/* ============================================================
 * Register kaydetme/yükleme makroları
 * ============================================================ */
.macro SAVE_ALL_REGS
    sub     sp, sp, #272            /* 34 register × 8 byte */
    stp     x0,  x1,  [sp, #0]
    stp     x2,  x3,  [sp, #16]
    stp     x4,  x5,  [sp, #32]
    stp     x6,  x7,  [sp, #48]
    stp     x8,  x9,  [sp, #64]
    stp     x10, x11, [sp, #80]
    stp     x12, x13, [sp, #96]
    stp     x14, x15, [sp, #112]
    stp     x16, x17, [sp, #128]
    stp     x18, x19, [sp, #144]
    stp     x20, x21, [sp, #160]
    stp     x22, x23, [sp, #176]
    stp     x24, x25, [sp, #192]
    stp     x26, x27, [sp, #208]
    stp     x28, x29, [sp, #224]
    mrs     x0, elr_el1
    mrs     x1, spsr_el1
    stp     x30, x0,  [sp, #240]
    str     x1,       [sp, #256]
.endm

.macro RESTORE_ALL_REGS
    ldr     x1,       [sp, #256]
    ldp     x30, x0,  [sp, #240]
    msr     elr_el1, x0
    msr     spsr_el1, x1
    ldp     x0,  x1,  [sp, #0]
    ldp     x2,  x3,  [sp, #16]
    ldp     x4,  x5,  [sp, #32]
    ldp     x6,  x7,  [sp, #48]
    ldp     x8,  x9,  [sp, #64]
    ldp     x10, x11, [sp, #80]
    ldp     x12, x13, [sp, #96]
    ldp     x14, x15, [sp, #112]
    ldp     x16, x17, [sp, #128]
    ldp     x18, x19, [sp, #144]
    ldp     x20, x21, [sp, #160]
    ldp     x22, x23, [sp, #176]
    ldp     x24, x25, [sp, #192]
    ldp     x26, x27, [sp, #208]
    ldp     x28, x29, [sp, #224]
    add     sp, sp, #272
.endm

/* ============================================================
 * Exception handler stub'ları
 * ============================================================ */
sync_exception_handler:
    SAVE_ALL_REGS
    mov     x0, sp
    mrs     x1, esr_el1             /* Exception Syndrome Register */
    mrs     x2, far_el1             /* Fault Address Register */
    bl      handle_sync_exception
    RESTORE_ALL_REGS
    eret

irq_handler:
    SAVE_ALL_REGS
    mov     x0, sp
    bl      handle_irq
    RESTORE_ALL_REGS
    eret

fiq_handler:
    SAVE_ALL_REGS
    bl      handle_fiq
    RESTORE_ALL_REGS
    eret

serror_handler:
    SAVE_ALL_REGS
    bl      handle_serror
    RESTORE_ALL_REGS
    eret

syscall_handler:
    SAVE_ALL_REGS
    mov     x0, sp
    bl      handle_syscall
    RESTORE_ALL_REGS
    eret

not_implemented_handler:
    wfi
    b       not_implemented_handler

/* ============================================================
 * Boot stack (8KB)
 * ============================================================ */
.section ".bss.stack"
.balign 16
__boot_stack_bottom:
    .fill   8192, 1, 0              /* 8KB stack */
__boot_stack_top:
