#!/usr/bin/env bash
# Build Qv2ray.dmg for Apple Silicon. The result is build-macos-arm64/Qv2ray.dmg.
# This also works on an Intel Mac, which can't run the result.
#
# QT_ROOT_DIR  Qt 6 "macos" directory (required)
set -euo pipefail

APPDMG_VERSION=0.6.6
XRAY_VERSION=v26.10.31
XRAY_SHA256=0a05dca3bd311b0bc5a89c7ce56350cab1e829e131e4b2bcd48eb304fac07e9a # Xray-macos-arm64-v8a.zip
# Xray is built with Go 1.27, which needs macOS 13.
DEPLOYMENT_TARGET=13.0

SOURCE_DIR=$(cd "$(dirname "$0")/.." && pwd)
BUILD_DIR="$SOURCE_DIR/build-macos-arm64"

if [[ "$(uname -s)" != Darwin ]]; then
    echo "This script must run on a Mac." >&2
    exit 1
fi
: "${QT_ROOT_DIR:?Set QT_ROOT_DIR to the Qt 6 macos directory}"

mkdir -p "$BUILD_DIR"

CORE_DIR="$BUILD_DIR/xray-$XRAY_VERSION"
if [[ ! -d "$CORE_DIR" ]]; then
    XRAY_ZIP="$BUILD_DIR/Xray-macos-arm64-v8a.zip"
    XRAY_URL="https://github.com/XTLS/Xray-core/releases/download/$XRAY_VERSION/Xray-macos-arm64-v8a.zip"
    curl -fL --retry 3 -o "$XRAY_ZIP" "$XRAY_URL"
    echo "$XRAY_SHA256  $XRAY_ZIP" | shasum -a 256 -c -
    rm -rf "$CORE_DIR.tmp"
    unzip -q "$XRAY_ZIP" -d "$CORE_DIR.tmp"
    mv "$CORE_DIR.tmp" "$CORE_DIR"
fi

CCACHE_ARGS=()
if command -v ccache >/dev/null; then
    # The build uses precompiled headers, see "Precompiled headers" in the ccache manual.
    export CCACHE_SLOPPINESS=pch_defines,time_macros
    # Runner images have the same compiler with different timestamps.
    export CCACHE_COMPILERCHECK=content
    CCACHE_ARGS=(-DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache)
    ccache --zero-stats >/dev/null
fi

rm -rf "$BUILD_DIR/installed"
cmake -S "$SOURCE_DIR" -B "$BUILD_DIR/cmake" -GNinja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$BUILD_DIR/installed" \
    -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$DEPLOYMENT_TARGET" \
    -DCMAKE_PREFIX_PATH="$QT_ROOT_DIR" \
    -DQV2RAY_QT6=ON \
    -DQV2RAY_BUNDLED_CORE_DIR="$CORE_DIR" \
    ${CCACHE_ARGS[@]+"${CCACHE_ARGS[@]}"}
cmake --build "$BUILD_DIR/cmake" --parallel "$(sysctl -n hw.logicalcpu)" -- -k 0
[[ ${#CCACHE_ARGS[@]} -eq 0 ]] || ccache --show-stats
cmake --install "$BUILD_DIR/cmake"

rm -f "$BUILD_DIR/Qv2ray.dmg"
npx --yes "appdmg@$APPDMG_VERSION" "$SOURCE_DIR/assets/package_dmg.json" "$BUILD_DIR/Qv2ray.dmg"
echo "Created $BUILD_DIR/Qv2ray.dmg"
