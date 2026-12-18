#!/usr/bin/env bash

set -e

BUILD_TYPE="${1:-Debug}"

case "$BUILD_TYPE" in
    -debug)
        BUILD_DIR="build/debug"
        ;;
    -release)
        BUILD_DIR="build/release"
        ;;
    -relWithDebInfo)
        BUILD_DIR="build/relwithdebinfo"
        ;;
    *)
        echo "Usage: $0 [Debug|Release|RelWithDebInfo]"
        exit 1
        ;;
esac

cmake -S . -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE"

cmake --build "$BUILD_DIR" -j"$(nproc)"
