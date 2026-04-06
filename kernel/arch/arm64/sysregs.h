/*
 * PhoneOS - ARM64 Sistem Register Tanımları
 * Kirin 620 / Cortex-A53 için
 */

#ifndef _SYSREGS_H
#define _SYSREGS_H

/* ============================================================
 * SCTLR_EL1 - System Control Register
 * ============================================================ */
#define SCTLR_MMU_ENABLE    (1 << 0)    /* M: MMU etkinleştir */
#define SCTLR_ALIGNMENT     (1 << 1)    /* A: Alignment check */
#define SCTLR_DCACHE        (1 << 2)    /* C: Data cache */
#define SCTLR_ICACHE        (1 << 12)   /* I: Instruction cache */
#define SCTLR_WXNBIT        (1 << 19)   /* WXN: Write implies Execute Never */

/* ============================================================
 * HCR_EL2 - Hypervisor Configuration Register
 * ============================================================ */
#define HCR_RW              (1UL << 31) /* EL1 = AArch64 modu */
#define HCR_HCD             (1UL << 29) /* HVC disable */

/* ============================================================
 * SPSR - Saved Program Status Register değerleri
 * ============================================================ */
#define SPSR_EL1h           0x3C5       /* EL1h, DAIF masked */
#define SPSR_EL0t           0x000       /* EL0t, interrupts açık */

/* ============================================================
 * ESR_EL1 - Exception Syndrome Register
 * Exception class (EC) alanı: [31:26]
 * ============================================================ */
#define ESR_EC_SHIFT        26
#define ESR_EC_MASK         0x3F
#define ESR_EC(esr)         (((esr) >> ESR_EC_SHIFT) & ESR_EC_MASK)

#define ESR_EC_SVC64        0x15        /* SVC - system call (AArch64) */
#define ESR_EC_DABT_EL0     0x24        /* Data abort from EL0 */
#define ESR_EC_DABT_EL1     0x25        /* Data abort from EL1 */
#define ESR_EC_IABT_EL0     0x20        /* Instruction abort from EL0 */
#define ESR_EC_IABT_EL1     0x21        /* Instruction abort from EL1 */
#define ESR_EC_BRKPT_EL0    0x30        /* Breakpoint from EL0 */
#define ESR_EC_BRKPT_EL1    0x31        /* Breakpoint from EL1 */

/* ============================================================
 * MPIDR_EL1 - Multiprocessor Affinity Register
 * ============================================================ */
#define MPIDR_HWID_MASK     0xFF00FFFFFFUL
#define MPIDR_INVALID       0xFF000000FFUL
#define MPIDR_AFF0(mpidr)   ((mpidr) & 0xFF)          /* CPU ID */
#define MPIDR_AFF1(mpidr)   (((mpidr) >> 8) & 0xFF)   /* Cluster ID */

/* ============================================================
 * TCR_EL1 - Translation Control Register
 * ============================================================ */
#define TCR_T0SZ(x)         ((64 - (x)) << 0)
#define TCR_T1SZ(x)         ((64 - (x)) << 16)
#define TCR_IRGN0_WBWA      (1UL << 8)
#define TCR_ORGN0_WBWA      (1UL << 10)
#define TCR_IRGN1_WBWA      (1UL << 24)
#define TCR_ORGN1_WBWA      (1UL << 26)
#define TCR_SH0_INNER       (3UL << 12)
#define TCR_SH1_INNER       (3UL << 28)
#define TCR_TG0_4K          (0UL << 14)  /* 4KB granule, TTBR0 */
#define TCR_TG1_4K          (2UL << 30)  /* 4KB granule, TTBR1 */
#define TCR_IPS_40BIT       (2UL << 32)  /* 40-bit physical address */
#define TCR_AS_16BIT        (1UL << 36)  /* ASID = 16 bit */

/* ============================================================
 * MAIR_EL1 - Memory Attribute Indirection Register
 * ============================================================ */
#define MAIR_DEVICE_nGnRnE  0x00        /* Device: non-Gathering, non-Reordering, no Early Write Ack */
#define MAIR_DEVICE_nGnRE   0x04        /* Device: nGnRE */
#define MAIR_NORMAL_NC      0x44        /* Normal memory, Non-Cacheable */
#define MAIR_NORMAL_WT      0x88        /* Normal, Write-Through */
#define MAIR_NORMAL_WB      0xFF        /* Normal, Write-Back (en hızlı) */

/* Attribute index değerleri (MAIR'deki slot numarası) */
#define MT_DEVICE_nGnRnE    0           /* index 0 */
#define MT_DEVICE_nGnRE     1           /* index 1 */
#define MT_NORMAL_NC        2           /* index 2 */
#define MT_NORMAL           3           /* index 3: WB cache */

#define MAIR_VALUE  ((MAIR_DEVICE_nGnRnE << (MT_DEVICE_nGnRnE * 8)) | \
                     (MAIR_DEVICE_nGnRE  << (MT_DEVICE_nGnRE  * 8)) | \
                     (MAIR_NORMAL_NC     << (MT_NORMAL_NC     * 8)) | \
                     (MAIR_NORMAL_WB     << (MT_NORMAL        * 8)))

/* ============================================================
 * GIC - Generic Interrupt Controller v2 (Kirin 620)
 * ============================================================ */
#ifdef QEMU_VIRT
#define GICD_BASE           0x08000000UL    /* QEMU virt GIC Distributor */
#define GICC_BASE           0x08010000UL    /* QEMU virt GIC CPU Interface */
#else
#define GICD_BASE           0xF6801000UL    /* Kirin 620 GIC Distributor */
#define GICC_BASE           0xF6802000UL    /* Kirin 620 GIC CPU Interface */
#endif

/* GIC Distributor registers */
#define GICD_CTLR           0x000
#define GICD_TYPER          0x004
#define GICD_ISENABLER(n)   (0x100 + (n) * 4)
#define GICD_ICENABLER(n)   (0x180 + (n) * 4)
#define GICD_ISPENDR(n)     (0x200 + (n) * 4)
#define GICD_IPRIORITYR(n)  (0x400 + (n) * 4)
#define GICD_ITARGETSR(n)   (0x800 + (n) * 4)
#define GICD_ICFGR(n)       (0xC00 + (n) * 4)
#define GICD_SGIR           0xF00

/* GIC CPU Interface registers */
#define GICC_CTLR           0x000
#define GICC_PMR            0x004
#define GICC_IAR            0x00C
#define GICC_EOIR           0x010
#define GICC_HPPIR          0x018

/* GIC özel interrupt numaraları */
#define GIC_SPURIOUS_IRQ    1023

/* ============================================================
 * ARM Generic Timer
 * ============================================================ */
#define CNTP_CTL_ENABLE     (1 << 0)
#define CNTP_CTL_IMASK      (1 << 1)
#define CNTP_CTL_ISTATUS    (1 << 2)

/* Timer IRQ (PPI #14 = IRQ 30) */
#define TIMER_IRQ           30

#endif /* _SYSREGS_H */
