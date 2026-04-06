/*
 * PhoneOS - GIC (Generic Interrupt Controller) Driver
 * ARM GICv2 - Kirin 620
 *
 * GIC, CPU'ya gelen tüm interrupt'ları yönetir.
 * - Distributor: Interrupt'ları CPU'lara dağıtır
 * - CPU Interface: Her CPU kendi IAR/EOIR'ını okur/yazar
 */

#include "gic.h"
#include "../../kernel/include/kernel.h"
#include "../../kernel/include/uart.h"
#include "../../kernel/include/printk.h"
#include "../../kernel/arch/arm64/sysregs.h"

/* IRQ handler tablosu */
static struct {
    irq_handler_t handler;
    void         *data;
    const char   *name;
} irq_table[MAX_IRQS];

/* ============================================================
 * GIC register erişim yardımcıları
 * ============================================================ */
static inline unsigned int gicd_read(unsigned int offset) {
    return mmio_read32(GICD_BASE + offset);
}

static inline void gicd_write(unsigned int offset, unsigned int val) {
    mmio_write32(GICD_BASE + offset, val);
}

static inline unsigned int gicc_read(unsigned int offset) {
    return mmio_read32(GICC_BASE + offset);
}

static inline void gicc_write(unsigned int offset, unsigned int val) {
    mmio_write32(GICC_BASE + offset, val);
}

/* ============================================================
 * gic_init: GIC'i başlat
 * ============================================================ */
void gic_init(void) {
    unsigned int i, max_irqs;
    unsigned int typer;

    /* Distributor'ı devre dışı bırak */
    gicd_write(GICD_CTLR, 0);

    /* Desteklenen interrupt sayısını öğren */
    typer = gicd_read(GICD_TYPER);
    max_irqs = 32 * ((typer & 0x1F) + 1);
    if (max_irqs > MAX_IRQS) max_irqs = MAX_IRQS;

    /* Tüm interrupt'ları devre dışı bırak */
    for (i = 0; i < max_irqs / 32; i++) {
        gicd_write(GICD_ICENABLER(i), 0xFFFFFFFF);
    }

    /* Tüm interrupt'ların bekleyen durumlarını temizle */
    for (i = 0; i < max_irqs / 32; i++) {
        gicd_write(GICD_ISPENDR(i), 0x00000000);
    }

    /* Tüm interrupt önceliklerini orta seviyeye (0xA0) ayarla */
    for (i = 0; i < max_irqs / 4; i++) {
        gicd_write(GICD_IPRIORITYR(i), 0xA0A0A0A0);
    }

    /* Tüm interrupt'ları CPU0'a yönlendir */
    for (i = 0; i < max_irqs / 4; i++) {
        gicd_write(GICD_ITARGETSR(i), 0x01010101);
    }

    /* Tüm interrupt'ları level-triggered yap */
    for (i = 0; i < max_irqs / 16; i++) {
        gicd_write(GICD_ICFGR(i), 0);
    }

    /* Distributor'ı etkinleştir */
    gicd_write(GICD_CTLR, 1);

    /* CPU Interface: Öncelik maskesini en düşük seviyeye ayarla
     * (0xFF = tüm interrupt'lara izin ver) */
    gicc_write(GICC_PMR, 0xFF);

    /* CPU Interface'i etkinleştir */
    gicc_write(GICC_CTLR, 1);

    /* IRQ tablosunu sıfırla */
    for (i = 0; i < MAX_IRQS; i++) {
        irq_table[i].handler = NULL;
        irq_table[i].data    = NULL;
        irq_table[i].name    = NULL;
    }

    printk("[GIC] Distributor: %d IRQ destekleniyor\r\n", max_irqs);
}

/* ============================================================
 * gic_enable_irq: Belirli interrupt'ı etkinleştir
 * ============================================================ */
void gic_enable_irq(unsigned int irq) {
    if (irq >= MAX_IRQS) return;
    gicd_write(GICD_ISENABLER(irq / 32), 1U << (irq % 32));
}

/* ============================================================
 * gic_disable_irq: Belirli interrupt'ı devre dışı bırak
 * ============================================================ */
void gic_disable_irq(unsigned int irq) {
    if (irq >= MAX_IRQS) return;
    gicd_write(GICD_ICENABLER(irq / 32), 1U << (irq % 32));
}

/* ============================================================
 * gic_set_priority: Interrupt önceliğini ayarla
 * ============================================================ */
void gic_set_priority(unsigned int irq, uint8_t priority) {
    if (irq >= MAX_IRQS) return;
    unsigned int reg  = irq / 4;
    unsigned int shift = (irq % 4) * 8;
    unsigned int val  = gicd_read(GICD_IPRIORITYR(reg));
    val &= ~(0xFF << shift);
    val |=  ((unsigned int)priority << shift);
    gicd_write(GICD_IPRIORITYR(reg), val);
}

/* ============================================================
 * gic_ack_irq: Interrupt kabul et (IAR oku)
 * ============================================================ */
unsigned int gic_ack_irq(void) {
    return gicc_read(GICC_IAR) & 0x3FF;
}

/* ============================================================
 * gic_send_eoi: Interrupt işlendi bildir
 * ============================================================ */
void gic_send_eoi(unsigned int irq) {
    gicc_write(GICC_EOIR, irq);
}

/* ============================================================
 * request_irq: IRQ handler kaydet
 * ============================================================ */
int request_irq(unsigned int irq, irq_handler_t handler, void *data, const char *name) {
    if (irq >= MAX_IRQS) return -1;
    if (irq_table[irq].handler != NULL) return -1; /* Zaten kayıtlı */

    irq_table[irq].handler = handler;
    irq_table[irq].data    = data;
    irq_table[irq].name    = name;

    gic_enable_irq(irq);
    return 0;
}

/* ============================================================
 * free_irq: IRQ handler kaldır
 * ============================================================ */
void free_irq(unsigned int irq) {
    if (irq >= MAX_IRQS) return;
    gic_disable_irq(irq);
    irq_table[irq].handler = NULL;
    irq_table[irq].data    = NULL;
    irq_table[irq].name    = NULL;
}

/* ============================================================
 * handle_irq: IRQ exception handler (entry.S'den çağrılır)
 * ============================================================ */
void handle_irq(struct regs *regs) {
    UNUSED(regs);

    unsigned int irq = gic_ack_irq();

    if (irq == GIC_SPURIOUS_IRQ) {
        /* Sahte interrupt, yoksay */
        return;
    }

    if (irq < MAX_IRQS && irq_table[irq].handler != NULL) {
        irq_table[irq].handler(irq, irq_table[irq].data);
    } else {
        printk("[GIC] Kayıtsız IRQ: %u\r\n", irq);
    }

    gic_send_eoi(irq);
}

/* ============================================================
 * handle_sync_exception: Senkron exception handler
 * ============================================================ */
void handle_sync_exception(struct regs *regs, unsigned long esr, unsigned long far) {
    unsigned int ec = (unsigned int)((esr >> 26) & 0x3F);

    if (ec == 0x15) {
        /* SVC - sistem çağrısı */
        handle_syscall(regs);
        return;
    }

    printk("[EXCEPTION] Sync exception!\r\n");
    printk("  ESR: 0x%016lx  EC=0x%02x\r\n", esr, ec);
    printk("  FAR: 0x%016lx\r\n", far);
    printk("  ELR: 0x%016lx\r\n", regs->elr);
    PANIC("İşlenemeyen exception");
}

void handle_fiq(void) {
    /* FIQ şu an kullanılmıyor */
}

void handle_serror(void) {
    PANIC("SError exception - sistem hatası!");
}

/* handle_syscall: syscall.c'de tanımlı */
