/*
 * PhoneOS - eMMC / DWMMC Driver Header
 * Kirin 620 - DesignWare Mobile Storage Host Controller
 */

#ifndef _EMMC_H
#define _EMMC_H

#include "../../kernel/include/types.h"

/*
 * Kirin 620 DWMMC base adresi
 * eMMC (boot/system): 0xFC183000
 * SD card:            0xFC180000
 */
#define DWMMC_EMMC_BASE     0xFC183000UL
#define DWMMC_SD_BASE       0xFC180000UL

/* ============================================================
 * DWMMC Register Offsets
 * ============================================================ */
#define DWMMC_CTRL          0x000   /* Control */
#define DWMMC_PWREN         0x004   /* Power Enable */
#define DWMMC_CLKDIV        0x008   /* Clock Divider */
#define DWMMC_CLKSRC        0x00C   /* Clock Source */
#define DWMMC_CLKENA        0x010   /* Clock Enable */
#define DWMMC_TMOUT         0x014   /* Timeout */
#define DWMMC_CTYPE         0x018   /* Card Type (bus width) */
#define DWMMC_BLKSIZ        0x01C   /* Block Size */
#define DWMMC_BYTCNT        0x020   /* Byte Count */
#define DWMMC_INTMASK       0x024   /* Interrupt Mask */
#define DWMMC_CMDARG        0x028   /* Command Argument */
#define DWMMC_CMD           0x02C   /* Command */
#define DWMMC_RESP0         0x030   /* Response 0 */
#define DWMMC_RESP1         0x034   /* Response 1 */
#define DWMMC_RESP2         0x038   /* Response 2 */
#define DWMMC_RESP3         0x03C   /* Response 3 */
#define DWMMC_MINTSTS       0x040   /* Masked Interrupt Status */
#define DWMMC_RINTSTS       0x044   /* Raw Interrupt Status */
#define DWMMC_STATUS        0x048   /* Status */
#define DWMMC_FIFOTH        0x04C   /* FIFO Threshold */
#define DWMMC_CDETECT       0x050   /* Card Detect */
#define DWMMC_WRTPRT        0x054   /* Write Protect */
#define DWMMC_TCBCNT        0x05C   /* Transferred CIU Card Byte Count */
#define DWMMC_TBBCNT        0x060   /* Transferred Host/DMA to/from BIU-FIFO Byte Count */
#define DWMMC_DEBNCE        0x064   /* Debounce Count */
#define DWMMC_USRID         0x068   /* User ID */
#define DWMMC_VERID         0x06C   /* Version ID */
#define DWMMC_HCON          0x070   /* Hardware Configuration */
#define DWMMC_BMOD          0x080   /* Bus Mode (IDMAC) */
#define DWMMC_DBADDR        0x088   /* Descriptor List Base Address */
#define DWMMC_IDSTS         0x08C   /* Internal DMAC Status */
#define DWMMC_IDINTEN       0x090   /* Internal DMAC Interrupt Enable */
#define DWMMC_DATA          0x200   /* Data FIFO */

/* CTRL register bitleri */
#define CTRL_RESET          (1 << 0)
#define CTRL_FIFO_RESET     (1 << 1)
#define CTRL_DMA_RESET      (1 << 2)
#define CTRL_INT_ENABLE     (1 << 4)
#define CTRL_DMA_ENABLE     (1 << 5)
#define CTRL_SEND_AUTO_STOP (1 << 29)

/* CMD register bitleri */
#define CMD_INDEX(x)        ((x) & 0x3F)
#define CMD_RESP_EXP        (1 << 6)    /* Yanıt bekleniyor */
#define CMD_RESP_LONG       (1 << 7)    /* 136-bit yanıt */
#define CMD_CHECK_CRC       (1 << 8)
#define CMD_DATA_EXP        (1 << 9)    /* Veri transferi var */
#define CMD_WRITE           (1 << 10)   /* 1=yazma, 0=okuma */
#define CMD_BLOCK_MODE      (1 << 11)
#define CMD_AUTO_STOP       (1 << 12)
#define CMD_UPDATE_CLK      (1 << 21)
#define CMD_SEND_INIT       (1 << 15)
#define CMD_START           (1 << 31)   /* Komutu başlat */

/* Interrupt bitleri */
#define INT_CD              (1 << 0)    /* Card Detect */
#define INT_RE              (1 << 1)    /* Response Error */
#define INT_CMD             (1 << 2)    /* Command Done */
#define INT_DTO             (1 << 3)    /* Data Transfer Over */
#define INT_TXDR            (1 << 4)    /* Transmit FIFO Data Request */
#define INT_RXDR            (1 << 5)    /* Receive FIFO Data Request */
#define INT_RCRC            (1 << 6)    /* Response CRC Error */
#define INT_DCRC            (1 << 7)    /* Data CRC Error */
#define INT_RTO             (1 << 8)    /* Response Timeout */
#define INT_DRTO            (1 << 9)    /* Data Read Timeout */
#define INT_HTO             (1 << 10)   /* Data Starvation Timeout */
#define INT_FRUN            (1 << 11)   /* FIFO Underrun/Overrun */
#define INT_HLE             (1 << 12)   /* Hardware Lock Write Error */
#define INT_SBE             (1 << 13)   /* Start Bit Error */
#define INT_ACD             (1 << 14)   /* Auto Command Done */
#define INT_EBE             (1 << 15)   /* End Bit Error */
#define INT_ERROR_MASK      (INT_RE | INT_RCRC | INT_DCRC | INT_RTO | INT_DRTO | INT_FRUN | INT_HLE | INT_SBE | INT_EBE)

/* STATUS register */
#define STATUS_FIFO_EMPTY   (1 << 2)
#define STATUS_FIFO_FULL    (1 << 3)
#define STATUS_CMD_FSM(s)   (((s) >> 4) & 0xF)
#define STATUS_DATA_BUSY    (1 << 9)
#define STATUS_MC_BUSY      (1 << 10)

/* MMC/SD komutları */
#define MMC_CMD0_RESET          0
#define MMC_CMD1_SEND_OP_COND   1
#define MMC_CMD2_ALL_SEND_CID   2
#define MMC_CMD3_SET_REL_ADDR   3
#define MMC_CMD7_SELECT_CARD    7
#define MMC_CMD8_SEND_EXT_CSD   8
#define MMC_CMD9_SEND_CSD       9
#define MMC_CMD13_SEND_STATUS   13
#define MMC_CMD16_SET_BLOCKLEN  16
#define MMC_CMD17_READ_SINGLE   17
#define MMC_CMD18_READ_MULTI    18
#define MMC_CMD24_WRITE_SINGLE  24
#define MMC_CMD25_WRITE_MULTI   25
#define MMC_CMD55_APP_CMD       55

/* Blok boyutu */
#define MMC_BLOCK_SIZE      512

/* ============================================================
 * API
 * ============================================================ */
int  emmc_init(void);
int  emmc_read_blocks(uint32_t lba, uint32_t count, void *buf);
int  emmc_write_blocks(uint32_t lba, uint32_t count, const void *buf);
uint64_t emmc_capacity_bytes(void);

#endif /* _EMMC_H */
