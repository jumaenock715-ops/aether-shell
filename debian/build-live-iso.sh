#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="$ROOT/build"
PKG_DIR="$ROOT/debian/pkg"
LIVE_DIR="$ROOT/live-build"

rm -rf "$BUILD_DIR" "$PKG_DIR" "$LIVE_DIR"
mkdir -p "$BUILD_DIR" "$PKG_DIR/DEBIAN" "$PKG_DIR/usr/bin" \
  "$PKG_DIR/usr/share/aether" "$LIVE_DIR/config/package-lists" \
  "$LIVE_DIR/config/packages.chroot" "$LIVE_DIR/config/includes.chroot/usr/share/aether" \
  "$LIVE_DIR/config/includes.chroot/usr/share/applications" \
  "$LIVE_DIR/config/hooks/normal"

cmake -S "$ROOT" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" --parallel "$(nproc)"

install -m 0755 "$BUILD_DIR/aether-shell" "$PKG_DIR/usr/bin/aether-shell"
cat > "$PKG_DIR/DEBIAN/control" <<'CONTROL'
Package: aether-shell
Version: 0.1.0
Section: x11
Priority: optional
Architecture: amd64
Maintainer: Project Aether OS
Description: Aether OS desktop shell
 Qt 6/QML desktop shell for Project Aether OS.
CONTROL
dpkg-deb --build "$PKG_DIR" "$LIVE_DIR/config/packages.chroot/aether-shell.deb"

cp "$ROOT/debian/package-list.chroot" "$LIVE_DIR/config/package-lists/aether.list.chroot"
install -m 0644 "$ROOT/debian/aether-session.desktop" "$LIVE_DIR/config/includes.chroot/usr/share/aether/aether-session.desktop"
install -m 0644 "$ROOT/debian/99-aether-live.conf" "$LIVE_DIR/config/includes.chroot/usr/share/aether/99-aether-live.conf"
install -m 0644 "$ROOT/debian/aether-installer.desktop" "$LIVE_DIR/config/includes.chroot/usr/share/applications/aether-installer.desktop"
install -m 0755 "$ROOT/debian/aether-live-config.hook.chroot" "$LIVE_DIR/config/hooks/normal/0100-aether-live-config.hook.chroot"

cd "$LIVE_DIR"
lb config \
  --distribution trixie \
  --architectures amd64 \
  --binary-images iso-hybrid \
  --debian-installer live \
  --archive-areas "main contrib non-free non-free-firmware" \
  --bootappend-live "boot=live components username=aether hostname=aether-os locales=en_US.UTF-8 keyboard-layouts=us" \
  --iso-application "Aether OS" \
  --iso-publisher "Project Aether OS" \
  --iso-volume "AETHER_OS_01"

lb build

ISO="$(find "$LIVE_DIR" -maxdepth 1 -type f -name '*.iso' -print -quit)"
test -n "$ISO"
test -s "$ISO"
mkdir -p "$ROOT/dist"
cp "$ISO" "$ROOT/dist/aether-os-amd64.iso"
sha256sum "$ROOT/dist/aether-os-amd64.iso" > "$ROOT/dist/aether-os-amd64.iso.sha256"
ls -lh "$ROOT/dist"
