#!/usr/bin/env bash

set -e

case "${1:--debug}" in
    -debug)
        BUILD_TYPE="Debug"
        BUILD_DIR="build/debug"
        ;;
    -release)
        BUILD_TYPE="Release"
        BUILD_DIR="build/release"
        ;;
    -relWithDebInfo)
        BUILD_TYPE="RelWithDebInfo"
        BUILD_DIR="build/relwithdebinfo"
        ;;
    *)
        echo "Usage: $0 [-debug|-release|-relWithDebInfo]"
        exit 1
        ;;
esac

cmake -S . -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE"

cmake --build "$BUILD_DIR" -j"$(nproc)"
