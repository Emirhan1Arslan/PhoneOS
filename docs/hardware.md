# Huawei ALE-21 (P8 Lite) Hardware Reference

## SoC: HiSilicon Kirin 620 (HI6210SFT)

### CPU
- Architecture: ARMv8-A (64-bit)
- Cores: 8x ARM Cortex-A53 @ 1.2 GHz
- Cache: 512KB L2 (per cluster)
- 2 clusters of 4 cores each

### Memory Map (Kirin 620)
- BootROM:   0x00000000 - 0x0000FFFF (64KB)
- SRAM:      0xE0000000 - 0xE001FFFF (128KB)
- DDR RAM:   0x00000000 (after MMU remap, physical: 0x20000000)
- Peripherals Base: 0xF8000000

### UART (Console Debug)
- UART6 Base: 0xFDF02000 (typical HiSilicon)
- Baud: 115200
- Clock: 19.2 MHz

### eMMC
- Interface: DWMMC (DesignWare Mobile Storage)
- Base: 0xFC183000

### Display
- DSI Controller
- Resolution: 720x1280
- Color depth: 32bpp (ARGB)
- Framebuffer base: allocated in DDR

### Timer
- ARM Generic Timer (system timer)
- HiSilicon SP804 compatible timers

### Interrupt Controller
- ARM GICv2 (Generic Interrupt Controller)
- GIC Distributor: 0xF6801000
- GIC CPU Interface: 0xF6802000

### GPIO
- Multiple GPIO controllers
- Base varies by bank

### Boot Process
1. BootROM runs from internal ROM
2. Loads bootloader from eMMC boot partition
3. Bootloader initializes DRAM, loads boot.img
4. boot.img = kernel + ramdisk + dtb
5. Kernel starts at load address

### Load Address
- Kernel load: 0x00008000 (physical, 32-bit mode)
- Kernel load: 0x00080000 (physical, 64-bit AArch64)
- Entry point: kernel start address

### Boot Image Format (Android)
- Magic: "ANDROID!"
- Kernel offset: 0x00008000
- Ramdisk offset: 0x01000000
- Tags offset: 0x00000100
- Page size: 2048 bytes
