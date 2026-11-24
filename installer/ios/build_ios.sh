#!/bin/bash
# Builds a signed .ipa of Workhorse 67 (standalone app + AUv3) for iPhone / iPad.
#   TEAM_ID=ABCDE12345 ./installer/ios/build_ios.sh               (development, your devices)
#   TEAM_ID=ABCDE12345 METHOD=app-store ./installer/ios/build_ios.sh   (TestFlight / App Store)
set -euo pipefail
cd "$(dirname "$0")/../.."
: "${TEAM_ID:?Set TEAM_ID to your Apple Developer team ID}"
METHOD="${METHOD:-development}"

cmake -B build-ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM="$TEAM_ID"
xcodebuild -project build-ios/Workhorse.xcodeproj -scheme Workhorse_Standalone -configuration Release \
  -destination "generic/platform=iOS" -archivePath build-ios/Workhorse67.xcarchive \
  -allowProvisioningUpdates archive

sed -e "s/__METHOD__/$METHOD/" -e "s/__TEAM__/$TEAM_ID/" installer/ios/ExportOptions.plist > build-ios/ExportOptions.plist
xcodebuild -exportArchive -archivePath build-ios/Workhorse67.xcarchive \
  -exportOptionsPlist build-ios/ExportOptions.plist -exportPath dist/ios -allowProvisioningUpdates
echo "Built dist/ios/*.ipa ($METHOD)"
