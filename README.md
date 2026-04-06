# PhoneOS

**Sıfırdan yazılmış bare-metal işletim sistemi — Huawei P8 Lite (Kirin 620 / ARMv8-A Cortex-A53) için.**

Kernel, bellek yöneticisi, zamanlayıcı, sürücüler ve kabuk — Linux yok, Android yok, saf donanım.

---

## Proje Yapısı

```
PhoneOS/
├── kernel/
│   ├── arch/arm64/       # ARM64 assembly (entry.S, switch.S, mmu.c)
│   ├── src/              # Kernel ana kodu (main.c, printk.c, syscall.c, fs.c)
│   ├── mm/               # Fiziksel bellek yöneticisi (PMM)
│   ├── sched/            # Preemptive görev zamanlayıcı
│   ├── include/          # Kernel header dosyaları
│   └── kernel.ld         # Linker script (Kirin 620 adresleri)
├── drivers/
│   ├── uart/             # UART seri port sürücüsü
│   ├── gic/              # GIC (Interrupt Controller) sürücüsü
│   ├── timer/            # ARM Generic Timer sürücüsü
│   ├── storage/          # eMMC depolama sürücüsü
│   └── display/          # Framebuffer ekran sürücüsü
├── userspace/
│   ├── init/             # Init prosesi (PID 1)
│   └── shell/            # Interaktif kabuk
├── bootloader/           # Bootloader kaynak kodu
├── tools/mkbootimg/      # Android boot.img oluşturucu
├── scripts/              # Derleme ve flash scriptleri
├── docs/                 # Donanım dokümantasyonu
└── Makefile              # Ana build sistemi
```

## Özellikler

- **AArch64 Assembly Entry**: EL2 -> EL1 geçişi, exception vector table, context switch
- **MMU & Sayfa Tabloları**: 4KB granüle, 2 seviyeli sayfa tablosu
- **Fiziksel Bellek Yöneticisi**: Buddy allocator tabanlı sayfa tahsisi
- **Preemptive Zamanlayıcı**: Öncelik tabanlı round-robin görev zamanlayıcı
- **Sistem Çağrıları**: SVC tabanlı syscall arayüzü
- **Sürücüler**: UART, GIC-400, ARM Generic Timer, eMMC, Framebuffer
- **Dosya Sistemi**: Minimal in-memory dosya sistemi
- **Kabuk**: Komut satırı arayüzü

## Hedef Donanım

| Bileşen | Detay |
|---------|-------|
| Cihaz | Huawei ALE-L21 (P8 Lite) |
| SoC | HiSilicon Kirin 620 (hi6210sft) |
| CPU | 8x ARM Cortex-A53 @ 1.2 GHz |
| Mimari | ARMv8-A (AArch64) |
| RAM | 2 GB |
| Depolama | 16 GB eMMC |
| Ekran | 720x1280 IPS LCD |

## Derleme

### Gereksinimler

```bash
sudo apt install gcc-aarch64-linux-gnu binutils-aarch64-linux-gnu make python3
```

### Build

```bash
make                # Kernel + boot.img
make kernel         # Sadece kernel
make image          # boot.img oluştur
make clean          # Temizle
```

### QEMU ile Test

```bash
make kernel_qemu    # QEMU UART adresiyle derle
make qemu           # QEMU'da çalıştır
```

## Cihaza Yükleme (Flash)

```bash
# Telefonu fastboot moduna al: Vol- + Power
fastboot flash boot out/boot.img
fastboot reboot
```

## Boot Parametreleri (Kirin 620)

```
base:            0x07478000
kernel_offset:   0x00008000  -> kernel load: 0x07480000
ramdisk_offset:  0x07b88000
tags_offset:     0x02988000
pagesize:        2048
```

---

## Donanım Engelleri ve Çözümleri

Huawei ALE-L21 cihazında kendi işletim sistemini çalıştırma yolunda, donanım ve yazılım katmanlarında karşılaşılan engellerin adım adım aşılma süreci:

### 1. Bootloader Kilidi Engeli

**Sorun:** Huawei, bootloader kilit açma kod desteğini resmi olarak çekmiş durumda. Standart `fastboot oem unlock` komutu çalışmıyor, Huawei'nin web sitesinden kod almak artık mümkün değil.

**Çözüm:** Donanımsal müdahale yolunu seçtik. Telefonun arka kapağını açarak anakart üzerindeki test noktalarına (testpoint) fiziksel erişim sağladık.

### 2. Yanlış Testpoint Noktası

**Sorun:** İlk denemede batarya konnektörü yanındaki noktalar kısa devre yapıldı. Ancak bu noktalar sadece cihazı yeniden başlatıyordu — logo döngüsüne girip kalıyordu.

**Çözüm:** Gerçek Testpoint noktasını tespit ettik: **barkodlu etiketin sol üstündeki tekil altın nokta**. Bu nokta kısa devre yapılarak cihaz işlemci seviyesinde (Kirin 620) bilgisayara bağlanıyor — Android başlamadan müdahale imkanı sağlıyor.

### 3. USB COM 1.0 Moduna Giriş

**Sorun:** Testpoint ile bağlanıldığında cihazın bilgisayarda tanınması gerekiyor. Ancak Windows standart olarak bu modu tanımıyor.

**Çözüm:** Huawei USB COM 1.0 sürücüsü yüklenerek cihaz işlemci seviyesinde (download mode) bilgisayara tanıtıldı.

### 4. Sürücü Tanımlama Sorunu (Kod 28)

**Sorun:** Windows Aygıt Yöneticisi'nde cihaz "Çince karakterli" bilinmeyen bir aygıt olarak görünüyordu (Hata kodu 28 — sürücü yüklü değil).

**Çözüm:** Doğru Huawei USB COM 1.0 sürücü dosyaları bulunup manuel olarak eşleştirildi.

### 5. Windows Sürücü İmza Zorlaması (Kod 52)

**Sorun:** Huawei USB COM sürücüsü Microsoft tarafından imzalanmamış. Windows 11, imzasız sürücüleri yüklemeyi reddediyor (Hata kodu 52).

**Çözüm:** Windows **Shift + Yeniden Başlat** ile gelişmiş başlangıç seçeneklerine girildi. **Başlangıç Ayarları > F7 (Sürücü İmzası Zorlamasını Devre Dışı Bırak)** seçilerek sistem imzasız sürücü kabul eden modda başlatıldı.

### 6. Çekirdek Yalıtımı / Bellek Bütünlüğü Blokajı

**Sorun:** Windows 11'in "Bellek Bütünlüğü" (Memory Integrity / HVCI) güvenlik katmanı, imza zorlaması kapatılmış olsa bile sürücü dosyasını engellemeye devam ediyordu.

**Çözüm:** Windows Güvenlik > Cihaz Güvenliği > Çekirdek Yalıtımı > **Bellek Bütünlüğü** kapatıldı. Sistem yeniden başlatıldıktan sonra sürücü başarıyla yüklendi.

### 7. COM Port Erişimi

**Sorun:** Sürücüler yüklendikten sonra bile PotatoNV programı COM portunu göremiyordu.

**Çözüm:** Sürücüler tam olarak oturtulup sistem temizlendikten sonra PotatoNV cihazı başarıyla tanıdı.

### 8. Kilit Açma Kodunun Üretilmesi

**Sonuç:** Tüm bu süreç sonunda PotatoNV v2.2.1 ile cihazın içindeki özel anahtar başarıyla okundu:

```
Unlock Code: 7MWRU0EREPYS3WLA
```

Bootloader kilidi `fastboot oem unlock 7MWRU0EREPYS3WLA` komutuyla açıldı.

---

### 9. Fastboot USB Tanıma Sorunu

**Sorun:** Bootloader kilidi açıldıktan sonra bile `fastboot devices` komutu cihazı göremiyordu. Windows Aygıt Yöneticisi'nde "Fastboot2.0" hata ile görünüyordu.

**Çözüm (çok aşamalı):**
- **Zadig** ile WinUSB sürücüsü yüklendi
- Windows Registry'de USB 3.0 uyumluluk düzeltmesi yapıldı:
  ```
  SkipBOSDescriptorQuery = 01000000
  SkipContainerIdQuery   = 01000000
  ```
- HiSuite sürücüleri kuruldu
- USB bağlantısı `usbipd` üzerinden WSL'ye bağlanmışken çözüldü (unbind gerekti)

### 10. Boot Image Format Hatası

**Sorun:** İlk flash denemesinde `func no 10 boot image / func no 2 load failed!` hatası alındı. Kirin 620 bootloader'ı boot.img'yi reddediyordu.

**Çözüm:** mkbootimg parametreleri Kirin 620'ye özel değerlerle güncellendi:
```
base:    0x80000000  ->  0x07478000
offset:  0x00008000
cmdline: hisi_dma_print=0 vmalloc=384M maxcpus=8 ...
```

Parametreler HiSilicon hi6210sft BoardConfig.mk referans alınarak düzeltildi.

### 11. Kernel Load Adresi Uyumsuzluğu

**Sorun:** Boot.img kabul edildi ancak telefon Huawei logosunda takılı kalıyordu. Linker script'teki kernel adresi boot.img header'ıyla uyuşmuyordu.

**Çözüm:** `kernel.ld` içindeki `KERNEL_PHYS_BASE` düzeltildi:
```
0x80080000  ->  0x07480000   (base + kernel_offset)
```

---

## Mevcut Durum

- [x] Bootloader kilidi açıldı (PotatoNV + Testpoint)
- [x] Fastboot erişimi sağlandı
- [x] Boot.img formatı Kirin 620 ile uyumlu
- [x] Kernel başarıyla flash ediliyor
- [ ] Kernel çalışma doğrulaması (PSCI shutdown testi devam ediyor)
- [ ] UART seri çıktı (debug)
- [ ] MMU adres haritası düzeltmesi (0x07480000 bölgesi)
- [ ] Ekran framebuffer erişimi

## Lisans

Bu proje eğitim ve araştırma amaçlıdır.

---

*Sıfırdan, hiçbir işletim sistemi kodu kullanmadan, tamamen elle yazılmıştır.*
