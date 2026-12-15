# Run the game through the launcher (no debugger, so soft resets work) and report what happened:
# the game log without stub/loading noise, then each FATAL with its symbolized stack.
# usage: port\tools\launch.ps1 [-Timeout 300] [-Input "A@300/150"] [-Until "pattern"] [-Lines 40]
#   -Until  stop as soon as the log matches this regex (e.g. 'resetcode=8800')
param([int]$Timeout = 300, [string]$Input = "A@300/150", [string]$Until = "", [int]$Lines = 40,
      [string]$Disc = "$PSScriptRoot\..\..\..\data-pc", [string]$Save = "$PSScriptRoot\..\..\..\save", [string[]]$Extra = @(), [switch]$NoBuild, [switch]$Window, [string]$Build = "build-pc")
# -Build: the build directory under the repo (build-pc: Debug; build-rel: optimized)
# without -Window the game runs with --headless (no window; input from -Input only)
if (-not $Window) { $Extra = @("--headless") + $Extra }
$env:Path = [Environment]::GetEnvironmentVariable('Path','Machine') + ';' + [Environment]::GetEnvironmentVariable('Path','User')
$repo = Resolve-Path "$PSScriptRoot\..\.."
$mw = Split-Path (Get-Command x86_64-w64-mingw32-clang).Source
$env:Path = "$mw;$env:Path"
if (-not $NoBuild) {
    $log = cmake --build "$repo\$Build" 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0) { ($log -split "`n") | Where-Object { $_ -match "error" } | Select-Object -First 20; exit 1 }
}
$out = Join-Path ([IO.Path]::GetTempPath()) "zoids_launch"
New-Item -ItemType Directory -Force $out | Out-Null
$err = "$out\err.txt"
$args = @('--disc', "`"$Disc`"", '--save', "`"$Save`"") + $(if ($Input) { @('--input', $Input) } else { @() }) + $Extra
$p = Start-Process -FilePath "$repo\$Build\zoids_bl.exe" -ArgumentList $args -WorkingDirectory $out -NoNewWindow -PassThru `
    -RedirectStandardError $err -RedirectStandardOutput "$out\out.txt"
$null = $p.Handle
$t0 = Get-Date
while (-not $p.HasExited -and ((Get-Date) - $t0).TotalSeconds -lt $Timeout) {
    Start-Sleep 2
    if ($Until -and (Select-String -Path $err -Pattern $Until -Quiet)) { break }
}
if ($p.HasExited) { "exit 0x{0:X} after {1:N0} s" -f $p.ExitCode, ((Get-Date) - $t0).TotalSeconds }
else { Stop-Process -Id $p.Id -ErrorAction SilentlyContinue; "stopped after {0:N0} s" -f ((Get-Date) - $t0).TotalSeconds }
$log = Get-Content $err
$log | Where-Object { $_ -notmatch '^\[stub\]|^\[dvd\]|LOADing|loading file|memAloc|archive|LoadArc|PurgeArc|MemCard|GetStatus|failed\. \(-4\)|^\s+0x[0-9a-f]+$|free OK|lobj free|cobj free' } |
    Select-Object -Last $Lines
# symbolize every stack (fatal or watchdog), at most the last three
$starts = @(for ($i = 0; $i -lt $log.Count; $i++) { if ($log[$i] -match '^stack:|\[watchdog\]') { $i } }) | Select-Object -Last 3
foreach ($s in $starts) {
    "---- $($log[$s])"
    $addrs = @(); for ($j = $s + 1; $j -lt $log.Count -and $log[$j] -match '^\s+0x[0-9a-f]+$'; $j++) { $addrs += $log[$j].Trim() }
    $addrs | & "$mw\llvm-symbolizer.exe" --obj="$repo\$Build\zoids_bl.exe" | Where-Object { $_ } |
        ForEach-Object -Begin { $fn = $null } -Process { if ($null -eq $fn) { $fn = $_ } else { if ($fn -ne '??') { "  $fn  $($_ -replace '^.*/ZoidsVSTwo/','')" }; $fn = $null } } |
        Select-Object -First 16
}
