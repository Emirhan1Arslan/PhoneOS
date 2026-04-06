/*
 * PhoneOS - Fiziksel Bellek Yöneticisi (PMM)
 * Buddy Allocator sistemi
 *
 * Buddy sistemi: 2^order büyüklüğünde bloklar tahsis eder.
 * Order 0 = 4KB (1 sayfa)
 * Order 1 = 8KB (2 sayfa)
 * ...
 * Order 11 = 8MB (2048 sayfa)
 */

#include "../include/mm.h"
#include "../include/kernel.h"
#include "../include/printk.h"

/* ============================================================
 * Buddy Allocator veri yapıları
 * ============================================================ */

/* Boş liste başlıkları (her order için) */
static struct page *free_lists[BUDDY_MAX_ORDER + 1];
static size_t free_list_counts[BUDDY_MAX_ORDER + 1];

/* Sayfa dizisi (her fiziksel sayfa için bir struct page) */
static struct page *page_array = NULL;
static phys_addr_t phys_start;
static phys_addr_t phys_end;
static size_t total_pages_count;

static size_t free_pages_count;

/* ============================================================
 * Sayfa -> Fiziksel adres dönüşümleri
 * ============================================================ */
phys_addr_t page_to_phys(struct page *page) {
    size_t idx = (size_t)(page - page_array);
    return phys_start + (phys_addr_t)idx * PAGE_SIZE;
}

struct page *phys_to_page(phys_addr_t addr) {
    size_t idx = (addr - phys_start) / PAGE_SIZE;
    return &page_array[idx];
}

/* ============================================================
 * Buddy numarası hesaplama
 * Bir sayfanın buddy'si: XOR ile order bit'ini tersle
 * ============================================================ */
static inline size_t page_index(struct page *page) {
    return (size_t)(page - page_array);
}

static struct page *get_buddy(struct page *page, uint32_t order) {
    size_t idx = page_index(page);
    size_t buddy_idx = idx ^ (1UL << order);
    if (buddy_idx >= total_pages_count)
        return NULL;
    return &page_array[buddy_idx];
}

/* ============================================================
 * Liste operasyonları
 * ============================================================ */
static void list_add(struct page **head, struct page *page) {
    page->next = *head;
    page->prev = NULL;
    if (*head)
        (*head)->prev = page;
    *head = page;
}

static void list_remove(struct page **head, struct page *page) {
    if (page->prev)
        page->prev->next = page->next;
    else
        *head = page->next;
    if (page->next)
        page->next->prev = page->prev;
    page->next = page->prev = NULL;
}

static bool list_contains(struct page **head, struct page *page) {
    struct page *p = *head;
    while (p) {
        if (p == page) return true;
        p = p->next;
    }
    return false;
}

/* ============================================================
 * mm_init: Fiziksel bellek yöneticisini başlat
 * @start: RAM başlangıç fiziksel adresi
 * @end:   RAM bitiş fiziksel adresi
 * ============================================================ */
void mm_init(phys_addr_t start, phys_addr_t end) {
    size_t i;

    phys_start = ALIGN_UP(start, PAGE_SIZE);
    phys_end   = ALIGN_DOWN(end, PAGE_SIZE);
    total_pages_count = (phys_end - phys_start) / PAGE_SIZE;
    free_pages_count = 0;

    /* Boş listeleri sıfırla */
    for (i = 0; i <= BUDDY_MAX_ORDER; i++) {
        free_lists[i] = NULL;
        free_list_counts[i] = 0;
    }

    /*
     * page_array: Her fiziksel sayfa için struct page
     * Bu diziyi kernel'in BSS/data bölümünde statik olarak ayıracağız.
     * 2GB RAM için: 2GB / 4KB = 524288 sayfa
     * 524288 * sizeof(struct page) = 524288 * 32 = 16MB
     *
     * Gerçek implementasyonda bu diziyi kernel'in hemen
     * bitişiğindeki bellekte tutarız.
     */
    static struct page static_page_array[64 * 1024]; /* 64K sayfa = 256MB */
    page_array = static_page_array;

    /* Tüm sayfaları başlangıçta reserved olarak işaretle */
    for (i = 0; i < total_pages_count; i++) {
        page_array[i].flags     = MEM_TYPE_RESERVED;
        page_array[i].order     = 0;
        page_array[i].next      = NULL;
        page_array[i].prev      = NULL;
        page_array[i].ref_count = 0;
    }

    /*
     * Kernel'in kapladığı alanı atlayarak geri kalanını serbest bırak
     * Kernel yaklaşık 0x80000000'dan başlar, 32MB kadar yer kaplar.
     * page_array'i de saklamamız gerekiyor (kernel veri alanı).
     *
     * Güvenli başlangıç: 0x82000000'dan (kernel'den 32MB sonra)
     */
    phys_addr_t free_start = ALIGN_UP(0x82000000UL, PAGE_SIZE);

    /* Serbest sayfaları buddy sistemine ekle */
    phys_addr_t addr = free_start;
    while (addr + PAGE_SIZE <= phys_end) {
        struct page *page = phys_to_page(addr);
        page->flags = MEM_TYPE_FREE;

        /* Tek tek (order=0) serbest listeye ekle */
        list_add(&free_lists[0], page);
        free_list_counts[0]++;
        free_pages_count++;

        addr += PAGE_SIZE;
    }

    /* Komşu sayfaları birleştirerek daha büyük bloklar oluştur */
    /* Basitlik için şu an order=0 ile çalışıyoruz, merge sonradan eklenebilir */

    printk("[MM] Fiziksel bellek: %lu MB toplam, %lu MB serbest\r\n",
           total_pages_count * 4 / 1024,
           free_pages_count * 4 / 1024);
}

/* ============================================================
 * alloc_pages: 2^order sayfa tahsis et
 * ============================================================ */
struct page *alloc_pages(uint32_t order) {
    uint32_t current_order;

    if (order > BUDDY_MAX_ORDER)
        return NULL;

    /* İstenen order'da veya daha büyük bir boş blok bul */
    for (current_order = order; current_order <= BUDDY_MAX_ORDER; current_order++) {
        if (free_lists[current_order] != NULL) {
            struct page *page = free_lists[current_order];
            list_remove(&free_lists[current_order], page);
            free_list_counts[current_order]--;

            /* Blok istenen order'dan büyükse, yarısını geri koy (split) */
            while (current_order > order) {
                current_order--;
                /* Bloğun ikinci yarısını buddy listesine ekle */
                size_t idx = page_index(page);
                struct page *buddy = &page_array[idx + (1UL << current_order)];
                buddy->flags = MEM_TYPE_FREE;
                buddy->order = current_order;
                list_add(&free_lists[current_order], buddy);
                free_list_counts[current_order]++;
            }

            page->flags = MEM_TYPE_KERNEL;
            page->order = order;
            page->ref_count = 1;

            free_pages_count -= (1UL << order);
            return page;
        }
    }

    return NULL; /* Yeterli bellek yok */
}

/* ============================================================
 * free_pages: 2^order sayfayı serbest bırak
 * ============================================================ */
void free_pages(struct page *page, uint32_t order) {
    if (!page) return;

    page->ref_count--;
    if (page->ref_count > 0) return;

    /* Buddy ile birleştirmeye çalış (merge) */
    while (order < BUDDY_MAX_ORDER) {
        struct page *buddy = get_buddy(page, order);

        if (!buddy || buddy->flags != MEM_TYPE_FREE || buddy->order != order)
            break;

        /* Buddy serbest -> birleştir */
        list_remove(&free_lists[order], buddy);
        free_list_counts[order]--;

        /* Bloğun başındaki sayfayı kullan */
        if (page_index(buddy) < page_index(page))
            page = buddy;

        order++;
    }

    page->flags = MEM_TYPE_FREE;
    page->order = order;
    list_add(&free_lists[order], page);
    free_list_counts[order]++;
    free_pages_count += (1UL << order);
}

/* ============================================================
 * İstatistikler
 * ============================================================ */
size_t mm_free_pages(void) {
    return free_pages_count;
}

size_t mm_total_pages(void) {
    return total_pages_count;
}

/* ============================================================
 * Basit kernel heap (slab benzeri, lineer bump allocator)
 * Gerçek bir slab allocator Phase 2'de eklenecek
 * ============================================================ */
static uint8_t heap_mem[4 * 1024 * 1024]; /* 4MB statik heap */
static size_t  heap_used = 0;

void *kmalloc(size_t size) {
    if (size == 0) return NULL;
    size = ALIGN_UP(size, 16); /* 16-byte hizalama */

    if (heap_used + size > sizeof(heap_mem))
        return NULL;

    void *ptr = &heap_mem[heap_used];
    heap_used += size;
    return ptr;
}

void *kzalloc(size_t size) {
    void *ptr = kmalloc(size);
    if (ptr) memset(ptr, 0, size);
    return ptr;
}

void kfree(void *ptr) {
    /* Bump allocator'da gerçek free yok - Phase 2'de slab ile değişecek */
    UNUSED(ptr);
}

void *krealloc(void *ptr, size_t new_size) {
    UNUSED(ptr);
    return kmalloc(new_size);
}

/* ============================================================
 * Bellek operasyonları
 * ============================================================ */
void *memset(void *dst, int c, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    uint8_t  v = (uint8_t)c;
    size_t   i;
    for (i = 0; i < n; i++)
        d[i] = v;
    return dst;
}

void *memcpy(void *dst, const void *src, size_t n) {
    uint8_t       *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    size_t i;
    for (i = 0; i < n; i++)
        d[i] = s[i];
    return dst;
}

void *memmove(void *dst, const void *src, size_t n) {
    uint8_t       *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    if (d < s) {
        size_t i;
        for (i = 0; i < n; i++) d[i] = s[i];
    } else {
        size_t i = n;
        while (i--) d[i] = s[i];
    }
    return dst;
}

int memcmp(const void *a, const void *b, size_t n) {
    const uint8_t *pa = (const uint8_t *)a;
    const uint8_t *pb = (const uint8_t *)b;
    size_t i;
    for (i = 0; i < n; i++) {
        if (pa[i] != pb[i])
            return (int)pa[i] - (int)pb[i];
    }
    return 0;
}
