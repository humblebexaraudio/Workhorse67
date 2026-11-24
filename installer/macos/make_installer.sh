#!/bin/bash
# Builds dist/Workhorse67-1.0.0-macOS.pkg (AU + VST3 + user guide, for all users).
# Run after:  cmake -B build -G Xcode && cmake --build build --config Release
#
# Optional signing / notarization (paid Apple Developer account):
#   APP_CERT="Developer ID Application: Your Name (TEAMID)"
#   INST_CERT="Developer ID Installer: Your Name (TEAMID)"
#   NOTARY_PROFILE="workhorse-notary"   (xcrun notarytool store-credentials workhorse-notary)
set -euo pipefail
cd "$(dirname "$0")/../.."

VERSION="1.0.0"
NAME="Workhorse 67"
ART="build/Workhorse_artefacts/Release"
STAGE="build/pkg"
OUT="dist/Workhorse67-${VERSION}-macOS.pkg"
GUIDE="docs/Workhorse 67 User Guide.pdf"

rm -rf "$STAGE"; mkdir -p "$STAGE"/{au,vst3,guide} dist
cp -R "$ART/AU/$NAME.component" "$STAGE/au/"
cp -R "$ART/VST3/$NAME.vst3"    "$STAGE/vst3/"
cp "$GUIDE" "$STAGE/guide/"

if [[ -n "${APP_CERT:-}" ]]; then
  for b in "$STAGE/au/$NAME.component" "$STAGE/vst3/$NAME.vst3"; do
    codesign --force --deep --timestamp --options runtime --sign "$APP_CERT" "$b"
  done
fi

ID="com.humblebexaraudio.workhorse67"
pkgbuild --root "$STAGE/au"    --install-location "/Library/Audio/Plug-Ins/Components" --identifier "$ID.au"    --version "$VERSION" "$STAGE/au.pkg"
pkgbuild --root "$STAGE/vst3"  --install-location "/Library/Audio/Plug-Ins/VST3"       --identifier "$ID.vst3"  --version "$VERSION" "$STAGE/vst3.pkg"
pkgbuild --root "$STAGE/guide" --install-location "/Applications/Humble Bexar Audio"   --identifier "$ID.guide" --version "$VERSION" "$STAGE/guide.pkg"

# (bash 3.2 on macOS treats an empty array as unbound under set -u, so branch instead)
if [[ -n "${INST_CERT:-}" ]]; then
  productbuild --distribution installer/macos/distribution.xml --resources installer/macos/resources \
               --package-path "$STAGE" --sign "$INST_CERT" --timestamp "$OUT"
else
  productbuild --distribution installer/macos/distribution.xml --resources installer/macos/resources \
               --package-path "$STAGE" "$OUT"
fi

if [[ -n "${NOTARY_PROFILE:-}" ]]; then
  xcrun notarytool submit "$OUT" --keychain-profile "$NOTARY_PROFILE" --wait
  xcrun stapler staple "$OUT"
fi
echo "Built $OUT"
