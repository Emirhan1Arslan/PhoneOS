/*
 * PhoneOS - Kernel Linker Script
 * AArch64 - Kirin 620
 *
 * Fiziksel yükleme adresi: 0x07480000
 * Kirin 620 (hi6210sft): base=0x07478000 + kernel_offset=0x00008000
 */

OUTPUT_FORMAT("elf64-littleaarch64")
OUTPUT_ARCH(aarch64)
ENTRY(_start)

KERNEL_PHYS_BASE = 0x07480000;

SECTIONS
{
    /* ============================================================
     * .text.boot: İlk çalışan kod (_start)
     * Fiziksel adresin tam başında olmalı
     * ============================================================ */
    . = KERNEL_PHYS_BASE;

    __kernel_start = .;

    .text.boot : {
        KEEP(*(.text.boot))
    }

    /* Exception vector table - 0x800 hizalamalı */
    . = ALIGN(0x800);
    .text.vectors : {
        KEEP(*(.text.vectors))
    }

    /* ============================================================
     * .text: Kernel kodu
     * ============================================================ */
    . = ALIGN(4096);
    __text_start = .;

    .text : {
        *(.text)
        *(.text.*)
    }

    . = ALIGN(4096);
    __text_end = .;

    /* ============================================================
     * .rodata: Salt okunur veri (string sabitleri, tablolar)
     * ============================================================ */
    . = ALIGN(4096);
    __rodata_start = .;

    .rodata : {
        *(.rodata)
        *(.rodata.*)
    }

    . = ALIGN(4096);
    __rodata_end = .;

    /* ============================================================
     * .data: Başlatılmış veri
     * ============================================================ */
    . = ALIGN(4096);
    __data_start = .;

    .data : {
        *(.data)
        *(.data.*)
    }

    . = ALIGN(4096);
    __data_end = .;

    /* ============================================================
     * .bss: Başlatılmamış veri (entry.S tarafından sıfırlanır)
     * ============================================================ */
    . = ALIGN(4096);
    __bss_start = .;

    .bss : {
        *(.bss)
        *(.bss.*)
        *(COMMON)
    }

    /* Boot yığını */
    .bss.stack : {
        *(.bss.stack)
    }

    . = ALIGN(4096);
    __bss_end = .;

    __kernel_end = .;

    /* ============================================================
     * Boyut bilgileri (printk için)
     * ============================================================ */
    kernel_size = __kernel_end - __kernel_start;

    /* ============================================================
     * Atılan bölümler
     * ============================================================ */
    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
        *(.gnu*)
    }
}
