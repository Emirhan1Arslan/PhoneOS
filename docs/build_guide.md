# PhoneOS - Derleme ve Flash Kılavuzu

## Gereksinimler

### Geliştirme Ortamı
- Linux (Ubuntu 20.04+ önerilir) veya WSL2
- `aarch64-linux-gnu-gcc` cross-compiler
- `python3` (boot image oluşturmak için)
- `fastboot` + `adb` (flash için)

### Kurulum (Ubuntu/WSL2)
```bash
sudo apt update
sudo apt install gcc-aarch64-linux-gnu binutils-aarch64-linux-gnu make python3 fastboot adb
```
veya:
```bash
bash scripts/setup_toolchain.sh
```

## Derleme

```bash
# Tüm sistemi derle
make

# Sadece kernel
make kernel

# Boot image oluştur
make image

# Temizle
make clean
```

## Flash

### 1. Bootloader Kilidini Aç (bir kez yapılır)
```bash
# Telefonun ayarlarından OEM kilidini aç:
# Ayarlar -> Telefon Hakkında -> Derleme No'ya 7 kez dokun
# Geliştirici seçenekleri -> OEM kilidini aç

# Fastboot modu: Vol Down + Power basılı tut
adb reboot bootloader

# Kilidi aç (TÜM VERİLERİ SİLER!)
fastboot oem unlock
```

### 2. Kernel Flash
```bash
# Fastboot modundayken:
fastboot flash boot out/boot.img
fastboot reboot
```
veya:
```bash
bash scripts/flash.sh
```

## Debug (UART)

Telefonda UART6 pinleri genellikle şarj portuna yakın test noktalarında bulunur.
- Baud: 115200
- 8N1 (8 bit, no parity, 1 stop bit)
- 3.3V TTL seviyesi

USB-UART dönüştürücü ile bağlanın:
```bash
screen /dev/ttyUSB0 115200
# veya
minicom -D /dev/ttyUSB0 -b 115200
```

## Proje Yapısı

```
phone/
├── bootloader/          - Bootloader kodu (Phase 2)
├── kernel/
│   ├── arch/arm64/      - ARM64 spesifik: entry.S, switch.S, mmu.c
│   ├── include/         - Header dosyalar: kernel.h, mm.h, sched.h...
│   ├── mm/              - Bellek yöneticisi (buddy allocator)
│   ├── sched/           - Görev zamanlayıcı (round-robin)
│   ├── src/             - Ana kernel kodu (main.c, printk.c)
│   ├── kernel.ld        - Linker script
│   └── Makefile
├── drivers/
│   ├── uart/            - PL011 UART sürücüsü
│   ├── gic/             - ARM GICv2 interrupt controller
│   └── timer/           - ARM Generic Timer
├── userspace/
│   ├── init/            - PID 1 (init prosesi)
│   └── shell/           - Minimal komut satırı shell
├── tools/
│   └── mkbootimg/       - Android boot.img oluşturucu
├── scripts/             - Setup ve flash scriptleri
├── docs/                - Donanım referansı ve kılavuzlar
└── Makefile             - Ana Makefile
```

## Beklenen Çıktı (UART Üzerinden)

```
  ____  _                      ___  ____
 |  _ \| |__   ___  _ __   ___|/ _ \/ ___|
 ...

[BOOT] UART hazir
[BOOT] Exception vectors yuklendi
[BOOT] MMU baslatiliyor...
[BOOT] MMU aktif
[BOOT] Bellek yoneticisi baslatiliyor...
[MM] Fiziksel bellek: 2048 MB toplam, 1984 MB serbest
[BOOT] GIC baslatiliyor...
[GIC] Distributor: 256 IRQ destekleniyor
[BOOT] Timer baslatiliyor (1000 Hz)...
[BOOT] Zamanlayici baslatiliyor...
[BOOT] Sistem hazir! Zamanlayici devreye giriyor...
[INIT] PID 1 başladı

========================================
  PhoneOS v0.1.0-alpha hazir!
  Huawei ALE-21 / Kirin 620
========================================

PhoneOS Shell - 'help' yazarak komutları görün

phoneos>
```

## Sonraki Adımlar (Phase 2)

- [ ] Dinamik sayfa tablosu yönetimi (mmu_map_page)
- [ ] Slab allocator (kmalloc iyileştirmesi)
- [ ] Sistem çağrısı tablosu
- [ ] Kullanıcı alanı izolasyonu (EL0)
- [ ] eMMC/SD kart sürücüsü
- [ ] Dosya sistemi (basit FAT32)
- [ ] Display sürücüsü (framebuffer)
- [ ] Dokunmatik ekran sürücüsü
- [ ] USB sürücüsü
- [ ] Wi-Fi (BCM43xx veya HiSilicon)
