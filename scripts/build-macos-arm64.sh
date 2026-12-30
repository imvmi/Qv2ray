#!/usr/bin/env bash
# Build Qv2ray.dmg for Apple Silicon. The result is build-macos-arm64/Qv2ray.dmg.
# This also works on an Intel Mac, which can't run the result.
#
# Usage: build-macos-arm64.sh [deps]
#   deps       only build the dependencies, which takes over an hour the first time
#
# QT_ROOT_DIR  Qt 6 "macos" directory (required)
# VCPKG_ROOT   vcpkg checkout (cloned into the build directory if unset)
set -euo pipefail

VCPKG_TAG=2026.04.27
APPDMG_VERSION=0.6.6
XRAY_VERSION=v26.10.31
XRAY_SHA256=0a05dca3bd311b0bc5a89c7ce56350cab1e829e131e4b2bcd48eb304fac07e9a # Xray-macos-arm64-v8a.zip
# Xray is built with Go 1.27, which needs macOS 13.
DEPLOYMENT_TARGET=13.0 # keep in sync with cmake/vcpkg-triplets/arm64-osx.cmake

SOURCE_DIR=$(cd "$(dirname "$0")/.." && pwd)
BUILD_DIR="$SOURCE_DIR/build-macos-arm64"

case "$(uname -sm)" in
"Darwin arm64") HOST_TRIPLET=arm64-osx ;;
"Darwin x86_64") HOST_TRIPLET=x64-osx ;;
*)
    echo "This script must run on a Mac." >&2
    exit 1
    ;;
esac
: "${QT_ROOT_DIR:?Set QT_ROOT_DIR to the Qt 6 macos directory}"

mkdir -p "$BUILD_DIR"

if [[ -z "${VCPKG_ROOT:-}" ]]; then
    VCPKG_ROOT="$BUILD_DIR/vcpkg"
    if [[ ! -d "$VCPKG_ROOT" ]]; then
        git clone --depth 1 --branch "$VCPKG_TAG" https://github.com/microsoft/vcpkg "$VCPKG_ROOT"
    fi
fi
[[ -x "$VCPKG_ROOT/vcpkg" ]] || "$VCPKG_ROOT/bootstrap-vcpkg.sh" -disableMetrics

VCPKG_INSTALLED="$BUILD_DIR/vcpkg_installed"
"$VCPKG_ROOT/vcpkg" install grpc "grpc[codegen]:$HOST_TRIPLET" \
    --triplet arm64-osx --host-triplet "$HOST_TRIPLET" \
    --overlay-triplets "$SOURCE_DIR/cmake/vcpkg-triplets" \
    --x-install-root "$VCPKG_INSTALLED"

[[ "${1:-}" != deps ]] || exit 0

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

rm -rf "$BUILD_DIR/installed"
cmake -S "$SOURCE_DIR" -B "$BUILD_DIR/cmake" -GNinja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$BUILD_DIR/installed" \
    -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$DEPLOYMENT_TARGET" \
    -DCMAKE_PREFIX_PATH="$QT_ROOT_DIR" \
    -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" \
    -DVCPKG_MANIFEST_MODE=OFF \
    -DVCPKG_TARGET_TRIPLET=arm64-osx \
    -DVCPKG_HOST_TRIPLET="$HOST_TRIPLET" \
    -DVCPKG_OVERLAY_TRIPLETS="$SOURCE_DIR/cmake/vcpkg-triplets" \
    -DVCPKG_INSTALLED_DIR="$VCPKG_INSTALLED" \
    -DProtobuf_PROTOC_EXECUTABLE="$VCPKG_INSTALLED/$HOST_TRIPLET/tools/protobuf/protoc" \
    -DGRPC_CPP_PLUGIN="$VCPKG_INSTALLED/$HOST_TRIPLET/tools/grpc/grpc_cpp_plugin" \
    -DQV2RAY_QT6=ON \
    -DQV2RAY_BUNDLED_CORE_DIR="$CORE_DIR"
cmake --build "$BUILD_DIR/cmake" --parallel "$(sysctl -n hw.logicalcpu)" -- -k 0
cmake --install "$BUILD_DIR/cmake"

rm -f "$BUILD_DIR/Qv2ray.dmg"
npx --yes "appdmg@$APPDMG_VERSION" "$SOURCE_DIR/assets/package_dmg.json" "$BUILD_DIR/Qv2ray.dmg"
echo "Created $BUILD_DIR/Qv2ray.dmg"
