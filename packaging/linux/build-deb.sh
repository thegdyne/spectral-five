#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
# Run through scripts/release.sh. BUILD chooses the build folder. Names come from
# CMakeLists.txt (scripts/identity.sh).
source scripts/identity.sh
BUILD="${BUILD:-build-linux}"
VERSION=$(tr -d '[:space:]' < VERSION)
# The second .deb of this version: only the standalone app's starting audio settings changed.
DEB_VERSION="${VERSION}-2"
ART="$BUILD/Pamplejuce_artefacts/Release"
PKG="$BUILD/deb/${SLUG}_${DEB_VERSION}_amd64"
OPT="/opt/${COMPANY_SLUG}/${SLUG}"
scripts/container/cmake-build.sh "$BUILD" Release Pamplejuce_Standalone Pamplejuce_VST3
rm -rf "$PKG"
mkdir -p "$PKG/DEBIAN" "$PKG$OPT" "$PKG/usr/bin" "$PKG/usr/lib/vst3" "$PKG/usr/share/applications" "$PKG/usr/share/icons/hicolor/512x512/apps"
cp "$ART/Standalone/$PRODUCT_NAME" "$PKG$OPT/$SLUG"
printf '#!/bin/sh\nexport LD_LIBRARY_PATH=/usr/lib/x86_64-linux-gnu/pipewire-0.3/jack${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}\nexec %s/%s "$@"\n' "$OPT" "$SLUG" > "$PKG/usr/bin/$SLUG"
chmod 755 "$PKG/usr/bin/$SLUG"
cp -r "$ART/VST3/$PRODUCT_NAME.vst3" "$PKG/usr/lib/vst3/"
cp packaging/icon.png "$PKG/usr/share/icons/hicolor/512x512/apps/$SLUG.png"
cat > "$PKG/usr/share/applications/$SLUG.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=$PRODUCT_NAME
Comment=$COMPANY_NAME
Exec=/usr/bin/$SLUG
Icon=$SLUG
Categories=AudioVideo;Audio;
DESKTOP
cat > "$PKG/DEBIAN/control" <<CONTROL
Package: $SLUG
Version: ${DEB_VERSION}
Architecture: amd64
Maintainer: $COMPANY_NAME
Depends: libc6 (>= 2.38), libasound2t64 | libasound2, libfreetype6, libgtk-3-0t64 | libgtk-3-0, libwebkit2gtk-4.1-0
Recommends: pipewire-jack | libjack-jackd2-0
Description: $PRODUCT_NAME standalone app and VST3
CONTROL
dpkg-deb --build --root-owner-group "$PKG"
tar -C "$ART/VST3" -czf "$BUILD/${SLUG}-${VERSION}-vst3-linux.tar.gz" "$PRODUCT_NAME.vst3"
ls -l "$BUILD/deb/"*.deb "$BUILD/"*.tar.gz
