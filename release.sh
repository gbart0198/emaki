#!/bin/sh
# Makes release/Emaki-VERSION-windows-x64.zip. With SIGN_CERT, the thumbprint of a certificate in the Windows store, both
# programs are signed and time-stamped first; without it the name says that they are not.
sh build.sh || exit 1
V=$(sed -n 's/^ *version: "\(.*\)"/\1/p' package.blood)
CRT=$(ls -d "/c/Program Files"*"/Microsoft Visual Studio/"*/*/VC/Redist/MSVC/*/x64/Microsoft.VC*.CRT 2>/dev/null | grep -v onecore | tail -1)
[ -f "$CRT/vcruntime140.dll" ] || { echo "vcruntime140.dll of Visual Studio is missing"; exit 1; }
if [ -n "$SIGN_CERT" ]; then
  T=$(ls "/c/Program Files (x86)/Windows Kits/10/bin/"*/x64/signtool.exe | tail -1)
  for f in dist/Emaki.exe dist/bin/emaki.exe; do
    MSYS_NO_PATHCONV=1 "$T" sign /sha1 "$SIGN_CERT" /fd SHA256 /tr "${SIGN_TIME:-http://timestamp.digicert.com}" /td SHA256 /d Emaki "$f" || exit 1
  done
  N="Emaki-$V-windows-x64"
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
(cd release && powershell.exe -NoProfile -Command "Compress-Archive -Path '$N' -DestinationPath '$N.zip'" && sha256sum "$N.zip" | tee "$N.zip.sha256")
