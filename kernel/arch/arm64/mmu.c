/*
 * PhoneOS - MMU (Bellek Yönetim Birimi) Kurulumu
 * AArch64 - 4KB sayfa, 4-seviyeli sayfa tablosu
 *
 * Adres alanı:
 *   TTBR0 (kullanıcı):  0x0000_0000_0000_0000 - 0x0000_FFFF_FFFF_FFFF
 *   TTBR1 (kernel):     0xFFFF_0000_0000_0000 - 0xFFFF_FFFF_FFFF_FFFF
 *
 * Kirin 620 için 40-bit fiziksel adres (1TB)
 */

#include "../../include/mm.h"
#include "../../include/kernel.h"
#include "sysregs.h"

/*
 * AArch64 sayfa tablosu yapısı (4KB granule, 48-bit VA):
 * L0 (PGD): [47:39] -> 512 giriş, her biri 512GB kapsıyor
 * L1 (PUD): [38:30] -> 512 giriş, her biri 1GB kapsıyor
 * L2 (PMD): [29:21] -> 512 giriş, her biri 2MB kapsıyor
 * L3 (PTE): [20:12] -> 512 giriş, her biri 4KB kapsıyor
 */

#define PT_ENTRIES      512     /* Her seviyede 512 giriş */
#define PT_SIZE         (PT_ENTRIES * 8)    /* 4096 byte */

/* Sayfa tablosu tipini 64-bit integer olarak tanımla */
typedef uint64_t pte_t;

/* ============================================================
 * Statik kernel sayfa tabloları (boot zamanı için)
 * Daha sonra dinamik tahsis yapılacak
 * ============================================================ */
static pte_t __aligned(4096) pgd_kernel[PT_ENTRIES];   /* L0 */
static pte_t __aligned(4096) pud_kernel[PT_ENTRIES];   /* L1 */
static pte_t __aligned(4096) pmd_kernel[PT_ENTRIES];   /* L2 */

/* Ekstra PMD tabloları (farklı bölgeler için) */
static pte_t __aligned(4096) pmd_device[PT_ENTRIES];   /* L2 - device bellek */

/* ============================================================
 * Yardımcı: Fiziksel adresin sayfa tablosu girişi olarak değeri
 * ============================================================ */
static inline uint64_t phys_to_pte_table(phys_addr_t pa) {
    return (pa & ~0xFFFUL) | PTE_VALID | PTE_TABLE;
}

static inline uint64_t phys_to_pte_block(phys_addr_t pa, uint64_t flags) {
    /* 2MB blok haritalama (L2 düzeyinde) */
    return (pa & ~((2UL * 1024 * 1024) - 1)) | PTE_VALID | flags;
}

static inline uint64_t phys_to_pte_page(phys_addr_t pa, uint64_t flags) {
    /* 4KB sayfa haritalama (L3 düzeyinde) */
    return (pa & ~0xFFFUL) | PTE_VALID | PTE_PAGE | flags;
}

/* ============================================================
 * mmu_init: MMU'yu başlat ve kernel bellek haritasını kur
 *
 * Haritalanacak bölgeler:
 * 1. Kernel kodu/verisi: fiziksel 0x80000000 -> sanal 0xFFFF000080000000
 * 2. Çevre birimleri:    fiziksel 0xE0000000-0xFFFFFFFF -> aynı sanal adres
 * ============================================================ */
void mmu_init(void) {
    int i;

    /* Tüm tabloları sıfırla */
    for (i = 0; i < PT_ENTRIES; i++) {
        pgd_kernel[i] = 0;
        pud_kernel[i] = 0;
        pmd_kernel[i] = 0;
        pmd_device[i] = 0;
    }

    /* --------------------------------------------------------
     * Kernel adres alanı kurulumu (TTBR1 - 0xFFFF...)
     *
     * VA 0xFFFF000080000000 -> PA 0x80000000
     * Bu adres için:
     *   L0 index = [47:39] = 0 (0xFFFF_0000_xxxx_xxxx)
     *   L1 index = [38:30] = 2 (0x80000000 >> 30 = 2)
     *   L2 index = [29:21] = 0..63 (64 adet 2MB blok = 128MB kernel alanı)
     * -------------------------------------------------------- */

    /* PGD[0] -> PUD tablosunu göster */
    pgd_kernel[0] = phys_to_pte_table((phys_addr_t)(unsigned long)pud_kernel);

    /* PUD[2] -> PMD tablosunu göster (1GB @ 0x80000000) */
    pud_kernel[2] = phys_to_pte_table((phys_addr_t)(unsigned long)pmd_kernel);

    /* PMD: 0x80000000'dan itibaren 2MB bloklar halinde kernel belleğini haritala
     * 64 blok × 2MB = 128MB (yeterli başlangıç için) */
    uint64_t kernel_flags = PTE_ATTR_NORMAL | PTE_AF | PTE_SHARED;
    for (i = 0; i < 64; i++) {
        phys_addr_t pa = 0x80000000UL + (phys_addr_t)i * (2 * 1024 * 1024);
        pmd_kernel[i] = phys_to_pte_block(pa, kernel_flags);
    }

    /* --------------------------------------------------------
     * Çevre birimi (device) bölgesi
     * PA 0xE0000000 - 0xFFFFFFFF -> sanal aynı
     * PUD[3] -> pmd_device (1GB @ 0xC0000000)
     * pmd_device[128..255] = 0xE0000000 - 0xFFFFFFFF
     * -------------------------------------------------------- */
    pud_kernel[3] = phys_to_pte_table((phys_addr_t)(unsigned long)pmd_device);

    uint64_t device_flags = PTE_ATTR_DEVICE | PTE_AF | PTE_UXN | PTE_PXN;
    for (i = 0; i < 128; i++) {
        /* 0xE0000000'dan başla (pmd_device'ın 128. indeksinden) */
        phys_addr_t pa = 0xE0000000UL + (phys_addr_t)i * (2 * 1024 * 1024);
        pmd_device[128 + i] = phys_to_pte_block(pa, device_flags);
    }

    /* --------------------------------------------------------
     * MAIR_EL1: Bellek attribute'larını tanımla
     * -------------------------------------------------------- */
    asm volatile("msr mair_el1, %0" : : "r"((uint64_t)MAIR_VALUE) : "memory");

    /* --------------------------------------------------------
     * TCR_EL1: Translation Control Register
     * T0SZ=25 (39-bit kullanıcı VA), T1SZ=25 (39-bit kernel VA)
     * 4KB granule, Inner/Outer shareable, WB cache
     * -------------------------------------------------------- */
    uint64_t tcr = TCR_T0SZ(39) | TCR_T1SZ(39) |
                   TCR_TG0_4K | TCR_TG1_4K |
                   TCR_IRGN0_WBWA | TCR_ORGN0_WBWA |
                   TCR_IRGN1_WBWA | TCR_ORGN1_WBWA |
                   TCR_SH0_INNER | TCR_SH1_INNER |
                   TCR_IPS_40BIT;
    asm volatile("msr tcr_el1, %0" : : "r"(tcr) : "memory");

    /* --------------------------------------------------------
     * TTBR1_EL1: Kernel sayfa tablosunu yükle
     * -------------------------------------------------------- */
    phys_addr_t pgd_phys = (phys_addr_t)(unsigned long)pgd_kernel;
    asm volatile("msr ttbr1_el1, %0" : : "r"(pgd_phys) : "memory");

    /* TTBR0_EL1: Şimdilik kernel tablosuyla aynı (userspace gelince değişecek) */
    asm volatile("msr ttbr0_el1, %0" : : "r"(pgd_phys) : "memory");

    /* --------------------------------------------------------
     * MMU'yu etkinleştir
     * SCTLR_EL1: M=1 (MMU), C=1 (D-cache), I=1 (I-cache)
     * -------------------------------------------------------- */
    asm volatile("isb" : : : "memory");
    asm volatile("tlbi vmalle1" : : : "memory");
    asm volatile("dsb nsh" : : : "memory");
    asm volatile("isb" : : : "memory");

    unsigned long sctlr;
    asm volatile("mrs %0, sctlr_el1" : "=r"(sctlr));
    sctlr |= SCTLR_MMU_ENABLE | SCTLR_DCACHE | SCTLR_ICACHE;
    asm volatile("msr sctlr_el1, %0" : : "r"(sctlr) : "memory");
    asm volatile("isb" : : : "memory");
}

/* ============================================================
 * mmu_map_page: Tek sayfa haritala (dinamik kullanım için)
 * ============================================================ */
void mmu_map_page(virt_addr_t va, phys_addr_t pa, uint64_t flags) {
    /* TODO: Dinamik sayfa tablosu yönetimi (Phase 2) */
    UNUSED(va);
    UNUSED(pa);
    UNUSED(flags);
}

/* ============================================================
 * mmu_map_range: Belirli aralığı haritala
 * ============================================================ */
void mmu_map_range(virt_addr_t va, phys_addr_t pa, size_t size, uint64_t flags) {
    size_t offset;
    for (offset = 0; offset < size; offset += PAGE_SIZE) {
        mmu_map_page(va + offset, pa + offset, flags);
    }
}

/* ============================================================
 * mmu_unmap_page: Sayfa eşlemesini kaldır
 * ============================================================ */
void mmu_unmap_page(virt_addr_t va) {
    /* TODO: Phase 2 */
    UNUSED(va);
}
