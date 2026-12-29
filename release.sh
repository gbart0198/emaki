#!/bin/sh
# Makes release/emaki-setup-VERSION.exe (needs Inno Setup 6) and release/Emaki-VERSION-windows-x64.zip. With SIGN_CERT, the thumbprint of a certificate in the Windows store, both
# programs and the setup are signed and time-stamped; without it the name says that they are not.
# Whatever fails ends it: half a folder is no release.
set -e
sh build.sh
V=$(sed -n 's/^ *version: "\(.*\)"/\1/p' package.blood)
CRT=$(ls -d "/c/Program Files"*"/Microsoft Visual Studio/"*/*/VC/Redist/MSVC/*/x64/Microsoft.VC*.CRT 2>/dev/null | grep -v onecore | tail -1 || true)
[ -f "$CRT/vcruntime140.dll" ] || { echo "vcruntime140.dll of Visual Studio is missing"; exit 1; }
sign() {
  MSYS_NO_PATHCONV=1 "$(ls "/c/Program Files (x86)/Windows Kits/10/bin/"*/x64/signtool.exe | tail -1)" sign /sha1 "$SIGN_CERT" /fd SHA256 /tr "${SIGN_TIME:-http://timestamp.digicert.com}" /td SHA256 /d Emaki "$1"
}
if [ -n "$SIGN_CERT" ]; then sign dist/Emaki.exe && sign dist/bin/emaki.exe || exit 1; N="Emaki-$V-windows-x64"
else N="Emaki-$V-windows-x64-unsigned"; fi
rm -rf "release/$N" "release/$N.zip"; mkdir -p "release/$N"
cp -r dist/Emaki.exe dist/bin dist/fonts dist/sounds dist/agents "release/$N/"
# Windows does not always bring this one; the command looks beside itself.
cp "$CRT/vcruntime140.dll" "release/$N/"; cp "$CRT/vcruntime140.dll" "release/$N/bin/"
cp LICENSE "release/$N/"; mkdir -p "release/$N/licences"
for f in LICENSE THIRD-PARTY-NOTICES.md UNICODE-LICENSE.txt; do cp "$LOCALAPPDATA/Programs/Blood/$f" "release/$N/licences/blood-$f" || exit 1; done
cat > "release/$N/README.txt" <<R
Emaki $V, an alpha. Windows 10 or 11, a 64-bit processor from about 2013 on (AVX2).

Start Emaki.exe; keep the folders beside it. Notes go to Documents\\Emaki.
Press : or Ctrl K for commands, Ctrl Space for the board, Ctrl J to ask an agent.
bin\\emaki.exe is the command for agents; agents\\emaki\\SKILL.md tells them how to use it.

To remove it, delete this folder. Settings are in %APPDATA%\\emaki, the record of open boards in %TEMP%\\emaki-calls;
your notes stay in Documents\\Emaki until you delete them.

https://github.com/gbart0198/emaki
R
(cd release && powershell.exe -NoProfile -Command "\$ErrorActionPreference = 'Stop'; Compress-Archive -Path '$N' -DestinationPath '$N.zip'" && sha256sum "$N.zip" | tee "$N.zip.sha256")
[ -s "release/$N.zip" ]
for f in Emaki.exe vcruntime140.dll bin/emaki.exe bin/vcruntime140.dll agents/emaki/SKILL.md agents/pi-emaki.ts fonts/IBMPlexMono-Regular.ttf sounds/cream/press-SPACE.wav LICENSE licences/blood-LICENSE README.txt; do
  [ -s "release/$N/$f" ] || { echo "$f is missing in the release"; exit 1; }
done
for I in "$(cygpath "$LOCALAPPDATA")/Programs/Inno Setup 6/ISCC.exe" "/c/Program Files (x86)/Inno Setup 6/ISCC.exe" "/c/Program Files/Inno Setup 6/ISCC.exe"; do [ -f "$I" ] && break; done || true
[ -f "$I" ] || { echo "Inno Setup 6 is missing: winget install JRSoftware.InnoSetup"; exit 1; }
MSYS_NO_PATHCONV=1 "$I" /Qp "/DAppVersion=$V" "/DFrom=..\\release\\$N" installer/emaki.iss || exit 1
if [ -n "$SIGN_CERT" ]; then sign "release/emaki-setup-$V.exe" || exit 1; fi
(cd release && sha256sum "emaki-setup-$V.exe" | tee "emaki-setup-$V.exe.sha256")
