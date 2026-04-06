# ============================================================
#  PhoneOS - Huawei ALE-21 (Kirin 620 / ARMv8-A)
#  Top-level Makefile
# ============================================================

ARCH        := arm64
CROSS_COMPILE := aarch64-linux-gnu-

CC          := $(CROSS_COMPILE)gcc
AS          := $(CROSS_COMPILE)as
LD          := $(CROSS_COMPILE)ld
OBJCOPY     := $(CROSS_COMPILE)objcopy
OBJDUMP     := $(CROSS_COMPILE)objdump
AR          := $(CROSS_COMPILE)ar
NM          := $(CROSS_COMPILE)nm
SIZE        := $(CROSS_COMPILE)size

# Output directories
BUILD_DIR   := build
OUT_DIR     := out

# Compiler flags
CFLAGS      := -march=armv8-a         \
               -mtune=cortex-a53      \
               -mstrict-align         \
               -ffreestanding         \
               -fno-builtin           \
               -fno-stack-protector   \
               -fno-pie               \
               -fno-pic               \
               -nostdlib              \
               -nostdinc              \
               -O2                    \
               -Wall                  \
               -Wextra                \
               -std=gnu11

ASFLAGS     := -march=armv8-a

INCLUDES    := -I$(PWD)/kernel/include  \
               -I$(PWD)/drivers         \
               -I$(PWD)/bootloader/include

LDFLAGS     := -nostdlib \
               -static   \
               --no-dynamic-linker

# Kernel load address on Kirin 620
KERNEL_LOAD_ADDR := 0x80080000

export ARCH CROSS_COMPILE CC AS LD OBJCOPY OBJDUMP AR NM
export CFLAGS ASFLAGS INCLUDES LDFLAGS
export BUILD_DIR OUT_DIR KERNEL_LOAD_ADDR

# ============================================================
.PHONY: all clean bootloader kernel drivers userspace image flash help

all: kernel image
	@echo ""
	@echo "  Build complete!"
	@echo "  Output: $(OUT_DIR)/boot.img"
	@echo ""

bootloader:
	@echo "[*] Building bootloader..."
	@$(MAKE) -C bootloader

kernel:
	@echo "[*] Building kernel..."
	@$(MAKE) -C kernel

drivers:
	@echo "[*] Building drivers..."
	@$(MAKE) -C drivers

userspace:
	@echo "[*] Building userspace..."
	@$(MAKE) -C userspace

image: kernel
	@echo "[*] Creating boot image..."
	@mkdir -p $(OUT_DIR)
	@python3 tools/mkbootimg/mkbootimg.py \
		--kernel $(OUT_DIR)/kernel.img    \
		--output $(OUT_DIR)/boot.img      \
		--base 0x07478000                 \
		--kernel_offset 0x00008000        \
		--ramdisk_offset 0x07b88000       \
		--tags_offset 0x02988000          \
		--pagesize 2048                   \
		--cmdline "hisi_dma_print=0 vmalloc=384M maxcpus=8 coherent_pool=512K no_irq_affinity androidboot.hardware=hi6210sft"
	@echo "[*] boot.img ready: $(OUT_DIR)/boot.img"

qemu: kernel image
	@echo "[*] QEMU ile test ediliyor..."
	qemu-system-aarch64 \
		-M virt \
		-cpu cortex-a53 \
		-m 512M \
		-kernel $(OUT_DIR)/kernel_qemu.img \
		-serial stdio \
		-display none \
		-no-reboot

kernel_qemu:
	@echo "[*] QEMU icin kernel derleniyor (UART=0x09000000)..."
	@$(MAKE) -C kernel EXTRA_CFLAGS="-DUART_BASE=0x09000000UL"
	@cp $(OUT_DIR)/kernel.img $(OUT_DIR)/kernel_qemu.img

flash:
	@echo "[*] Flashing via fastboot..."
	@echo "[!] Make sure phone is in fastboot mode (Vol Down + Power)"
	@fastboot flash boot $(OUT_DIR)/boot.img
	@fastboot reboot

clean:
	@rm -rf $(BUILD_DIR) $(OUT_DIR)
	@$(MAKE) -C bootloader clean
	@$(MAKE) -C kernel clean
	@echo "[*] Clean complete"

help:
	@echo "PhoneOS Build System"
	@echo "===================="
	@echo "  make          - Build everything"
	@echo "  make kernel   - Build kernel only"
	@echo "  make image    - Create boot.img"
	@echo "  make flash    - Flash to device via fastboot"
	@echo "  make clean    - Clean build artifacts"
	@echo ""
	@echo "Toolchain: $(CROSS_COMPILE)"
	@echo "Target:    ARMv8-A (Cortex-A53)"
