param([string]$Repo = "$PSScriptRoot\..\..", [string]$Filter = "", [switch]$IncludeSdk)
$clang = "C:\Program Files\LLVM\bin\clang.exe"
$out = Join-Path $env:TEMP "zoids_trial"
New-Item -ItemType Directory -Force $out | Out-Null
$inc = Join-Path $Repo "include"
$files = Get-ChildItem (Join-Path $Repo "src") -Recurse -File -Include *.c,*.cpp
if (-not $IncludeSdk) { $files = $files | Where-Object { $_.FullName -notmatch '\\src\\(sdk|runtime|thp)\\' } }
if ($Filter) { $files = $files | Where-Object { $_.FullName -match $Filter } }
$common = @("--target=x86_64-pc-windows-gnu","-fsigned-char","-ffreestanding","-fno-builtin",
  "-fno-strict-aliasing","-fwrapv","-fno-delete-null-pointer-checks","-fsyntax-only","-nostdinc","-Wno-everything","-Wint-conversion","-Wpointer-to-int-cast","-Wint-to-pointer-cast","-Wvoid-pointer-to-int-cast","-Wvoid-pointer-to-enum-cast","-ferror-limit=0",
  "-Wno-error=implicit-function-declaration","-Wno-error=implicit-int","-Wno-error=int-conversion",
  "-Wno-error=incompatible-pointer-types","-Wno-error=incompatible-function-pointer-types","-Wno-error=return-type",
  "-Wno-register","-Wno-c++11-narrowing","-include",(Join-Path $inc "pc_compat.h"),"-I",$inc)
$results = foreach ($f in $files) {
  $lang = if ($f.Extension -eq ".cpp") { @("-std=gnu++14","-fno-exceptions","-fno-rtti","-x","c++") } else { @("-std=gnu11","-x","c") }
  $err = & $clang @common @lang "-I" $f.DirectoryName $f.FullName 2>&1 | Out-String
  $n = ([regex]::Matches($err, ": (error|warning):")).Count
  [pscustomobject]@{ File = $f.FullName.Substring($Repo.Length + 1); Errors = $n; Log = $err }
}
$results | Export-Clixml (Join-Path $out "warn_results.xml")
$ok = ($results | Where-Object Errors -eq 0).Count
"files: $($results.Count)  ok: $ok  failing: $($results.Count - $ok)  total errors: $(($results | Measure-Object Errors -Sum).Sum)"
$results | Where-Object Errors -gt 0 | Sort-Object Errors -Descending | Select-Object -First 25 File,Errors | Format-Table -AutoSize | Out-String -Width 200
"--- most common error messages"
$results | ForEach-Object { [regex]::Matches($_.Log, "(?:error|warning): (.*)") | ForEach-Object { ($_.Groups[1].Value -replace "'[^']*'", "'X'") } } | Group-Object | Sort-Object Count -Descending | Select-Object -First 20 Count,Name | Format-Table -AutoSize | Out-String -Width 250

