/*
 * PhoneOS - Init Prosesi (PID 1)
 * Sistemin ilk kullanıcı prosesi
 *
 * Görevleri:
 * 1. Temel servisleri başlat
 * 2. Shell'i başlat
 * 3. Zombie prosesleri temizle (reaper)
 */

#include "../../kernel/include/kernel.h"
#include "../../kernel/include/sched.h"
#include "../../kernel/include/printk.h"
#include "../../kernel/include/uart.h"

/* Shell'i başlatma fonksiyonu (shell.c'de tanımlı) */
extern void shell_main(void);

/* ============================================================
 * init_process: PID 1 - her şeyin başladığı yer
 * ============================================================ */
void init_process(void) {
    printk("[INIT] PID 1 başladı\r\n");
    printk("[INIT] Servisler yükleniyor...\r\n");

    /* Kısa bekleme - donanımın oturması için */
    /* task_sleep(100); -- QEMU'da timer IRQ gelinceye kadar atla */

    printk("\r\n");
    printk("========================================\r\n");
    printk("  PhoneOS v0.1.0-alpha hazir!\r\n");
    printk("  Huawei ALE-21 / Kirin 620\r\n");
    printk("========================================\r\n");
    printk("\r\n");

    /* Shell'i ayrı görev olarak başlat */
    task_create("shell", shell_main, TASK_PRIORITY_NORMAL);

    /* Init: reaper döngüsü (zombie prosesleri bekle) */
    for (;;) {
        task_sleep(1000); /* 1 saniyede bir kontrol */
        /* TODO: waitpid implementasyonu */
    }
}
