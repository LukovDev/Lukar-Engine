#!/usr/bin/env bash
set -euo pipefail

OS="$(uname -s)"
echo "=== Setting up toolchain for $OS ==="

# Автоматическая очистка временных файлов при выходе:
TMP_DIR=$(mktemp -d)
trap 'rm -rf "$TMP_DIR"' EXIT

INSTALL_PREFIX="/usr/local"
SUDO_CMD="sudo"

# 1. Установка базовых пакетов:
if [ "$OS" = "Darwin" ]; then
    if ! command -v brew &> /dev/null; then
        echo "Error: Homebrew is not installed. Install it from https://brew.sh"
        exit 1
    fi
    INSTALL_PREFIX="$(brew --prefix)"
    SUDO_CMD=""

    echo "[1/2] Installing SDL3 and build tools via Homebrew..."
    brew install gcc sdl3 cmake ninja git python3

elif [ "$OS" = "Linux" ]; then
    if ! command -v apt-get &> /dev/null; then
        echo "Error: This script currently supports Debian/Ubuntu (apt) only."
        exit 1
    fi

    echo "[1/2] Installing GCC, SDL3 dependencies, and build tools via apt..."
    sudo apt-get update
    sudo apt-get install -y build-essential gcc g++ git cmake ninja-build pkg-config python3 \
        libasound2-dev libpulse-dev libaudio-dev libjack-dev libsndio-dev \
        libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev \
        libxss-dev libxtst-dev libwayland-dev libxkbcommon-dev libdrm-dev libgbm-dev \
        libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libdbus-1-dev libibus-1.0-dev \
        libudev-dev libpipewire-0.3-dev libdecor-0-dev

    if ! pkg-config --exists sdl3; then
        echo "Building and installing SDL3 from source..."
        git clone --depth 1 https://github.com/libsdl-org/SDL.git "$TMP_DIR/SDL3_src"
        cmake -S "$TMP_DIR/SDL3_src" -B "$TMP_DIR/SDL3_build" -G Ninja \
            -DCMAKE_BUILD_TYPE=Release \
            -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX"
        cmake --build "$TMP_DIR/SDL3_build"
        $SUDO_CMD cmake --install "$TMP_DIR/SDL3_build"
    fi
else
    echo "Unsupported OS: $OS"
    exit 1
fi

# 2. Сборка и установка SDL_shadercross:
if ! command -v shadercross &> /dev/null; then
    echo "[2/2] Building and installing SDL_shadercross CLI..."
    git clone --depth 1 --recurse-submodules https://github.com/libsdl-org/SDL_shadercross.git "$TMP_DIR/shadercross_src"
    cmake -S "$TMP_DIR/shadercross_src" -B "$TMP_DIR/shadercross_build" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX" \
        -DSDLSHADERCROSS_VENDORED=ON \
        -DSDLSHADERCROSS_CLI=ON
    cmake --build "$TMP_DIR/shadercross_build"
    $SUDO_CMD cmake --install "$TMP_DIR/shadercross_build"
else
    echo "[2/2] shadercross is already installed."
fi

if [ "$OS" = "Linux" ]; then
    sudo ldconfig
fi

echo "=== Done! ==="
shadercross --version || true
