#!/bin/bash
set -e

PLATFORM="${PLATFORM:-posix}"
BUILD_DIR="${BUILD_DIR:-build/cmake}"

cmake -S . -B "$BUILD_DIR" -DPLATFORM="$PLATFORM"
cmake --build "$BUILD_DIR" --parallel