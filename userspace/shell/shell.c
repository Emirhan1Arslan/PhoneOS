/*
 * PhoneOS - Minimal Komut Satırı Shell
 *
 * UART üzerinden kullanıcıdan komut alır ve çalıştırır.
 * Telefondaki seri port (debug UART) üzerinden erişilir.
 */

#include "../../kernel/include/kernel.h"
#include "../../kernel/include/sched.h"
#include "../../kernel/include/printk.h"
#include "../../kernel/include/uart.h"
#include "../../kernel/include/mm.h"
#include "../../kernel/include/types.h"
#include "../../kernel/include/fs.h"

/* ============================================================
 * Shell sabitleri
 * ============================================================ */
#define SHELL_MAX_CMD       256
#define SHELL_MAX_ARGS      16
#define SHELL_PROMPT        "phoneos> "

/* ============================================================
 * Komut tablosu
 * ============================================================ */
typedef int (*cmd_fn)(int argc, char **argv);

struct command {
    const char *name;
    const char *help;
    cmd_fn      fn;
};

/* İleri bildirimler */
static int cmd_help(int argc, char **argv);
static int cmd_echo(int argc, char **argv);
static int cmd_uptime(int argc, char **argv);
static int cmd_meminfo(int argc, char **argv);
static int cmd_ps(int argc, char **argv);
static int cmd_clear(int argc, char **argv);
static int cmd_reboot(int argc, char **argv);
static int cmd_version(int argc, char **argv);
static int cmd_cpuinfo(int argc, char **argv);
static int cmd_ls(int argc, char **argv);
static int cmd_cat(int argc, char **argv);
static int cmd_write(int argc, char **argv);
static int cmd_mkdir(int argc, char **argv);
static int cmd_rm(int argc, char **argv);

static const struct command commands[] = {
    { "help",    "Bu yardım mesajını göster",           cmd_help    },
    { "echo",    "Metni ekrana yaz",                    cmd_echo    },
    { "uptime",  "Sistem çalışma süresini göster",      cmd_uptime  },
    { "meminfo", "Bellek bilgilerini göster",            cmd_meminfo },
    { "ps",      "Çalışan görevleri listele",           cmd_ps      },
    { "ls",      "Dizin içeriğini listele",             cmd_ls      },
    { "cat",     "Dosya içeriğini göster",              cmd_cat     },
    { "write",   "Dosyaya metin yaz: write <dosya> <metin>", cmd_write },
    { "mkdir",   "Dizin oluştur",                       cmd_mkdir   },
    { "rm",      "Dosya sil",                           cmd_rm      },
    { "clear",   "Ekranı temizle",                      cmd_clear   },
    { "reboot",  "Sistemi yeniden başlat",              cmd_reboot  },
    { "version", "Sistem versiyonunu göster",           cmd_version },
    { "cpuinfo", "CPU bilgilerini göster",              cmd_cpuinfo },
    { NULL, NULL, NULL }
};

/* ============================================================
 * Komut implementasyonları
 * ============================================================ */
static int cmd_help(int argc, char **argv) {
    UNUSED(argc); UNUSED(argv);
    printk("\r\nKullanılabilir komutlar:\r\n");
    printk("%-12s  %s\r\n", "Komut", "Açıklama");
    printk("%-12s  %s\r\n", "------", "---------");
    for (int i = 0; commands[i].name; i++) {
        printk("  %-10s  %s\r\n", commands[i].name, commands[i].help);
    }
    printk("\r\n");
    return 0;
}

static int cmd_echo(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (i > 1) uart_putc(' ');
        uart_puts(argv[i]);
    }
    uart_puts("\r\n");
    return 0;
}

static int cmd_uptime(int argc, char **argv) {
    UNUSED(argc); UNUSED(argv);
    extern volatile uint64_t jiffies;
    uint64_t ms   = jiffies;
    uint64_t secs = ms / 1000;
    uint64_t mins = secs / 60;
    uint64_t hrs  = mins / 60;
    secs %= 60;
    mins %= 60;
    printk("Çalışma süresi: %lu saat %lu dakika %lu saniye\r\n", hrs, mins, secs);
    return 0;
}

static int cmd_meminfo(int argc, char **argv) {
    UNUSED(argc); UNUSED(argv);
    size_t free_mb  = mm_free_pages()  * 4 / 1024;
    size_t total_mb = mm_total_pages() * 4 / 1024;
    size_t used_mb  = total_mb - free_mb;
    printk("\r\nBellek Bilgisi:\r\n");
    printk("  Toplam: %5lu MB\r\n", total_mb);
    printk("  Kullan: %5lu MB\r\n", used_mb);
    printk("  Serbest:%5lu MB\r\n", free_mb);
    printk("\r\n");
    return 0;
}

static int cmd_ps(int argc, char **argv) {
    UNUSED(argc); UNUSED(argv);
    static const char *state_names[] = {
        "RUNNING", "READY", "SLEEPING", "BLOCKED", "ZOMBIE"
    };
    printk("\r\n%-5s %-12s %-10s %s\r\n", "PID", "İSİM", "DURUM", "CPU(ms)");
    printk("%-5s %-12s %-10s %s\r\n", "---", "----", "-----", "-------");

    struct task *ct = current_task();
    UNUSED(ct);

    /* TODO: Görev listesini dışarıya aç - şimdilik mevcut görevi göster */
    printk("  Görev listesi: Phase 2'de tam implementasyon\r\n");
    UNUSED(state_names);
    printk("\r\n");
    return 0;
}

static int cmd_clear(int argc, char **argv) {
    UNUSED(argc); UNUSED(argv);
    /* VT100 ekran temizle */
    uart_puts("\033[2J\033[H");
    return 0;
}

static int cmd_reboot(int argc, char **argv) {
    UNUSED(argc); UNUSED(argv);
    printk("Yeniden başlatılıyor...\r\n");
    /* ARM sistem sıfırlama: PSCI komutunu çağır */
    /* PSCI SYSTEM_RESET = 0x84000009 */
    asm volatile(
        "mov x0, #0x84000000\n"
        "movk x0, #0x9\n"
        "hvc #0\n"
    );
    /* Geri dönerse sonsuz döngü */
    for (;;) asm volatile("wfi");
    return 0;
}

static int cmd_ls(int argc, char **argv) {
    const char *path = (argc > 1) ? argv[1] : "/";
    fs_ls(path);
    return 0;
}

static int cmd_cat(int argc, char **argv) {
    if (argc < 2) { printk("Kullanım: cat <dosya>\r\n"); return -1; }
    char buf[1024];
    size_t n = 0;
    int ret = fs_read_file(argv[1], buf, sizeof(buf) - 1, &n);
    if (ret < 0) { printk("cat: '%s' açılamadı (%d)\r\n", argv[1], ret); return -1; }
    buf[n] = '\0';
    uart_puts(buf);
    if (n > 0 && buf[n-1] != '\n') uart_puts("\r\n");
    return 0;
}

static int cmd_write(int argc, char **argv) {
    if (argc < 3) { printk("Kullanım: write <dosya> <metin>\r\n"); return -1; }
    /* argv[2..] birleştir */
    char content[256]; int pos = 0;
    for (int i = 2; i < argc; i++) {
        if (i > 2 && pos < 254) content[pos++] = ' ';
        for (int j = 0; argv[i][j] && pos < 254; j++)
            content[pos++] = argv[i][j];
    }
    content[pos++] = '\n'; content[pos] = '\0';
    int ret = fs_create(argv[1], content, (size_t)pos);
    if (ret < 0) { printk("write: hata %d\r\n", ret); return -1; }
    printk("Yazıldı: %s (%d byte)\r\n", argv[1], pos);
    return 0;
}

static int cmd_mkdir(int argc, char **argv) {
    if (argc < 2) { printk("Kullanım: mkdir <dizin>\r\n"); return -1; }
    int ret = fs_mkdir(argv[1]);
    if (ret < 0) printk("mkdir: '%s' oluşturulamadı (%d)\r\n", argv[1], ret);
    return ret;
}

static int cmd_rm(int argc, char **argv) {
    if (argc < 2) { printk("Kullanım: rm <dosya>\r\n"); return -1; }
    int ret = fs_unlink(argv[1]);
    if (ret < 0) printk("rm: '%s' silinemedi (%d)\r\n", argv[1], ret);
    return ret;
}

static int cmd_version(int argc, char **argv) {
    UNUSED(argc); UNUSED(argv);
    printk("\r\n");
    printk("PhoneOS v0.1.0-alpha\r\n");
    printk("Mimarı: ARM64 (AArch64)\r\n");
    printk("SoC:    HiSilicon Kirin 620\r\n");
    printk("Hedef:  Huawei ALE-21 (P8 Lite)\r\n");
    printk("Derleme tarihi: %s %s\r\n", __DATE__, __TIME__);
    printk("\r\n");
    return 0;
}

static int cmd_cpuinfo(int argc, char **argv) {
    UNUSED(argc); UNUSED(argv);

    /* MIDR_EL1: Main ID Register */
    unsigned long midr;
    asm volatile("mrs %0, midr_el1" : "=r"(midr));

    unsigned int implementer = (midr >> 24) & 0xFF;
    unsigned int partnum     = (midr >> 4)  & 0xFFF;
    unsigned int variant     = (midr >> 20) & 0xF;
    unsigned int revision    =  midr        & 0xF;

    printk("\r\nCPU Bilgisi:\r\n");
    printk("  Mimarı:       ARMv8-A (AArch64)\r\n");
    printk("  Model:        ARM Cortex-A53\r\n");
    printk("  Çekirdek:     8x @ 1.2 GHz\r\n");
    printk("  MIDR:         0x%016lx\r\n", midr);
    printk("  Implementer:  0x%02x (%s)\r\n", implementer,
           implementer == 0x41 ? "ARM Ltd." : "Bilinmiyor");
    printk("  Part number:  0x%03x (%s)\r\n", partnum,
           partnum == 0xD03 ? "Cortex-A53" : "Bilinmiyor");
    printk("  Variant/Rev:  r%up%u\r\n", variant, revision);

    /* Çekirdek sayısı */
    unsigned long mpidr;
    asm volatile("mrs %0, mpidr_el1" : "=r"(mpidr));
    printk("  MPIDR:        0x%016lx\r\n", mpidr);
    printk("  CPU ID:       %lu (Cluster %lu)\r\n",
           mpidr & 0xFF, (mpidr >> 8) & 0xFF);
    printk("\r\n");
    return 0;
}

/* ============================================================
 * Komut satırı ayrıştırma
 * ============================================================ */
static int parse_args(char *line, char **argv, int max_args) {
    int argc = 0;
    char *p = line;

    while (*p && argc < max_args) {
        /* Boşlukları atla */
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;

        /* Token başlangıcı */
        argv[argc++] = p;

        /* Token sonunu bul */
        while (*p && *p != ' ' && *p != '\t') p++;
        if (*p) *p++ = '\0';
    }

    return argc;
}

/* ============================================================
 * Komut çalıştır
 * ============================================================ */
static int execute(char *line) {
    char *argv[SHELL_MAX_ARGS];
    int   argc;

    /* Boş satır */
    if (!line || !*line) return 0;

    argc = parse_args(line, argv, SHELL_MAX_ARGS);
    if (argc == 0) return 0;

    /* Komut tablosunda ara */
    for (int i = 0; commands[i].name; i++) {
        if (strcmp(argv[0], commands[i].name) == 0) {
            return commands[i].fn(argc, argv);
        }
    }

    printk("Komut bulunamadı: %s  ('help' yazın)\r\n", argv[0]);
    return -1;
}

/* ============================================================
 * shell_main: Shell ana döngüsü
 * ============================================================ */
void shell_main(void) {
    char  buf[SHELL_MAX_CMD];
    int   pos;
    char  c;

    printk("\r\nPhoneOS Shell - 'help' yazarak komutları görün\r\n\r\n");

    for (;;) {
        /* Prompt göster */
        uart_puts(SHELL_PROMPT);

        pos = 0;
        buf[0] = '\0';

        /* Satır oku */
        while (1) {
            c = uart_getc();

            if (c == '\r' || c == '\n') {
                uart_puts("\r\n");
                buf[pos] = '\0';
                break;
            } else if (c == 0x7F || c == '\b') {
                /* Backspace */
                if (pos > 0) {
                    pos--;
                    uart_puts("\b \b");
                }
            } else if (c >= 0x20 && pos < SHELL_MAX_CMD - 1) {
                /* Normal karakter */
                buf[pos++] = c;
                uart_putc(c);  /* Eko */
            }
        }

        /* Komutu çalıştır */
        execute(buf);
    }
}
