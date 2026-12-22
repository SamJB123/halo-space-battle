#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
app="Space Battle Camera Editor.app/Contents"
mkdir -p "$app/MacOS" "$app/Resources" edit
cat > "$app/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
<key>CFBundleExecutable</key><string>Viewfinder</string>
<key>CFBundleIdentifier</key><string>local.spacebattle.viewfinder</string>
<key>CFBundleName</key><string>Space Battle Camera Editor</string>
<key>CFBundleDisplayName</key><string>Space Battle Camera Editor</string>
<key>CFBundleShortVersionString</key><string>1.0</string>
<key>CFBundleVersion</key><string>1</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>NSHighResolutionCapable</key><true/>
<key>NSPrincipalClass</key><string>NSApplication</string>
</dict></plist>
PLIST
clang++ -std=c++20 -fobjc-arc -O3 -ffast-math -framework AppKit -framework Foundation -framework AVFoundation -framework Metal production/editor.mm -o "$app/MacOS/Viewfinder"
# Linker signing covers the executable alone. Seal the complete local bundle.
codesign --force --sign - --timestamp=none "Space Battle Camera Editor.app"
codesign --verify --strict "Space Battle Camera Editor.app"

