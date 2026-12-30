#!/usr/bin/env bash
# Check that a Qv2ray DMG is self-contained, signed and starts on Apple Silicon.
# Usage: verify-macos-arm64.sh <dmg>
set -euo pipefail

DMG=$1
WORK_DIR=$(mktemp -d)
MOUNT_DIR="$WORK_DIR/mount"
APP="$WORK_DIR/qv2ray.app"
APP_PID=
CORE_PID=
cleanup() {
    [[ -z "$APP_PID" ]] || kill -9 "$APP_PID" 2>/dev/null || true
    [[ -z "$CORE_PID" ]] || kill -9 "$CORE_PID" 2>/dev/null || true
    hdiutil detach "$MOUNT_DIR" -quiet 2>/dev/null || true
    rm -rf "$WORK_DIR"
}
trap cleanup EXIT
fail() {
    echo "FAILED: $*" >&2
    exit 1
}

mkdir "$MOUNT_DIR"
hdiutil attach "$DMG" -nobrowse -readonly -mountpoint "$MOUNT_DIR"
ditto "$MOUNT_DIR/qv2ray.app" "$APP"

echo "== Architecture and dependencies"
count=0
while IFS= read -r -d '' file; do
    [[ "$(file -b "$file")" == *Mach-O* ]] || continue
    count=$((count + 1))
    lipo "$file" -verify_arch arm64 || fail "no arm64 code in $file"
    codesign --verify --strict "$file" || fail "bad signature on $file"
    bad=$(otool -arch arm64 -L "$file" | tail -n +2 | awk '{print $1}' |
        grep -vE '^(/System/Library/|/usr/lib/|@rpath/|@executable_path/|@loader_path/)' || true)
    [[ -z "$bad" ]] || fail "$file depends on files outside the bundle: $bad"
    bad=$(otool -arch arm64 -l "$file" | awk '/LC_RPATH/ {r = 1} r && $1 == "path" {print $2; r = 0}' | grep '^/' || true)
    [[ -z "$bad" ]] || fail "$file has an rpath outside the bundle: $bad"
done < <(find "$APP" -type f -print0)
echo "$count Mach-O files checked"
codesign --verify --deep --strict --verbose=2 "$APP"
plutil -lint "$APP/Contents/Info.plist"

if [[ "$(uname -m)" != arm64 ]]; then
    echo "Static checks passed. This Mac can't run arm64 code, so nothing was started."
    exit 0
fi

echo "== Bundled core"
CORE="$APP/Contents/Resources/vcore"
"$CORE/xray" version
cat >"$WORK_DIR/core.json" <<'JSON'
{
  "inbounds": [{ "listen": "127.0.0.1", "port": 18889, "protocol": "http", "tag": "in" }],
  "outbounds": [
    { "protocol": "freedom", "tag": "DIRECT" },
    { "protocol": "vless", "tag": "reality",
      "settings": { "address": "example.com", "port": 443, "id": "b0dd64e4-0fbd-4038-9139-d1f32a68a0dc", "encryption": "none", "flow": "xtls-rprx-vision" },
      "streamSettings": { "security": "reality", "sockopt": { "dialerProxy": "DIRECT" }, "realitySettings": {
        "serverName": "example.com", "fingerprint": "chrome", "publicKey": "Z84J2IelR9ch3k8VtlVhhs5ycBUlXA7wHBWcBrjqnAw", "shortId": "6ba85179e30d4fc2" } } },
    { "protocol": "vless", "tag": "xhttp",
      "settings": { "address": "example.com", "port": 443, "id": "b0dd64e4-0fbd-4038-9139-d1f32a68a0dc", "encryption": "none" },
      "streamSettings": { "network": "xhttp", "security": "tls", "tlsSettings": { "fingerprint": "chrome" }, "xhttpSettings": { "path": "/x", "mode": "stream-up" } } },
    { "protocol": "vmess", "tag": "kcp",
      "settings": { "address": "example.com", "port": 443, "id": "b0dd64e4-0fbd-4038-9139-d1f32a68a0dc", "security": "auto" },
      "streamSettings": { "network": "kcp", "finalmask": { "udp": [
        { "type": "mkcp-legacy", "settings": { "value": "seed" } }, { "type": "mkcp-legacy", "settings": { "header": "wechat" } } ] } } }
  ],
  "routing": { "rules": [
    { "type": "field", "ip": ["geoip:private", "geoip:cn"], "outboundTag": "DIRECT" },
    { "type": "field", "domain": ["geosite:cn"], "outboundTag": "DIRECT" }
  ] }
}
JSON
env -i XRAY_LOCATION_ASSET="$CORE" "$CORE/xray" run -test -config "$WORK_DIR/core.json"

echo "== Traffic statistics"
# The same settings as in RouteHandler.cpp. Qv2ray reads the counters like this, see APIBackend.cpp.
cat >"$WORK_DIR/stats.json" <<'JSON'
{
  "inbounds": [{ "listen": "127.0.0.1", "port": 18889, "protocol": "http", "tag": "in" }],
  "outbounds": [{ "protocol": "freedom", "tag": "DIRECT" }],
  "stats": {},
  "metrics": { "tag": "QV2RAY_API", "listen": "127.0.0.1:18890" },
  "policy": { "system": { "statsInboundUplink": true, "statsInboundDownlink": true, "statsOutboundUplink": true, "statsOutboundDownlink": true } }
}
JSON
"$CORE/xray" run -config "$WORK_DIR/stats.json" &
CORE_PID=$!
sleep 3
# Any request creates traffic, so let the core fetch its own counters through its proxy.
curl -sf -o /dev/null --noproxy '' -x http://127.0.0.1:18889 http://127.0.0.1:18890/debug/vars || fail "the core doesn't serve statistics"
sleep 1
curl -sf --noproxy 127.0.0.1 http://127.0.0.1:18890/debug/vars | jq -e '.stats | .inbound.in, .outbound.DIRECT | .uplink > 0 and .downlink > 0' ||
    fail "the core doesn't count traffic"
kill "$CORE_PID"
CORE_PID=

echo "== Start"
mkdir "$WORK_DIR/config"
RUN=(env -i HOME="$HOME" USER="$USER" PATH=/usr/bin:/bin TMPDIR="$WORK_DIR" QV2RAY_CONFIG_PATH="$WORK_DIR/config" "$APP/Contents/MacOS/qv2ray")
"${RUN[@]}" --version
"${RUN[@]}" --debug >"$WORK_DIR/log" 2>&1 &
APP_PID=$!
sleep 20
cat "$WORK_DIR/log"
kill -0 "$APP_PID" 2>/dev/null || fail "Qv2ray exited within 20 seconds"
[[ $(grep -c 'Loaded plugin:' "$WORK_DIR/log") -ge 2 ]] || fail "built-in plugins were not loaded"
grep -q 'Resources[\\]*/vcore[\\]*/xray' "$WORK_DIR/config/Qv2ray.conf" || fail "the bundled core is not the default"
codesign --verify --deep --strict "$APP" || fail "running Qv2ray invalidated its signature"
echo "OK"
