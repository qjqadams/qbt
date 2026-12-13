#!/bin/bash
set -e

PLATFORM="${PLATFORM:-windows}"
BUILD_DIR="${BUILD_DIR:-build/cmake}"

cmake -S . -B "$BUILD_DIR" -G Ninja -DPLATFORM="$PLATFORM" -DCMAKE_BUILD_TYPE=Debug
cmake --build "$BUILD_DIR" --parallel