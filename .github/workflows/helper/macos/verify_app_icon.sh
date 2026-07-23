#!/bin/sh

set -eu

if [ "$#" -ne 1 ]; then
    echo "Usage: $0 <application bundle>" >&2
    exit 2
fi

app_bundle=$1
info_plist="$app_bundle/Contents/Info.plist"
resources="$app_bundle/Contents/Resources"
assets="$resources/Assets.car"
fallback_icon="$resources/AppIcon.icns"

test -f "$assets"
test -f "$fallback_icon"
test "$(plutil -extract CFBundleIconFile raw "$info_plist")" = "AppIcon"
test "$(plutil -extract CFBundleIconName raw "$info_plist")" = "AppIcon"

asset_info=$(mktemp)
iconset_dir=$(mktemp -d)
trap 'rm -f "$asset_info"; rm -rf "$iconset_dir"' EXIT

assetutil -I "$assets" > "$asset_info"
for appearance in NSAppearanceNameAqua NSAppearanceNameDarkAqua ISAppearanceTintable; do
    grep -q "\"Appearance\" : \"$appearance\"" "$asset_info"
done

iconutil -c iconset "$fallback_icon" -o "$iconset_dir/AppIcon.iconset"
test -f "$iconset_dir/AppIcon.iconset/icon_512x512@2x.png"

echo "Verified appearance-aware AppIcon assets in $app_bundle"
