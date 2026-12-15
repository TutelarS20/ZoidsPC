param([string]$Struct = "ZoidState", [string]$Repo = "$PSScriptRoot\..\..", [string]$OutDir = "$env:TEMP\zoids_layouts", [switch]$Bits64)
# Dumps the layout of every definition of $Struct across the game sources, using clang's
# record-layout dump: 32-bit (i686, GameCube-equivalent) by default, x86-64 with -Bits64.
# Re-run it after editing sources: stale dumps make the generators read old definitions.
$clang = "C:\Program Files\LLVM\bin\clang.exe"
New-Item -ItemType Directory -Force $OutDir | Out-Null
$inc = Join-Path $Repo "include"
$files = Get-ChildItem (Join-Path $Repo "src"), $inc -Recurse -File -Include *.c,*.cpp,*.h |
  Where-Object { $_.FullName -notmatch '\\src\\sdk\\' } |
  Where-Object { Select-String -Path $_.FullName -Pattern "^\}\s*$Struct\s*;" -Quiet }
[string[]]$tgt = if ($Bits64) { @("--target=x86_64-pc-windows-gnu") } else { @("--target=i686-pc-windows-gnu","-m32","-malign-double") }
foreach ($f in $files) {
  $lang = if ($f.Extension -eq ".cpp") { @("-std=gnu++14","-x","c++") } elseif ($f.Extension -eq ".h") { @("-std=gnu11","-x","c") } else { @("-std=gnu11","-x","c") }
  $out = & $clang @tgt -fsigned-char -nostdinc -w -fsyntax-only `
    -include (Join-Path $inc "pc_compat.h") -I $inc -I $f.DirectoryName @lang `
    -Xclang -fdump-record-layouts-complete $f.FullName 2>$null | Out-String
  $name = ($f.FullName.Substring($Repo.Length + 1) -replace '[\\/:]', '_')
  Set-Content -Path (Join-Path $OutDir "$Struct--$name.txt") -Value $out -Encoding utf8
  "{0}  {1} bytes" -f $f.FullName.Substring($Repo.Length + 1), $out.Length
}
