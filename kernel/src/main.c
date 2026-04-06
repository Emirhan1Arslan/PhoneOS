/*
 * PhoneOS - Kernel Ana Başlatma
 * Huawei ALE-21 / Kirin 620
 *
 * Bu fonksiyon entry.S'den çağrılır.
 * Sıra: donanım init -> bellek yönetimi -> görev yönetimi -> shell
 */

#include "kernel.h"
#include "mm.h"
#include "sched.h"
#include "uart.h"
#include "gic.h"
#include "timer.h"
#include "mmu.h"
#include "printk.h"
#include "syscall.h"
#include "fs.h"

/* Boot banner */
static const char *PHONEOS_BANNER =
    "\r\n"
    "  ____  _                      ___  ____  \r\n"
    " |  _ \\| |__   ___  _ __   ___|/ _ \\/ ___| \r\n"
    " | |_) | '_ \\ / _ \\| '_ \\ / _ \\ | | \\___ \\ \r\n"
    " |  __/| | | | (_) | | | |  __/ |_| |___) |\r\n"
    " |_|   |_| |_|\\___/|_| |_|\\___|\\___/|____/ \r\n"
    "\r\n"
    " Huawei ALE-21 (Kirin 620 / ARMv8-A)\r\n"
    " Sifirdan yapilmis isletim sistemi\r\n"
    " ====================================\r\n"
    "\r\n";

/* Kernel versiyon bilgisi */
#define PHONEOS_VERSION_MAJOR   0
#define PHONEOS_VERSION_MINOR   1
#define PHONEOS_VERSION_PATCH   0
#define PHONEOS_VERSION_STR     "0.1.0-alpha"

/* ============================================================
 * kernel_main: Kernelin C kodu başlangıç noktası
 * @fdt_phys: Flattened Device Tree fiziksel adresi (bootloader'dan)
 * ============================================================ */
void kernel_main(unsigned long fdt_phys)
{
#ifdef KERNEL_TEST_BOOT
    /* ============================================================
     * MINIMAL BOOT TEST
     * Kernel calisiyorsa telefonu 3 saniye sonra kapatir.
     * Huawei logosunda 3sn bekle -> kapanirsa = KERNEL CALISIYOR!
     * ============================================================ */
    (void)fdt_phys;

    /* Busy-wait ~3 saniye (yaklaşık) */
    for (volatile unsigned long i = 0; i < 100000000UL; i++) {
        asm volatile("nop");
    }

    /* PSCI SYSTEM_OFF - telefonu kapat */
    asm volatile(
        "ldr x0, =0x84000008\n"  /* PSCI SYSTEM_OFF */
        "hvc #0\n"
        ::: "x0", "x1", "x2", "x3"
    );

    /* Buraya gelmemeli, ama gelirse sonsuz döngü */
    while(1) { asm volatile("wfi"); }
#endif

    /* --------------------------------------------------------
     * 1. UART'ı başlat - ilk iş, debug çıktısı alabilmek
     * -------------------------------------------------------- */
    uart_init();
    uart_puts(PHONEOS_BANNER);
    uart_puts("[BOOT] UART hazir\r\n");

    /* --------------------------------------------------------
     * 2. Exception Vector Table'ı yükle
     * -------------------------------------------------------- */
    extern void exception_vectors(void);
    asm volatile("msr vbar_el1, %0" : : "r"(&exception_vectors) : "memory");
    uart_puts("[BOOT] Exception vectors yuklendi\r\n");

    /* --------------------------------------------------------
     * 3. MMU ve bellek haritasını kur
     * -------------------------------------------------------- */
    uart_puts("[BOOT] MMU baslatiliyor...\r\n");
#ifndef SKIP_MMU
    mmu_init();
#else
    uart_puts("[BOOT] MMU atlandi (QEMU modu)\r\n");
#endif
    uart_puts("[BOOT] MMU aktif\r\n");

    /* --------------------------------------------------------
     * 4. Fiziksel bellek yöneticisini başlat (PMM)
     * RAM: 2GB @ 0x0000000080000000
     * -------------------------------------------------------- */
    uart_puts("[BOOT] Bellek yoneticisi baslatiliyor...\r\n");
    mm_init(0x80000000UL, 0x100000000UL);  /* 2GB: 0x80000000 - 0xFFFFFFFF */
    printk("[BOOT] Bellek: %lu MB kullanilabilir\r\n", mm_free_pages() * 4 / 1024);

    /* --------------------------------------------------------
     * 5. GIC (Interrupt Controller) başlat
     * -------------------------------------------------------- */
    printk("[BOOT] GIC baslatiliyor...\r\n");
    gic_init();
    printk("[BOOT] GIC hazir\r\n");

    /* --------------------------------------------------------
     * 6. Sistem timer'ı başlat (1000 Hz = 1ms tick)
     * -------------------------------------------------------- */
    printk("[BOOT] Timer baslatiliyor (1000 Hz)...\r\n");
    timer_init(1000);
    printk("[BOOT] Timer hazir\r\n");

    /* --------------------------------------------------------
     * 7. Sistem çağrısı tablosunu başlat
     * -------------------------------------------------------- */
    syscall_init();

    /* --------------------------------------------------------
     * 8. Dosya sistemini başlat
     * -------------------------------------------------------- */
    printk("[BOOT] Dosya sistemi baslatiliyor...\r\n");
    fs_init();

    /* --------------------------------------------------------
     * 9. Görev zamanlayıcısını (scheduler) başlat
     * -------------------------------------------------------- */
    printk("[BOOT] Zamanlayici baslatiliyor...\r\n");
    sched_init();
    printk("[BOOT] Zamanlayici hazir\r\n");

    /* --------------------------------------------------------
     * 8. Interrupt'ları etkinleştir
     * -------------------------------------------------------- */
    asm volatile("msr daifclr, #0xF");  /* DAIF maskelerini temizle */
    printk("[BOOT] Interrupt'lar etkin\r\n");

    /* --------------------------------------------------------
     * 9. Sistem bilgisi yazdır
     * -------------------------------------------------------- */
    printk("\r\n");
    printk("=== PhoneOS v%s ===\r\n", PHONEOS_VERSION_STR);
    printk("  CPU: ARM Cortex-A53 (ARMv8-A)\r\n");
    printk("  SoC: HiSilicon Kirin 620\r\n");
    printk("  FDT: 0x%016lx\r\n", fdt_phys);
    printk("  RAM: 2048 MB\r\n");
    printk("  Kernel: 0x%016lx\r\n", (unsigned long)&kernel_main);
    printk("\r\n");

    /* --------------------------------------------------------
     * 10. Init prosesini başlat (PID 1)
     * -------------------------------------------------------- */
    printk("[BOOT] Init prosesi baslatiliyor...\r\n");
    extern void init_process(void);
    task_create("init", init_process, TASK_PRIORITY_NORMAL);

    /* --------------------------------------------------------
     * 11. Zamanlayıcıyı başlat - bu noktadan sonra
     *     kontrol görev zamanlayıcısına geçer
     * -------------------------------------------------------- */
    printk("[BOOT] Sistem hazir! Zamanlayici devreye giriyor...\r\n");
    sched_start();

    /* Buraya asla gelinmemeli */
    printk("[ERROR] Kernel beklenmedik sekilde sonlandi!\r\n");
    for (;;) {
        asm volatile("wfi");
    }
}

/* ============================================================
 * Panic: Kurtarılamaz hata durumu
 * ============================================================ */
void kernel_panic(const char *msg, const char *file, int line)
{
    /* Interrupt'ları kapat */
    asm volatile("msr daifset, #0xF");

    uart_puts("\r\n");
    uart_puts("========== KERNEL PANIC ==========\r\n");
    uart_puts("Hata: ");
    uart_puts(msg);
    uart_puts("\r\n");
    uart_puts("Dosya: ");
    uart_puts(file);
    uart_puts("\r\n");
    /* Sonsuz döngü - sistem dondu */
    for (;;) {
        asm volatile("wfi");
    }
}
