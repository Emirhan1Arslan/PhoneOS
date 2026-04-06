/*
 * PhoneOS - eMMC Driver
 * DesignWare Mobile Storage Host Controller (DWMMC)
 * Kirin 620 / Huawei ALE-21
 */

#include "emmc.h"
#include "../../kernel/include/kernel.h"
#include "../../kernel/include/printk.h"
#include "../../kernel/include/timer.h"
#include "../../kernel/include/sched.h"

/* ============================================================
 * Register erişimi
 * ============================================================ */
static unsigned long emmc_base = DWMMC_EMMC_BASE;

static inline uint32_t mmc_read(uint32_t off) {
    return mmio_read32(emmc_base + off);
}

static inline void mmc_write(uint32_t off, uint32_t val) {
    mmio_write32(emmc_base + off, val);
}

/* ============================================================
 * eMMC kart durumu
 * ============================================================ */
static struct {
    uint32_t rca;           /* Relative Card Address */
    uint64_t sectors;       /* Toplam sektör sayısı */
    uint32_t sector_size;   /* Sektör boyutu (512) */
    bool     initialized;
} emmc_dev;

/* ============================================================
 * Yardımcı: Interrupt bekle
 * ============================================================ */
static int wait_interrupt(uint32_t mask, uint32_t timeout_ms) {
    uint32_t start = (uint32_t)(jiffies);
    while (1) {
        uint32_t ints = mmc_read(DWMMC_RINTSTS);
        if (ints & INT_ERROR_MASK) {
            mmc_write(DWMMC_RINTSTS, ints); /* Temizle */
            return -1;
        }
        if (ints & mask) {
            mmc_write(DWMMC_RINTSTS, mask); /* Temizle */
            return 0;
        }
        if ((uint32_t)(jiffies) - start > timeout_ms)
            return -2; /* Timeout */
    }
}

/* ============================================================
 * Komut gönder
 * ============================================================ */
static int send_cmd(uint32_t cmd_idx, uint32_t arg, uint32_t cmd_flags,
                    uint32_t *resp) {
    /* Önceki interrupt'ları temizle */
    mmc_write(DWMMC_RINTSTS, 0xFFFFFFFF);

    /* Argüman */
    mmc_write(DWMMC_CMDARG, arg);

    /* Komutu başlat */
    mmc_write(DWMMC_CMD, CMD_INDEX(cmd_idx) | cmd_flags | CMD_START);

    /* Komut tamamlanmasını bekle */
    if (wait_interrupt(INT_CMD, 500) < 0) {
        printk("[eMMC] CMD%u timeout/hata\r\n", cmd_idx);
        return -1;
    }

    /* Yanıt oku */
    if (resp) {
        resp[0] = mmc_read(DWMMC_RESP0);
        if (cmd_flags & CMD_RESP_LONG) {
            resp[1] = mmc_read(DWMMC_RESP1);
            resp[2] = mmc_read(DWMMC_RESP2);
            resp[3] = mmc_read(DWMMC_RESP3);
        }
    }
    return 0;
}

/* ============================================================
 * Saat güncellemesi
 * ============================================================ */
static void update_clock(void) {
    mmc_write(DWMMC_CMD, CMD_UPDATE_CLK | CMD_START);
    /* Tamamlanmasını bekle */
    uint32_t retry = 10000;
    while ((mmc_read(DWMMC_CMD) & CMD_START) && retry--);
}

/* ============================================================
 * emmc_init: eMMC kartı başlat
 * MMC sıfırlama -> OP_COND -> CID -> RCA -> CSD -> SEL -> EXT_CSD
 * ============================================================ */
int emmc_init(void) {
    uint32_t resp[4];
    int ret;

    printk("[eMMC] Başlatılıyor...\r\n");

    emmc_dev.initialized = false;
    emmc_dev.sector_size = MMC_BLOCK_SIZE;

    /* DWMMC sıfırla */
    mmc_write(DWMMC_CTRL, CTRL_RESET | CTRL_FIFO_RESET | CTRL_DMA_RESET);
    mdelay(10);

    /* Interrupt'ları devre dışı bırak (polling kullanıyoruz) */
    mmc_write(DWMMC_INTMASK, 0);
    mmc_write(DWMMC_RINTSTS, 0xFFFFFFFF);

    /* Timeout ayarla */
    mmc_write(DWMMC_TMOUT, 0xFFFFFFFF);

    /* Saat: 400 kHz (başlangıç) */
    mmc_write(DWMMC_CLKENA, 0);
    update_clock();
    mmc_write(DWMMC_CLKDIV, 0x7F); /* 400kHz @ ~100MHz */
    mmc_write(DWMMC_CLKENA, 1);
    update_clock();
    mdelay(5);

    /* CMD0: Kartı sıfırla */
    mmc_write(DWMMC_RINTSTS, 0xFFFFFFFF);
    mmc_write(DWMMC_CMDARG, 0);
    mmc_write(DWMMC_CMD, CMD_INDEX(0) | CMD_SEND_INIT | CMD_START);
    mdelay(20);
    mmc_write(DWMMC_RINTSTS, 0xFFFFFFFF);

    /* CMD1: eMMC OP_COND - voltaj pazarlığı */
    uint32_t ocr = 0;
    int retry = 100;
    do {
        ret = send_cmd(MMC_CMD1_SEND_OP_COND,
                       0x40FF8080, /* HCS + 3.3V */
                       CMD_RESP_EXP,
                       resp);
        if (ret < 0) return -1;
        ocr = resp[0];
        mdelay(10);
    } while (!(ocr & (1 << 31)) && --retry); /* Busy biti temizlenene dek bekle */

    if (!retry) {
        printk("[eMMC] OP_COND timeout - kart yok?\r\n");
        return -1;
    }

    /* CMD2: CID oku (kart kimliği) */
    ret = send_cmd(MMC_CMD2_ALL_SEND_CID, 0,
                   CMD_RESP_EXP | CMD_RESP_LONG | CMD_CHECK_CRC, resp);
    if (ret < 0) return -1;
    printk("[eMMC] CID: %08x%08x%08x%08x\r\n",
           resp[3], resp[2], resp[1], resp[0]);

    /* CMD3: RCA ata */
    uint32_t rca = 1 << 16; /* RCA = 1 */
    ret = send_cmd(MMC_CMD3_SET_REL_ADDR, rca,
                   CMD_RESP_EXP | CMD_CHECK_CRC, resp);
    if (ret < 0) return -1;
    emmc_dev.rca = rca;

    /* Saat hızlandır: 25 MHz */
    mmc_write(DWMMC_CLKENA, 0);
    update_clock();
    mmc_write(DWMMC_CLKDIV, 2); /* 25MHz @ 100MHz */
    mmc_write(DWMMC_CLKENA, 1);
    update_clock();

    /* CMD7: Kartı seç */
    ret = send_cmd(MMC_CMD7_SELECT_CARD, rca,
                   CMD_RESP_EXP | CMD_CHECK_CRC, resp);
    if (ret < 0) return -1;

    /* Bus genişliği: 8-bit */
    mmc_write(DWMMC_CTYPE, 1 << 16); /* 8-bit mod */

    /* Blok boyutu: 512 */
    mmc_write(DWMMC_BLKSIZ, MMC_BLOCK_SIZE);

    /* CMD8: EXT_CSD oku (kapasite için) */
    uint8_t ext_csd[512];
    mmc_write(DWMMC_BYTCNT, MMC_BLOCK_SIZE);
    mmc_write(DWMMC_RINTSTS, 0xFFFFFFFF);

    ret = send_cmd(MMC_CMD8_SEND_EXT_CSD, 0,
                   CMD_RESP_EXP | CMD_CHECK_CRC | CMD_DATA_EXP, resp);
    if (ret < 0) {
        printk("[eMMC] EXT_CSD okunamadı\r\n");
        emmc_dev.sectors = 16ULL * 1024 * 1024 * 1024 / 512; /* varsayılan: 16GB */
    } else {
        /* FIFO'dan EXT_CSD oku */
        uint32_t *buf = (uint32_t *)ext_csd;
        if (wait_interrupt(INT_RXDR | INT_DTO, 500) == 0) {
            for (int i = 0; i < MMC_BLOCK_SIZE / 4; i++) {
                buf[i] = mmc_read(DWMMC_DATA);
            }
            wait_interrupt(INT_DTO, 200);
        }
        /* EXT_CSD[212..215] = SEC_COUNT */
        uint32_t sec_count;
        __builtin_memcpy(&sec_count, &ext_csd[212], 4);
        emmc_dev.sectors = sec_count;
    }

    emmc_dev.initialized = true;
    printk("[eMMC] Hazır! Kapasite: %llu MB\r\n",
           emmc_dev.sectors * MMC_BLOCK_SIZE / (1024 * 1024));
    return 0;
}

/* ============================================================
 * emmc_read_blocks: LBA sektörleri oku
 * ============================================================ */
int emmc_read_blocks(uint32_t lba, uint32_t count, void *buf) {
    if (!emmc_dev.initialized) return -1;
    if (count == 0) return 0;

    uint32_t resp[4];
    uint32_t *dst = (uint32_t *)buf;

    mmc_write(DWMMC_BLKSIZ,  MMC_BLOCK_SIZE);
    mmc_write(DWMMC_BYTCNT,  count * MMC_BLOCK_SIZE);
    mmc_write(DWMMC_RINTSTS, 0xFFFFFFFF);

    /* CMD18: Çoklu blok okuma */
    uint32_t cmd_flags = CMD_RESP_EXP | CMD_CHECK_CRC | CMD_DATA_EXP |
                         CMD_BLOCK_MODE | CMD_AUTO_STOP;
    if (send_cmd(MMC_CMD18_READ_MULTI, lba, cmd_flags, resp) < 0)
        return -1;

    /* FIFO'dan oku */
    uint32_t total_words = count * MMC_BLOCK_SIZE / 4;
    for (uint32_t i = 0; i < total_words; i++) {
        /* FIFO dolu olana dek bekle */
        while (mmc_read(DWMMC_STATUS) & STATUS_FIFO_EMPTY) {
            if (mmc_read(DWMMC_RINTSTS) & INT_ERROR_MASK) return -1;
        }
        dst[i] = mmc_read(DWMMC_DATA);
    }

    wait_interrupt(INT_DTO, 500);
    wait_interrupt(INT_ACD, 500); /* Auto CMD12 tamamlandı */
    return 0;
}

/* ============================================================
 * emmc_write_blocks: LBA sektörlere yaz
 * ============================================================ */
int emmc_write_blocks(uint32_t lba, uint32_t count, const void *buf) {
    if (!emmc_dev.initialized) return -1;
    if (count == 0) return 0;

    uint32_t resp[4];
    const uint32_t *src = (const uint32_t *)buf;

    mmc_write(DWMMC_BLKSIZ,  MMC_BLOCK_SIZE);
    mmc_write(DWMMC_BYTCNT,  count * MMC_BLOCK_SIZE);
    mmc_write(DWMMC_RINTSTS, 0xFFFFFFFF);

    /* CMD25: Çoklu blok yazma */
    uint32_t cmd_flags = CMD_RESP_EXP | CMD_CHECK_CRC | CMD_DATA_EXP |
                         CMD_WRITE | CMD_BLOCK_MODE | CMD_AUTO_STOP;
    if (send_cmd(MMC_CMD25_WRITE_MULTI, lba, cmd_flags, resp) < 0)
        return -1;

    /* FIFO'ya yaz */
    uint32_t total_words = count * MMC_BLOCK_SIZE / 4;
    for (uint32_t i = 0; i < total_words; i++) {
        while (mmc_read(DWMMC_STATUS) & STATUS_FIFO_FULL) {
            if (mmc_read(DWMMC_RINTSTS) & INT_ERROR_MASK) return -1;
        }
        mmc_write(DWMMC_DATA, src[i]);
    }

    wait_interrupt(INT_DTO, 1000);
    wait_interrupt(INT_ACD, 500);
    return 0;
}

uint64_t emmc_capacity_bytes(void) {
    return emmc_dev.sectors * MMC_BLOCK_SIZE;
}
