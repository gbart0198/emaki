#!/bin/sh
# Builds dist/Emaki.app for this Mac, with the emaki command inside it. `sh build-mac.sh install` puts the app into Applications
# and the command into ~/.local/bin; `sh build-mac.sh release` makes the disk image and the zip in release/. SIGN_ID names an identity of
# the keychain; without one the app is signed for this Mac alone.
set -e
cd "$(dirname "$0")"
[ -x "$HOME/.blood/toolchains/v0.0.26/blood" ] && PATH="$HOME/.blood/toolchains/v0.0.26:$PATH"
V=$(sed -n 's/^ *version: "\(.*\)"/\1/p' package.blood)
grep -q "VERSION: str = \"$V\"" src/guide.blood || { echo "src/guide.blood has another version than package.blood ($V)"; exit 1; }
A=dist/Emaki.app; R=$A/Contents/Resources
rm -rf "$A" dist/icon.iconset; mkdir -p "$A/Contents/MacOS" "$R/bin" dist/icon.iconset
blood build -o "$A/Contents/MacOS/Emaki"
blood build emaki.cli.main -o "$R/bin/emaki"
"$R/bin/emaki" skill > agents/emaki/SKILL.md
cp -R fonts sounds agents LICENSE "$R/"
mkdir "$R/licences"
D=$(dirname "$(command -v blood)")
for f in LICENSE THIRD-PARTY-NOTICES.md UNICODE-LICENSE.txt; do cp "$D/$f" "$R/licences/blood-$f"; done
# The icon, with the room around it that icons have in the Dock.
sed 's/viewBox="0 0 256 256"/viewBox="-21 -21 298 298" width="1024" height="1024"/' installer/emaki.svg > dist/icon.svg
sips -s format png dist/icon.svg --out dist/icon.png > /dev/null
for s in 16 32 128 256 512; do
  sips -z $s $s dist/icon.png --out "dist/icon.iconset/icon_${s}x$s.png" > /dev/null
  sips -z $((s * 2)) $((s * 2)) dist/icon.png --out "dist/icon.iconset/icon_${s}x$s@2x.png" > /dev/null
done
iconutil -c icns dist/icon.iconset -o "$R/emaki.icns"
rm -rf dist/icon.iconset dist/icon.svg dist/icon.png
sed "s/VERSION/$V/" installer/Info.plist > "$A/Contents/Info.plist"
plutil -lint "$A/Contents/Info.plist" > /dev/null
codesign --force --sign "${SIGN_ID:--}" "$R/bin/emaki"
codesign --force --sign "${SIGN_ID:--}" "$A"
codesign --verify --strict "$A"
echo "$A, version $V"
case "$1" in
install)
  rm -rf /Applications/Emaki.app; cp -R "$A" /Applications/
  mkdir -p "$HOME/.local/bin"; ln -sf /Applications/Emaki.app/Contents/Resources/bin/emaki "$HOME/.local/bin/emaki"
  echo "/Applications/Emaki.app and ~/.local/bin/emaki";;
release)
  # The image is what people open; the zip is what the app updates itself with. Without a certificate the names say nothing of it, as
  # the app looks for them: the text of the release does.
  mkdir -p release; Z=Emaki-$V-mac.zip; D=Emaki-$V-mac.dmg; T=$(mktemp -d); chmod 755 "$T"; rm -f "release/$Z" "release/$D"
  ditto -c -k --keepParent "$A" "release/$Z"
  ditto "$A" "$T/Emaki.app"; ln -s /Applications "$T/Applications"
  # Where things lie in its window, and what is behind them; installer/dmg/make.py made both.
  cp installer/dmg/back.tiff "$T/.background.tiff"; cp installer/dmg/DS_Store "$T/.DS_Store"
  hdiutil create -quiet -volname Emaki -srcfolder "$T" -fs HFS+ -format UDZO -imagekey zlib-level=9 "release/$D"
  rm -rf "$T"; [ -z "$SIGN_ID" ] || codesign --sign "$SIGN_ID" "release/$D"
  hdiutil verify -quiet "release/$D"
  (cd release && for f in "$Z" "$D"; do shasum -a 256 "$f" | tee "$f.sha256"; done);;
esac
