# Build the AddressSanitizer variant (build-asan) and run it; prints the game log (without
# stub lines) and the first ASan report. usage: port\tools\asan.ps1 [-Timeout 40]
param([int]$Timeout = 40, [string]$Disc = "$PSScriptRoot\..\..\..\data-pc", [string]$Save = "$PSScriptRoot\..\..\..\save", [int]$Lines = 50, [string]$Input = "")
$env:Path = [Environment]::GetEnvironmentVariable('Path','Machine') + ';' + [Environment]::GetEnvironmentVariable('Path','User')
$repo = Resolve-Path "$PSScriptRoot\..\.."
$mw = Split-Path (Get-Command x86_64-w64-mingw32-clang).Source
$env:Path = "$mw;$env:Path"
$log = cmake --build "$repo\build-asan" 2>&1 | Out-String
if ($LASTEXITCODE -ne 0) { ($log -split "`n") | Where-Object { $_ -match 'error' } | Select-Object -First 20; exit 1 }
$env:ASAN_OPTIONS = "symbolize=1:detect_leaks=0"
$env:ASAN_SYMBOLIZER_PATH = "$mw\llvm-symbolizer.exe"
$err = "$env:TEMP\zasan.err"
$p = Start-Process -FilePath "$repo\build-asan\zoids_bl.exe" -ArgumentList (@('--headless', '--disc', "`"$Disc`"", '--save', "`"$Save`"") + $(if ($Input) { @('--input', $Input) } else { @() })) -NoNewWindow -PassThru `
    -RedirectStandardError $err -RedirectStandardOutput "$env:TEMP\zasan.out"
if (-not $p.WaitForExit($Timeout * 1000)) { $p.Kill(); "TIMEOUT after $Timeout s (no ASan error)" }
Get-Content $err | Where-Object { $_ -notmatch '^\[stub\]|^\s+0x[0-9a-f]+: [0-9a-f ]+$|^  (Addressable|Partially|Heap|Freed|Stack|Global|Poisoned|Container|Array|Intra|ASan|Left|Right)' } |
    Select-Object -First $Lines
