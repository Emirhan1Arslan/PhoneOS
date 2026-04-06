/*
 * PhoneOS - Bellek Yönetimi Header
 */

#ifndef _MM_H
#define _MM_H

#include "types.h"

/* ============================================================
 * Fiziksel Bellek Yöneticisi (PMM)
 * Buddy allocator kullanıyoruz
 * ============================================================ */

/* Bellek bölgeleri */
#define MEM_TYPE_FREE       0
#define MEM_TYPE_KERNEL     1
#define MEM_TYPE_RESERVED   2
#define MEM_TYPE_MMIO       3

/* Buddy allocator maksimum düzeni (2^11 * 4KB = 8MB blok) */
#define BUDDY_MAX_ORDER     11

/* Sayfa tanımlayıcısı */
struct page {
    uint32_t flags;
    uint32_t order;         /* Buddy order (0 = tek sayfa) */
    struct page *next;      /* Boş liste için */
    struct page *prev;
    uint32_t ref_count;     /* Referans sayısı */
    uint32_t _pad;
};

/* PMM başlatma */
void mm_init(phys_addr_t start, phys_addr_t end);

/* Sayfa ayırma/serbest bırakma */
struct page *alloc_pages(uint32_t order);
void free_pages(struct page *page, uint32_t order);

/* Tek sayfa yardımcıları */
static inline struct page *alloc_page(void) { return alloc_pages(0); }
static inline void free_page(struct page *p) { free_pages(p, 0); }

/* Sayfa <-> fiziksel adres dönüşümleri */
phys_addr_t page_to_phys(struct page *page);
struct page *phys_to_page(phys_addr_t addr);

/* İstatistikler */
size_t mm_free_pages(void);
size_t mm_total_pages(void);

/* ============================================================
 * Sanal Bellek Yöneticisi (VMM) - basit heap
 * ============================================================ */
void  *kmalloc(size_t size);
void  *kzalloc(size_t size);
void   kfree(void *ptr);
void  *krealloc(void *ptr, size_t new_size);

/* Basit bellek operasyonları (memcpy, memset vb.) */
void *memset(void *dst, int c, size_t n);
void *memcpy(void *dst, const void *src, size_t n);
void *memmove(void *dst, const void *src, size_t n);
int   memcmp(const void *a, const void *b, size_t n);

/* ============================================================
 * MMU - Sayfa Tabloları (AArch64)
 * ============================================================ */

/* AArch64 sayfa tablosu giriş bayrakları */
#define PTE_VALID       (1UL << 0)
#define PTE_TABLE       (1UL << 1)
#define PTE_PAGE        (1UL << 1)     /* Leaf entry = sayfa */
#define PTE_USER        (1UL << 6)
#define PTE_RDONLY      (1UL << 7)
#define PTE_SHARED      (3UL << 8)
#define PTE_AF          (1UL << 10)    /* Access Flag */
#define PTE_NG          (1UL << 11)    /* Not Global */
#define PTE_CONT        (1UL << 52)
#define PTE_PXN         (1UL << 53)    /* Privileged eXecute Never */
#define PTE_UXN         (1UL << 54)    /* Unprivileged eXecute Never */

/* Memory attribute index (MAIR_EL1 ile eşleşmeli) */
#define PTE_ATTR_DEVICE     (0UL << 2)  /* MT_DEVICE_nGnRnE */
#define PTE_ATTR_NORMAL_NC  (2UL << 2)  /* MT_NORMAL_NC */
#define PTE_ATTR_NORMAL     (3UL << 2)  /* MT_NORMAL (cached) */

/* Kernel bellek haritası sabitleri */
#define KERNEL_VIRT_BASE    0xFFFF000000000000UL    /* Kernel sanal adres alanı başı */
#define KERNEL_PHYS_BASE    0x0000000080000000UL    /* Kernel fiziksel yüklenme adresi */
#define KERNEL_VIRT_OFFSET  (KERNEL_VIRT_BASE - KERNEL_PHYS_BASE)

/* Fiziksel -> Sanal adres dönüşümü (kernel lineer mapping) */
#define phys_to_virt(pa)    ((void *)((phys_addr_t)(pa) + KERNEL_VIRT_OFFSET))
#define virt_to_phys(va)    ((phys_addr_t)((unsigned long)(va) - KERNEL_VIRT_OFFSET))

/* MMU başlatma */
void mmu_init(void);
void mmu_map_page(virt_addr_t va, phys_addr_t pa, uint64_t flags);
void mmu_map_range(virt_addr_t va, phys_addr_t pa, size_t size, uint64_t flags);
void mmu_unmap_page(virt_addr_t va);

#endif /* _MM_H */
