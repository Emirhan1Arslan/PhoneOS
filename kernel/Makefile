# PhoneOS - Kernel Makefile

KERNEL_SRCS_C := \
	src/main.c              \
	src/printk.c            \
	src/syscall.c           \
	src/fs.c                \
	mm/mm.c                 \
	sched/sched.c           \
	arch/arm64/mmu.c        \
	../../drivers/uart/uart.c       \
	../../drivers/gic/gic.c        \
	../../drivers/timer/timer.c    \
	../../drivers/storage/emmc.c   \
	../../drivers/display/fb.c     \
	../../userspace/init/init.c    \
	../../userspace/shell/shell.c

KERNEL_SRCS_S := \
	arch/arm64/entry.S  \
	arch/arm64/switch.S

TOPDIR    := $(abspath $(CURDIR)/..)
BUILD_DIR := $(TOPDIR)/build
OUT_DIR   := $(TOPDIR)/out

KERNEL_OBJS_C := $(patsubst %.c, $(BUILD_DIR)/kernel/%.o, $(KERNEL_SRCS_C))
KERNEL_OBJS_S := $(patsubst %.S, $(BUILD_DIR)/kernel/%.o, $(KERNEL_SRCS_S))
KERNEL_OBJS   := $(KERNEL_OBJS_S) $(KERNEL_OBJS_C)

KERNEL_ELF    := $(OUT_DIR)/kernel.elf
KERNEL_IMG    := $(OUT_DIR)/kernel.img
KERNEL_MAP    := $(OUT_DIR)/kernel.map

KERNEL_INCLUDES := \
	-I$(TOPDIR)/kernel/include    \
	-I$(TOPDIR)/kernel/arch/arm64 \
	-I$(TOPDIR)/drivers/uart      \
	-I$(TOPDIR)/drivers/gic       \
	-I$(TOPDIR)/drivers/timer     \
	-I$(TOPDIR)/drivers/storage   \
	-I$(TOPDIR)/drivers/display

.PHONY: all clean

all: $(KERNEL_IMG)
	@echo "[KERNEL] Derleme tamamlandi: $(KERNEL_IMG)"

# Assembly derle
$(BUILD_DIR)/kernel/%.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(EXTRA_CFLAGS) $(KERNEL_INCLUDES) -D__ASSEMBLY__ -c $< -o $@

# C derle (kernel/ altindaki)
$(BUILD_DIR)/kernel/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(EXTRA_CFLAGS) $(KERNEL_INCLUDES) -c $< -o $@

# C derle (drivers/ altindaki)
$(BUILD_DIR)/kernel/../../drivers/%.o: $(TOPDIR)/drivers/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(EXTRA_CFLAGS) $(KERNEL_INCLUDES) -c $< -o $@

# C derle (userspace/ altindaki)
$(BUILD_DIR)/kernel/../../userspace/%.o: $(TOPDIR)/userspace/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(EXTRA_CFLAGS) $(KERNEL_INCLUDES) -c $< -o $@

# ELF bagla
$(KERNEL_ELF): $(KERNEL_OBJS) kernel.ld
	@mkdir -p $(OUT_DIR)
	$(LD) $(LDFLAGS) -T kernel.ld -Map=$(KERNEL_MAP) -o $@ $(KERNEL_OBJS)
	@echo "[LD] Kernel ELF: $@"

# Ham binary
$(KERNEL_IMG): $(KERNEL_ELF)
	$(OBJCOPY) -O binary $< $@
	@echo "[OBJCOPY] Kernel binary: $@"

clean:
	@rm -rf $(BUILD_DIR)/kernel
	@rm -f $(KERNEL_ELF) $(KERNEL_IMG) $(KERNEL_MAP)
