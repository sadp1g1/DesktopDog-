#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"

APP="$HOME/Applications/DesktopDog.app"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT

echo "Compiling..."
swiftc -O DesktopDog.swift -o "$BUILD/DesktopDog"

pkill -x DesktopDog || true
sleep 1
rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS"
cp "$BUILD/DesktopDog" "$APP/Contents/MacOS/DesktopDog"

cat > "$APP/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleName</key>
    <string>DesktopDog</string>
    <key>CFBundleIdentifier</key>
    <string>local.desktopdog</string>
    <key>CFBundleExecutable</key>
    <string>DesktopDog</string>
    <key>CFBundlePackageType</key>
    <string>APPL</string>
    <key>CFBundleShortVersionString</key>
    <string>1.0</string>
    <key>CFBundleVersion</key>
    <string>1</string>
    <key>LSUIElement</key>
    <true/>
    <key>NSHighResolutionCapable</key>
    <true/>
</dict>
</plist>
PLIST

codesign --force --sign - "$APP"
open "$APP"
echo "Done: $APP"
