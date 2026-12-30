#!/usr/bin/env bash
# Build Qv2ray.dmg for Apple Silicon. The result is build-macos-arm64/Qv2ray.dmg.
#
# QT_ROOT_DIR  Qt 6 "macos" directory (required)
# VCPKG_ROOT   vcpkg checkout (cloned into the build directory if unset)
set -euo pipefail

VCPKG_TAG=2026.04.27
APPDMG_VERSION=0.6.6
DEPLOYMENT_TARGET=12.0 # keep in sync with cmake/vcpkg-triplets/arm64-osx.cmake

SOURCE_DIR=$(cd "$(dirname "$0")/.." && pwd)
BUILD_DIR="$SOURCE_DIR/build-macos-arm64"
BREW_V2RAY=/opt/homebrew/opt/v2ray

if [[ "$(uname -sm)" != "Darwin arm64" ]]; then
    echo "This script must run on a Mac with Apple Silicon." >&2
    exit 1
fi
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
"$VCPKG_ROOT/vcpkg" install 'grpc[codegen]' \
    --triplet arm64-osx --host-triplet arm64-osx \
    --overlay-triplets "$SOURCE_DIR/cmake/vcpkg-triplets" \
    --x-install-root "$VCPKG_INSTALLED"

rm -rf "$BUILD_DIR/installed"
# The core path is not bin/v2ray, which is a shell script and fails Qv2ray's ABI check.
cmake -S "$SOURCE_DIR" -B "$BUILD_DIR/cmake" -GNinja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$BUILD_DIR/installed" \
    -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$DEPLOYMENT_TARGET" \
    -DCMAKE_PREFIX_PATH="$QT_ROOT_DIR" \
    -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" \
    -DVCPKG_MANIFEST_MODE=OFF \
    -DVCPKG_TARGET_TRIPLET=arm64-osx \
    -DVCPKG_HOST_TRIPLET=arm64-osx \
    -DVCPKG_OVERLAY_TRIPLETS="$SOURCE_DIR/cmake/vcpkg-triplets" \
    -DVCPKG_INSTALLED_DIR="$VCPKG_INSTALLED" \
    -DGRPC_CPP_PLUGIN="$VCPKG_INSTALLED/arm64-osx/tools/grpc/grpc_cpp_plugin" \
    -DQV2RAY_QT6=ON \
    -DQV2RAY_DEFAULT_VCORE_PATH="$BREW_V2RAY/libexec/v2ray" \
    -DQV2RAY_DEFAULT_VASSETS_PATH="$BREW_V2RAY/share/v2ray"
cmake --build "$BUILD_DIR/cmake" --parallel "$(sysctl -n hw.logicalcpu)"
cmake --install "$BUILD_DIR/cmake"

rm -f "$BUILD_DIR/Qv2ray.dmg"
npx --yes "appdmg@$APPDMG_VERSION" "$SOURCE_DIR/assets/package_dmg.json" "$BUILD_DIR/Qv2ray.dmg"
echo "Created $BUILD_DIR/Qv2ray.dmg"
