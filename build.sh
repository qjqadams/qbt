#!/bin/bash
set -e

BUILD_DIR="${BUILD_DIR:-build/cmake}"

# 未显式指定 PLATFORM 时按运行环境自动推断；
# 仍可用 PLATFORM=xxx ./build.sh 覆盖。
detect_platform() {
    # Termux: $PREFIX 固定为 /data/data/com.termux/files/usr
    case "$PREFIX" in
        */com.termux/files/usr*) echo termux; return 0 ;;
    esac
    if [ -n "$TERMUX_VERSION" ]; then
        echo termux
        return 0
    fi

    case "$(uname -s)" in
        MINGW*|MSYS*|CYGWIN*) echo windows ;;   # MSYS2 CLANG64 / MinGW / Cygwin
        Linux*)               echo linux ;;
        *)                    echo unknown ;;
    esac
}

if [ -z "$PLATFORM" ]; then
    PLATFORM="$(detect_platform)"
    if [ "$PLATFORM" = "unknown" ]; then
        echo "无法识别当前平台 (uname -s = $(uname -s))，请显式指定：" >&2
        echo "  PLATFORM=linux ./build.sh" >&2
        exit 1
    fi
fi

echo "PLATFORM=${PLATFORM}"

cmake -S . -B "$BUILD_DIR" -G Ninja -DPLATFORM="$PLATFORM" -DCMAKE_BUILD_TYPE=Debug
cmake --build "$BUILD_DIR" --parallel