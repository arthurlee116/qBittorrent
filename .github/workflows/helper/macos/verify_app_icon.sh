#!/bin/sh

set -eu

if [ "$#" -ne 2 ]; then
    echo "Usage: $0 <modern|legacy|auto> <application bundle>" >&2
    exit 2
fi

expected_mode=$1
app_bundle=$2
info_plist="$app_bundle/Contents/Info.plist"
resources="$app_bundle/Contents/Resources"
icon_file=$(plutil -extract CFBundleIconFile raw "$info_plist")
tmp_dir=$(mktemp -d)
trap 'rm -rf "$tmp_dir"' EXIT

case "$expected_mode" in
    modern|legacy|auto)
        ;;
    *)
        echo "Unexpected icon mode: $expected_mode" >&2
        exit 2
        ;;
esac

case "$icon_file" in
    AppIcon)
        actual_mode="modern"
        assets="$resources/Assets.car"
        fallback_icon="$resources/AppIcon.icns"
        test -f "$assets"
        test -f "$fallback_icon"
        test "$(plutil -extract CFBundleIconName raw "$info_plist")" = "AppIcon"
        assetutil -I "$assets" > "$tmp_dir/asset_info"
        for appearance in NSAppearanceNameAqua NSAppearanceNameDarkAqua ISAppearanceTintable; do
            grep -q "\"Appearance\" : \"$appearance\"" "$tmp_dir/asset_info"
        done
        description="appearance-aware AppIcon assets"
        ;;
    qbittorrent_mac.icns)
        actual_mode="legacy"
        fallback_icon="$resources/qbittorrent_mac.icns"
        test -f "$fallback_icon"
        test ! -e "$resources/Assets.car"
        test ! -e "$resources/AppIcon.icns"
        if plutil -extract CFBundleIconName raw "$info_plist" > /dev/null 2>&1; then
            echo "Legacy bundle must not define CFBundleIconName" >&2
            exit 1
        fi
        description="legacy app icon"
        ;;
    *)
        echo "Unexpected CFBundleIconFile: $icon_file" >&2
        exit 1
        ;;
esac

if [ "$expected_mode" != "auto" ] && [ "$expected_mode" != "$actual_mode" ]; then
    echo "Expected $expected_mode app icon, found $actual_mode" >&2
    exit 1
fi

iconutil -c iconset "$fallback_icon" -o "$tmp_dir/AppIcon.iconset"
for icon in \
    icon_16x16.png icon_16x16@2x.png \
    icon_32x32.png icon_32x32@2x.png \
    icon_128x128.png icon_128x128@2x.png \
    icon_256x256.png icon_256x256@2x.png \
    icon_512x512.png icon_512x512@2x.png; do
    test -f "$tmp_dir/AppIcon.iconset/$icon"
done

echo "Verified $description in $app_bundle"
