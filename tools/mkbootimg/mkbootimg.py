#!/usr/bin/env python3
"""
PhoneOS - Android Boot Image Oluşturucu
Huawei ALE-21 için özelleştirilmiş

Android boot.img formatı:
  [header]    - 1 sayfa (2048 byte)
  [kernel]    - N sayfa
  [ramdisk]   - M sayfa (bizde boş)
  [second]    - isteğe bağlı (boş)

Header formatı:
  magic[8]         "ANDROID!"
  kernel_size[4]   kernel boyutu (byte)
  kernel_addr[4]   kernel yükleme adresi
  ramdisk_size[4]  ramdisk boyutu
  ramdisk_addr[4]  ramdisk adresi
  second_size[4]   second stage boyutu
  second_addr[4]   second stage adresi
  tags_addr[4]     ATAGs / DTB adresi
  page_size[4]     sayfa boyutu
  header_version[4]
  os_version[4]
  name[16]         ürün adı
  cmdline[512]     kernel komut satırı
  id[32]           SHA-1 (isteğe bağlı)
  extra_cmdline[1024]
"""

import argparse
import hashlib
import struct
import sys
import os

BOOT_MAGIC      = b"ANDROID!"
BOOT_MAGIC_SIZE = 8
BOOT_NAME_SIZE  = 16
BOOT_ARGS_SIZE  = 512
BOOT_EXTRA_ARGS_SIZE = 1024

def pad_to_page(data: bytes, page_size: int) -> bytes:
    """Veriyi page_size'ın katına tamamla"""
    remainder = len(data) % page_size
    if remainder != 0:
        data += b'\x00' * (page_size - remainder)
    return data

def create_boot_image(
    kernel_path: str,
    output_path: str,
    base: int          = 0x80000000,
    kernel_offset: int = 0x00080000,
    ramdisk_offset: int= 0x02000000,
    second_offset: int = 0x00F00000,
    tags_offset: int   = 0x07988000,
    page_size: int     = 2048,
    cmdline: str       = "",
    board_name: str    = "ALE-21",
    os_version: str    = "0.1.0",
    header_version: int= 0,
    ramdisk_path: str  = None,
):
    # Kernel oku
    if not os.path.exists(kernel_path):
        print(f"HATA: Kernel dosyası bulunamadı: {kernel_path}", file=sys.stderr)
        sys.exit(1)

    with open(kernel_path, 'rb') as f:
        kernel_data = f.read()

    print(f"  Kernel: {kernel_path} ({len(kernel_data):,} byte)")

    # Ramdisk
    ramdisk_data = b''
    if ramdisk_path and os.path.exists(ramdisk_path):
        with open(ramdisk_path, 'rb') as f:
            ramdisk_data = f.read()
        print(f"  Ramdisk: {ramdisk_path} ({len(ramdisk_data):,} byte)")
    else:
        print("  Ramdisk: boş")

    # Adresler
    kernel_addr  = base + kernel_offset
    ramdisk_addr = base + ramdisk_offset
    second_addr  = base + second_offset
    tags_addr    = base + tags_offset

    print(f"  Kernel adresi:   0x{kernel_addr:08x}")
    print(f"  Ramdisk adresi:  0x{ramdisk_addr:08x}")
    print(f"  Tags adresi:     0x{tags_addr:08x}")
    print(f"  Sayfa boyutu:    {page_size}")

    # OS version kodlama (Android formatı)
    # Major.Minor.Patch -> (major << 14) | (minor << 7) | patch
    try:
        parts = [int(x) for x in os_version.split('.')]
        while len(parts) < 3:
            parts.append(0)
        os_ver_int = (parts[0] << 14) | (parts[1] << 7) | parts[2]
    except Exception:
        os_ver_int = 0

    # Header oluştur
    name_bytes     = board_name.encode('ascii')[:BOOT_NAME_SIZE]
    name_bytes     = name_bytes + b'\x00' * (BOOT_NAME_SIZE - len(name_bytes))

    cmdline_bytes  = cmdline.encode('ascii')[:BOOT_ARGS_SIZE]
    cmdline_bytes  = cmdline_bytes + b'\x00' * (BOOT_ARGS_SIZE - len(cmdline_bytes))

    extra_cmdline  = b'\x00' * BOOT_EXTRA_ARGS_SIZE

    header = struct.pack(
        '<8sIIIIIIIIII16s512s32s1024s',
        BOOT_MAGIC,             # magic
        len(kernel_data),       # kernel_size
        kernel_addr,            # kernel_addr
        len(ramdisk_data),      # ramdisk_size
        ramdisk_addr,           # ramdisk_addr
        0,                      # second_size
        second_addr,            # second_addr
        tags_addr,              # tags_addr
        page_size,              # page_size
        header_version,         # header_version
        os_ver_int,             # os_version
        name_bytes,             # name
        cmdline_bytes,          # cmdline
        b'\x00' * 32,           # id (SHA-1 hash)
        extra_cmdline,          # extra_cmdline
    )

    # Header boyutu kontrol (tam olarak page_size olmalı)
    print(f"  Header boyutu:   {len(header)} byte (hedef: {page_size})")

    # Eğer header page_size'dan küçükse padding ekle
    if len(header) < page_size:
        header = header + b'\x00' * (page_size - len(header))
    elif len(header) > page_size:
        print(f"UYARI: Header {len(header)} byte, page_size={page_size}. Kırpılıyor.")
        header = header[:page_size]

    # Kernel'i sayfa boyutuna tamamla
    kernel_padded  = pad_to_page(kernel_data, page_size)
    ramdisk_padded = pad_to_page(ramdisk_data, page_size)

    # Boot image oluştur
    boot_image = header + kernel_padded + ramdisk_padded

    # SHA-1 hesapla (isteğe bağlı, bazı bootloader'lar kontrol eder)
    sha1 = hashlib.sha1()
    sha1.update(kernel_data)
    sha1.update(struct.pack('<I', len(kernel_data)))
    sha1.update(ramdisk_data)
    sha1.update(struct.pack('<I', len(ramdisk_data)))
    sha1.update(b'\x00' * 4)  # second_size = 0

    # Hash'i header'a gömebiliriz ama şimdilik atlıyoruz

    # Yaz
    os.makedirs(os.path.dirname(output_path) or '.', exist_ok=True)
    with open(output_path, 'wb') as f:
        f.write(boot_image)

    print(f"\n  Boot image hazır: {output_path}")
    print(f"  Toplam boyut: {len(boot_image):,} byte ({len(boot_image)//1024} KB)")
    print(f"  SHA-1: {sha1.hexdigest()}")

    return True

def main():
    parser = argparse.ArgumentParser(
        description='PhoneOS - Android Boot Image Oluşturucu'
    )
    parser.add_argument('--kernel',          required=True, help='Kernel binary dosyası')
    parser.add_argument('--ramdisk',         default=None,  help='Ramdisk dosyası (isteğe bağlı)')
    parser.add_argument('--output',          required=True, help='Çıkış boot.img dosyası')
    parser.add_argument('--base',            default='0x80000000', help='Yükleme base adresi')
    parser.add_argument('--kernel_offset',   default='0x00080000', help='Kernel offset')
    parser.add_argument('--ramdisk_offset',  default='0x02000000', help='Ramdisk offset')
    parser.add_argument('--tags_offset',     default='0x07988000', help='ATAGs/DTB offset')
    parser.add_argument('--pagesize',        default='2048',       help='Sayfa boyutu')
    parser.add_argument('--cmdline',         default='',           help='Kernel komut satırı')
    parser.add_argument('--board',           default='ALE-21',     help='Board adı')

    args = parser.parse_args()

    print("PhoneOS Boot Image Oluşturucu")
    print("=" * 40)

    success = create_boot_image(
        kernel_path    = args.kernel,
        output_path    = args.output,
        base           = int(args.base, 16),
        kernel_offset  = int(args.kernel_offset, 16),
        ramdisk_offset = int(args.ramdisk_offset, 16),
        tags_offset    = int(args.tags_offset, 16),
        page_size      = int(args.pagesize),
        cmdline        = args.cmdline,
        board_name     = args.board,
    )

    sys.exit(0 if success else 1)

if __name__ == '__main__':
    main()
