# Writes name, version and icon into dist/Emaki.exe and dist/bin/emaki.exe.
param([string]$version)
$ErrorActionPreference = 'Stop'
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class Res {
  [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)] public static extern IntPtr BeginUpdateResource(string file, bool clear);
  [DllImport("kernel32.dll", SetLastError = true)] public static extern bool UpdateResource(IntPtr h, IntPtr type, IntPtr name, ushort lang, byte[] data, int n);
  [DllImport("kernel32.dll", SetLastError = true)] public static extern bool EndUpdateResource(IntPtr h, bool discard);
}
'@
$rc = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\*\x64\rc.exe" | Sort-Object FullName | Select-Object -Last 1
if (!$rc) { throw 'The Windows SDK (rc.exe) is missing' }
$n = ($version -replace '[^0-9.].*$', '').Split('.') + '0', '0', '0' | Select-Object -First 4
$tmp = Join-Path ([IO.Path]::GetTempPath()) "emaki-$PID"
foreach ($p in @(@('dist\Emaki.exe', 'Emaki', 'Emaki.exe'), @('dist\bin\emaki.exe', 'Emaki command', 'emaki.exe'))) {
  @"
1 ICON "$((Resolve-Path 'installer\emaki.ico').Path.Replace('\', '\\'))"
1 VERSIONINFO
FILEVERSION $($n -join ',')
PRODUCTVERSION $($n -join ',')
FILEOS 0x40004
FILETYPE 1
{
 BLOCK "StringFileInfo" { BLOCK "040904b0" {
  VALUE "FileDescription", "$($p[1])"
  VALUE "ProductName", "Emaki"
  VALUE "OriginalFilename", "$($p[2])"
  VALUE "FileVersion", "$version"
  VALUE "ProductVersion", "$version alpha"
 } }
 BLOCK "VarFileInfo" { VALUE "Translation", 0x409, 1200 }
}
"@ | Set-Content "$tmp.rc" -Encoding ASCII
  & $rc.FullName /nologo /fo "$tmp.res" "$tmp.rc"
  if ($LASTEXITCODE) { throw "rc.exe failed" }
  $b = [IO.File]::ReadAllBytes("$tmp.res")
  $h = [Res]::BeginUpdateResource((Resolve-Path $p[0]), $false)
  if ($h -eq [IntPtr]::Zero) { throw "Could not open $($p[0])" }
  # Entry after entry, each on a multiple of 4: length of the data, length of the header, type and name as numbers, the data.
  for ($at = 0; $at -lt $b.Length; $at = ($at + $head + $size + 3) -band -4) {
    $size = [BitConverter]::ToInt32($b, $at); $head = [BitConverter]::ToInt32($b, $at + 4)
    if ($size -eq 0) { continue }
    $type = [BitConverter]::ToUInt16($b, $at + 10); $name = [BitConverter]::ToUInt16($b, $at + 14)
    $data = New-Object byte[] $size; [Array]::Copy($b, $at + $head, $data, 0, $size)
    if (![Res]::UpdateResource($h, [IntPtr][int]$type, [IntPtr][int]$name, 0x409, $data, $size)) { throw "Could not stamp $($p[0])" }
  }
  if (![Res]::EndUpdateResource($h, $false)) { throw "Could not stamp $($p[0])" }
}
Remove-Item "$tmp.*"
