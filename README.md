# PhoneOS

An experimental operating system written from scratch for the **Huawei P8 Lite** (HiSilicon Kirin 620, 8x ARM Cortex-A53, ARMv8-A). Kernel, memory manager, scheduler, drivers and a shell, with no Linux and no Android underneath.

**Status:** it runs in the QEMU emulator. On the real phone the bootloader is unlocked and the kernel flashes, but the phone does not get past the Huawei logo yet. See [Status](#status).

## Features

- **AArch64 entry:** EL2 → EL1 transition, exception vector table, context switching in assembly
- **MMU:** 4 KB granule, two-level page tables
- **Physical memory manager:** buddy allocator
- **Scheduler:** preemptive, priority-based round robin
- **System calls:** SVC-based syscall interface
- **Drivers:** UART, GIC-400 interrupt controller, ARM Generic Timer, eMMC, framebuffer
- **File system:** minimal in-memory file system
- **Userspace:** init process (PID 1) and an interactive shell

## Layout

```
kernel/
  arch/arm64/   entry.S, switch.S, mmu.c
  src/          main.c, printk.c, syscall.c, fs.c
  mm/           physical memory manager
  sched/        scheduler
  kernel.ld     linker script (Kirin 620 addresses)
drivers/        uart, gic, timer, storage (eMMC), display (framebuffer)
userspace/      init, shell
tools/mkbootimg Android boot.img builder
scripts/        toolchain setup and flashing
docs/           hardware notes and build guide
```

## Build and run

```bash
sudo apt install gcc-aarch64-linux-gnu binutils-aarch64-linux-gnu make python3

make kernel_qemu   # build with the QEMU UART address
make qemu          # run in QEMU

make               # kernel + boot.img for the phone
```

Flash to the phone (fastboot mode: Volume Down + Power):

```bash
fastboot flash boot out/boot.img
fastboot reboot
```

## Getting onto the hardware

Running my own kernel on this phone took a long chain of fixes:

1. **Bootloader lock:** Huawei no longer issues unlock codes. I opened the back cover, found the correct test point on the board (the first one I tried only rebooted the phone) and used it to put the Kirin 620 into download mode.
2. **Windows drivers:** the Huawei USB COM 1.0 driver is unsigned. Getting it installed on Windows 11 meant disabling driver signature enforcement and Memory Integrity (HVCI). After that, PotatoNV read the unlock key and `fastboot oem unlock` worked.
3. **Fastboot over USB:** fixed with the WinUSB driver (Zadig), USB registry fixes and passing the device to WSL with `usbipd`.
4. **Boot image format:** the Kirin 620 bootloader rejected the first `boot.img`. I rebuilt it with the hi6210sft base, offsets and command line taken from the board configuration.
5. **Kernel load address:** the linker script address did not match the boot image header; fixed `KERNEL_PHYS_BASE` to `0x07480000`.

## Status

- [x] Bootloader unlocked (test point + PotatoNV)
- [x] Fastboot access
- [x] `boot.img` format accepted by the Kirin 620 bootloader
- [x] Kernel flashes to the device
- [x] Runs in QEMU
- [ ] Boot on the device past the Huawei logo
- [ ] UART serial output on the device for debugging
- [ ] MMU address map fix for the `0x07480000` region
- [ ] Framebuffer output on the real screen

## License

For education and research.
