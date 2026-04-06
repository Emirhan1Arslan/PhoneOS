/*
 * PhoneOS - ARM Generic Timer Driver
 * ARMv8 sistem timer'ı kullanıyor
 *
 * ARM Generic Timer:
 * - Her CPU çekirdeğinde yerleşik
 * - CNTPCT_EL0: Fiziksel sayaç
 * - CNTP_TVAL_EL0: Countdown timer
 * - CNTP_CTL_EL0: Kontrol register
 */

#include "timer.h"
#include "../../kernel/include/kernel.h"
#include "../../kernel/include/gic.h"
#include "../../kernel/include/sched.h"
#include "../../kernel/arch/arm64/sysregs.h"

/* Sistem tick sayacı - volatile, interrupt'dan yazılıyor */
volatile uint64_t jiffies = 0;

/* Timer frekansı (Hz) ve döngü başına sayaç değeri */
static uint32_t timer_hz;
static uint64_t timer_interval;    /* Her tick arasındaki sayaç farkı */

/* ============================================================
 * Yardımcı: Sistem sayacını oku
 * ============================================================ */
static inline uint64_t get_cntpct(void) {
    uint64_t val;
    asm volatile("mrs %0, cntpct_el0" : "=r"(val));
    return val;
}

/* ============================================================
 * Yardımcı: Timer frekansını oku (donanımdan)
 * ============================================================ */
static inline uint64_t get_cntfrq(void) {
    uint64_t val;
    asm volatile("mrs %0, cntfrq_el0" : "=r"(val));
    return val;
}

/* ============================================================
 * timer_handler: Timer interrupt handler
 * IRQ 30 (PPI #14) geldiğinde çağrılır
 * ============================================================ */
void timer_handler(void) {
    /* Tick sayacını artır */
    jiffies++;

    /* Sonraki interrupt'ı ayarla */
    asm volatile("msr cntp_tval_el0, %0" : : "r"(timer_interval));

    /* Scheduler'a bildir (preemptive multitasking) */
    sched_tick();
}

/* ============================================================
 * timer_init: ARM Generic Timer'ı başlat
 * @hz: İstenen interrupt frekansı (örn. 1000 = 1ms)
 * ============================================================ */
void timer_init(uint32_t hz) {
    uint64_t cntfrq;

    timer_hz = hz;

    /* Donanımın sayaç frekansını öğren */
    cntfrq = get_cntfrq();

    if (cntfrq == 0) {
        /* Bazı bootloader'lar CNTFRQ'yu ayarlamaz, varsayılan kullan */
        cntfrq = 19200000; /* 19.2 MHz - Kirin 620 varsayılan */
        asm volatile("msr cntfrq_el0, %0" : : "r"(cntfrq));
    }

    /* Tick başına interval hesapla */
    timer_interval = cntfrq / hz;

    /* IRQ handler'ı kaydet */
    request_irq(IRQ_TIMER0, (irq_handler_t)timer_handler, NULL, "arm-timer");

    /* Timer'ı başlat */
    asm volatile("msr cntp_tval_el0, %0" : : "r"(timer_interval));

    /* Timer'ı etkinleştir (EL1 fiziksel timer) */
    uint64_t ctl = CNTP_CTL_ENABLE;  /* Enable, unmask */
    asm volatile("msr cntp_ctl_el0, %0" : : "r"(ctl));
    asm volatile("isb");

    /* GIC'te timer interrupt'ını etkinleştir */
    gic_enable_irq(IRQ_TIMER0);
    gic_set_priority(IRQ_TIMER0, 0x80); /* Orta öncelik */
}

/* ============================================================
 * timer_get_ticks: Toplam tick sayısını döndür
 * ============================================================ */
uint64_t timer_get_ticks(void) {
    return jiffies;
}

/* ============================================================
 * udelay: Mikrosaniye gecikme
 * Meşgul bekleme (busy-wait) - interrupt yok sayılır
 * ============================================================ */
void udelay(uint32_t us) {
    uint64_t cntfrq = get_cntfrq();
    uint64_t cycles = ((uint64_t)us * cntfrq) / 1000000ULL;
    uint64_t start = get_cntpct();

    while ((get_cntpct() - start) < cycles) {
        /* Meşgul bekle */
        asm volatile("nop");
    }
}

/* ============================================================
 * mdelay: Milisaniye gecikme
 * ============================================================ */
void mdelay(uint32_t ms) {
    udelay(ms * 1000);
}
