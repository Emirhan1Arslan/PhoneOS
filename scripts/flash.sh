#!/bin/bash
# PhoneOS - Telefona Flash Scripti
# Huawei ALE-21 için fastboot kullanıyor

set -e

BOOT_IMG="out/boot.img"

echo "=========================================="
echo " PhoneOS Flash Scripti"
echo " Hedef: Huawei ALE-21 (P8 Lite)"
echo "=========================================="

# Boot image varlık kontrolü
if [ ! -f "$BOOT_IMG" ]; then
    echo "[HATA] $BOOT_IMG bulunamadı!"
    echo "       Önce 'make' ile derleme yapın."
    exit 1
fi

echo "[*] Boot image: $BOOT_IMG ($(du -h $BOOT_IMG | cut -f1))"

# Fastboot varlık kontrolü
if ! command -v fastboot &> /dev/null; then
    echo "[HATA] fastboot bulunamadı!"
    echo "       sudo apt install fastboot"
    exit 1
fi

echo ""
echo "[!] UYARI: Bu işlem telefonun boot bölümünün üzerine yazar!"
echo "[!] Devam etmeden önce:"
echo "    1. Telefonu kapatın"
echo "    2. Vol Down + Power ile fastboot moduna girin"
echo "    3. USB kablosunu bağlayın"
echo ""
read -p "    Devam etmek için ENTER'a basın (iptal: Ctrl+C)..."

echo ""
echo "[*] Fastboot cihaz kontrolü..."
fastboot devices

echo ""
echo "[*] Boot bölümü flaslanıyor..."
fastboot flash boot "$BOOT_IMG"

echo ""
echo "[*] Yeniden başlatılıyor..."
fastboot reboot

echo ""
echo "[OK] Flash tamamlandı!"
echo "     Telefon yeniden başlayacak."
echo "     Debug çıktısı için UART6 pinlerine bağlanın (115200 baud)"
