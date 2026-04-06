#!/bin/bash
# PhoneOS - Cross-compilation Toolchain Kurulum Scripti
# ARM64 (AArch64) için GCC cross-compiler gerekiyor

set -e

echo "=========================================="
echo " PhoneOS Toolchain Kurulum Scripti"
echo " Hedef: aarch64-linux-gnu"
echo "=========================================="

# İşletim sistemi tespiti
if [ -f /etc/debian_version ]; then
    DISTRO="debian"
elif [ -f /etc/fedora-release ]; then
    DISTRO="fedora"
elif [ -f /etc/arch-release ]; then
    DISTRO="arch"
else
    DISTRO="unknown"
fi

echo "[*] Dağıtım: $DISTRO"

case $DISTRO in
    debian)
        echo "[*] Debian/Ubuntu için paketler yükleniyor..."
        sudo apt-get update
        sudo apt-get install -y \
            gcc-aarch64-linux-gnu    \
            binutils-aarch64-linux-gnu \
            make                     \
            python3                  \
            fastboot                 \
            adb
        ;;
    fedora)
        echo "[*] Fedora için paketler yükleniyor..."
        sudo dnf install -y \
            gcc-aarch64-linux-gnu \
            binutils-aarch64-linux-gnu \
            make python3
        ;;
    arch)
        echo "[*] Arch Linux için paketler yükleniyor..."
        sudo pacman -S --needed \
            aarch64-linux-gnu-gcc \
            aarch64-linux-gnu-binutils \
            make python3 android-tools
        ;;
    *)
        echo "[!] Dağıtım tanınamadı."
        echo "    Lütfen aarch64-linux-gnu-gcc'yi manuel kurun."
        echo ""
        echo "    Alternatif: ARM Developer araçları"
        echo "    https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads"
        ;;
esac

echo ""
echo "[*] Toolchain doğrulanıyor..."
if command -v aarch64-linux-gnu-gcc &> /dev/null; then
    aarch64-linux-gnu-gcc --version
    echo "[OK] GCC hazır!"
else
    echo "[HATA] aarch64-linux-gnu-gcc bulunamadı!"
    echo "       WSL (Windows Subsystem for Linux) kullanıyorsanız:"
    echo "       wsl --install -d Ubuntu"
    exit 1
fi

if command -v fastboot &> /dev/null; then
    echo "[OK] fastboot hazır!"
else
    echo "[UYARI] fastboot bulunamadı. Flash işlemi için gerekli."
fi

echo ""
echo "=========================================="
echo " Kurulum tamamlandı!"
echo " Şimdi şunu çalıştırın: make"
echo "=========================================="
