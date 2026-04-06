/*
 * PhoneOS - Görev Zamanlayıcı Header
 */

#ifndef _SCHED_H
#define _SCHED_H

#include "types.h"

/* Görev durumları */
#define TASK_RUNNING    0   /* CPU üzerinde çalışıyor */
#define TASK_READY      1   /* Çalışmaya hazır, sırada bekliyor */
#define TASK_SLEEPING   2   /* Uyuyor (timer bekleniyor) */
#define TASK_BLOCKED    3   /* I/O veya lock bekliyor */
#define TASK_ZOMBIE     4   /* Bitti, temizlenmesi bekleniyor */

/* Maksimum görev sayısı */
#define MAX_TASKS       64
#define MAX_TASK_NAME   32

/* Görev yığın boyutu (varsayılan: 16KB) */
#define DEFAULT_STACK_SIZE  (16 * 1024)

/* ============================================================
 * CPU bağlamı - görev değiştirirken kaydedilen registerlar
 * ============================================================ */
struct cpu_context {
    unsigned long x19;
    unsigned long x20;
    unsigned long x21;
    unsigned long x22;
    unsigned long x23;
    unsigned long x24;
    unsigned long x25;
    unsigned long x26;
    unsigned long x27;
    unsigned long x28;
    unsigned long fp;       /* x29 - frame pointer */
    unsigned long sp;       /* stack pointer */
    unsigned long pc;       /* program counter (sonraki çalıştırılacak komut) */
};

/* ============================================================
 * Görev kontrol bloğu (Task Control Block - TCB)
 * ============================================================ */
struct task {
    struct cpu_context  ctx;            /* CPU bağlamı (ilk olmak zorunda!) */

    uint32_t            pid;            /* Process ID */
    uint32_t            state;          /* Görev durumu */
    uint8_t             priority;       /* Öncelik (0-4) */
    uint8_t             _pad[3];

    char                name[MAX_TASK_NAME];

    void               *stack;          /* Yığın başlangıcı */
    size_t              stack_size;

    uint64_t            runtime_ticks;  /* Toplam çalışma süresi (tick) */
    uint64_t            wake_tick;      /* Uyandırılacağı tick (uyku modu) */

    struct task        *next;           /* Hazır kuyruğu için */
    struct task        *prev;

    int                 exit_code;
};

/* ============================================================
 * Zamanlayıcı API
 * ============================================================ */
void sched_init(void);
void sched_start(void);         /* İlk görevi başlat (dönmez) */
void sched_tick(void);          /* Timer interrupt'tan çağrılır */
void schedule(void);            /* Gönüllü görev değiştirme */

/* Görev oluşturma/silme */
struct task *task_create(const char *name, void (*entry)(void), uint8_t priority);
void task_exit(int code);
void task_sleep(uint32_t ms);

/* Mevcut görevi al */
struct task *current_task(void);

/* Bağlam değiştirme (switch.S'de implement edilir) */
void cpu_switch_to(struct task *prev, struct task *next);

/* Sistem tick sayacı */
extern volatile uint64_t jiffies;

/* ms -> tick dönüşümü (1000 Hz varsayılan) */
#define MS_TO_TICKS(ms)     ((ms))
#define TICKS_TO_MS(ticks)  ((ticks))

#endif /* _SCHED_H */
