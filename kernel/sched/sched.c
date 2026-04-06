/*
 * PhoneOS - Görev Zamanlayıcı (Scheduler)
 * Round-Robin + Öncelik tabanlı
 *
 * Her priority seviyesi için ayrı bir kuyruk tutulur.
 * Yüksek öncelikli görevler her zaman önce çalışır.
 * Aynı öncelikteki görevler round-robin ile döner.
 */

#include "../include/sched.h"
#include "../include/kernel.h"
#include "../include/mm.h"
#include "../include/printk.h"

/* ============================================================
 * Zamanlayıcı veri yapıları
 * ============================================================ */

/* Her öncelik seviyesi için hazır kuyruğu */
static struct task *ready_queues[5]; /* TASK_PRIORITY_IDLE .. REALTIME */

/* Tüm görev listesi */
static struct task tasks[MAX_TASKS];
static int task_count = 0;

/* Mevcut çalışan görev */
static struct task *current = NULL;

/* Idle görevi (boş zaman görev) */
static struct task *idle_task_ptr = NULL;

/* Görev ID sayacı */
static uint32_t next_pid = 1;

/* ============================================================
 * Görev bağlam değiştirme (assembly'de implement edilir)
 * ============================================================ */
extern void cpu_switch_to(struct task *prev, struct task *next);

/* ============================================================
 * sched_init: Zamanlayıcıyı başlat
 * ============================================================ */
void sched_init(void) {
    int i;

    /* Kuyruklarısıfırla */
    for (i = 0; i < 5; i++)
        ready_queues[i] = NULL;

    /* Tüm görev slotlarını temizle */
    for (i = 0; i < MAX_TASKS; i++) {
        tasks[i].state = TASK_ZOMBIE;
        tasks[i].pid   = 0;
    }

    task_count = 0;
    current    = NULL;
}

/* ============================================================
 * Kuyruğa görev ekle
 * ============================================================ */
static void enqueue(struct task *t) {
    uint8_t prio = t->priority;
    if (prio > 4) prio = 4;

    t->state = TASK_READY;
    t->next  = NULL;
    t->prev  = NULL;

    if (ready_queues[prio] == NULL) {
        ready_queues[prio] = t;
    } else {
        /* Kuyruğun sonuna ekle (FIFO) */
        struct task *tail = ready_queues[prio];
        while (tail->next) tail = tail->next;
        tail->next = t;
        t->prev    = tail;
    }
}

/* ============================================================
 * Kuyruktan görev al
 * ============================================================ */
static struct task *dequeue_highest(void) {
    int prio;
    /* En yüksek öncelikten başla */
    for (prio = TASK_PRIORITY_REALTIME; prio >= TASK_PRIORITY_IDLE; prio--) {
        if (ready_queues[prio] != NULL) {
            struct task *t = ready_queues[prio];
            ready_queues[prio] = t->next;
            if (ready_queues[prio])
                ready_queues[prio]->prev = NULL;
            t->next = t->prev = NULL;
            return t;
        }
    }
    return NULL;
}

/* ============================================================
 * task_create: Yeni görev oluştur
 * ============================================================ */
struct task *task_create(const char *name, void (*entry)(void), uint8_t priority) {
    int i;
    struct task *t = NULL;

    /* Boş slot bul */
    for (i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].state == TASK_ZOMBIE && tasks[i].pid == 0) {
            t = &tasks[i];
            break;
        }
    }

    if (!t) {
        printk("[SCHED] Görev oluşturulamadı: maksimum görev sayısına ulaşıldı\r\n");
        return NULL;
    }

    /* Yığın (stack) ayır */
    void *stack = kmalloc(DEFAULT_STACK_SIZE);
    if (!stack) {
        printk("[SCHED] Görev yığını ayırılamadı!\r\n");
        return NULL;
    }

    /* TCB'yi doldur */
    t->pid        = next_pid++;
    t->state      = TASK_READY;
    t->priority   = (priority > 4) ? 4 : priority;
    t->stack      = stack;
    t->stack_size = DEFAULT_STACK_SIZE;
    t->runtime_ticks = 0;
    t->wake_tick  = 0;
    t->exit_code  = 0;
    t->next = t->prev = NULL;

    /* İsim kopyala */
    size_t nlen = strnlen(name, MAX_TASK_NAME - 1);
    for (size_t j = 0; j < nlen; j++) t->name[j] = name[j];
    t->name[nlen] = '\0';

    /*
     * CPU bağlamını ayarla:
     * - sp: yığının en üstü (yüksek adres, aşağı büyür)
     * - pc: görev giriş fonksiyonu
     * - x30 (lr): task_exit çağrısı (görev bitince temizleme)
     */
    unsigned long *sp_top = (unsigned long *)((unsigned char *)stack + DEFAULT_STACK_SIZE);
    sp_top--;
    *sp_top = (unsigned long)entry;  /* Görev adresi (ilk switch'te pc olarak yüklenecek) */

    t->ctx.sp  = (unsigned long)sp_top;
    t->ctx.pc  = (unsigned long)entry;
    t->ctx.fp  = 0;
    /* x19-x28: sıfır (temiz başlangıç) */
    for (i = 0; i < 10; i++)
        ((unsigned long *)&t->ctx)[i] = 0;

    /* Kuyruğa ekle */
    enqueue(t);
    task_count++;

    printk("[SCHED] Görev oluşturuldu: %s (PID=%u, öncelik=%u)\r\n",
           t->name, t->pid, t->priority);

    return t;
}

/* ============================================================
 * schedule: Bir sonraki görevi seç ve geç
 * ============================================================ */
void schedule(void) {
    struct task *prev = current;
    struct task *next;

    /* Mevcut görevi (eğer hala çalışabiliyorsa) kuyruğa geri ekle */
    if (prev && prev->state == TASK_RUNNING) {
        enqueue(prev);
    }

    /* Bir sonraki görevi seç */
    next = dequeue_highest();

    if (!next) {
        /* Çalışacak görev yok -> idle */
        next = idle_task_ptr;
        if (!next) {
            /* Idle görev bile yok, yerinde bekle */
            asm volatile("wfi");
            return;
        }
    }

    if (next == prev) {
        /* Aynı görev devam ediyor */
        next->state = TASK_RUNNING;
        return;
    }

    next->state = TASK_RUNNING;
    current = next;

    if (prev) {
        cpu_switch_to(prev, next);
    } else {
        /* İlk görev başlatma - önceki görev yok */
        cpu_switch_to(next, next); /* dummy */
    }
}

/* ============================================================
 * sched_tick: Timer interrupt'tan çağrılır (her ms)
 * ============================================================ */
void sched_tick(void) {
    extern volatile uint64_t jiffies;

    if (current) {
        current->runtime_ticks++;
    }

    /* Uyuyan görevleri uyandır */
    int i;
    for (i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].state == TASK_SLEEPING &&
            tasks[i].pid != 0 &&
            jiffies >= tasks[i].wake_tick) {
            enqueue(&tasks[i]);
        }
    }

    /* Her tick'te preemption (basit round-robin) */
    schedule();
}

/* ============================================================
 * task_sleep: Görevi belirli süre uyut
 * ============================================================ */
void task_sleep(uint32_t ms) {
    extern volatile uint64_t jiffies;

    if (!current) return;

    current->state     = TASK_SLEEPING;
    current->wake_tick = jiffies + MS_TO_TICKS(ms);

    schedule();
}

/* ============================================================
 * task_exit: Görevi sonlandır
 * ============================================================ */
void task_exit(int code) {
    if (!current) return;

    current->state     = TASK_ZOMBIE;
    current->exit_code = code;
    task_count--;

    printk("[SCHED] Görev sonlandı: %s (PID=%u, kod=%d)\r\n",
           current->name, current->pid, code);

    schedule();
    /* Buraya asla gelinmemeli */
    for (;;) asm volatile("wfi");
}

/* ============================================================
 * current_task: Mevcut çalışan görevi döndür
 * ============================================================ */
struct task *current_task(void) {
    return current;
}

/* ============================================================
 * Idle görevi - hiçbir şey yapmayan görev
 * ============================================================ */
static void idle_task_fn(void) {
    for (;;) {
        asm volatile("wfi"); /* Interrupt bekle */
    }
}

/* ============================================================
 * sched_start: Zamanlayıcıyı başlat (ilk görevi çalıştır)
 * Bu fonksiyon dönmez!
 * ============================================================ */
void sched_start(void) {
    /* Idle görevi oluştur (en düşük öncelik) */
    idle_task_ptr = task_create("idle", idle_task_fn, TASK_PRIORITY_IDLE);

    /* İlk görevi kuyruğa al */
    struct task *first = dequeue_highest();
    if (!first) {
        PANIC("Başlatılacak görev bulunamadı!");
    }

    current = first;
    first->state = TASK_RUNNING;

    /*
     * İlk görevi doğrudan başlat:
     * Stack pointer'ı ve PC'yi görevin context'inden yükle.
     * cpu_switch_to'dan farklı: sadece NEXT yükler, PREV kaydetmez.
     */
    asm volatile(
        "mov  x0, %0          \n"   /* x0 = first task (cpu_context başı) */
        "ldp  x19, x20, [x0, #0]  \n"
        "ldp  x21, x22, [x0, #16] \n"
        "ldp  x23, x24, [x0, #32] \n"
        "ldp  x25, x26, [x0, #48] \n"
        "ldp  x27, x28, [x0, #64] \n"
        "ldp  x29, x9,  [x0, #80] \n"  /* fp, sp */
        "mov  sp, x9              \n"
        "ldr  x30, [x0, #96]      \n"  /* pc -> lr */
        "ret                      \n"
        : : "r"(first) : "memory"
    );

    /* Buraya asla gelinmemeli */
    PANIC("sched_start dönmemeli!");
}
