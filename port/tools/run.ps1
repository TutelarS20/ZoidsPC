# Build the port and run it under lldb; prints the game's log tail and, on a crash, the
# backtrace. usage: port\tools\run.ps1 [-NoBuild] [-Lines 40] [-Disc <files dir>] [-Extra "--input","A@300"] [-Lldb "frame variable x"]
# Runs without a window (--headless) unless -Window is given.
param([switch]$NoBuild, [int]$Lines = 40, [string]$Disc = "$PSScriptRoot\..\..\..\data-pc", [string]$Save = "$PSScriptRoot\..\..\..\save",
      [int]$Timeout = 60, [string[]]$Extra = @(), [string[]]$Lldb = @(), [switch]$Window)
if (-not $Window) { $Extra = @("--headless") + $Extra }
$env:Path = [Environment]::GetEnvironmentVariable('Path','Machine') + ';' + [Environment]::GetEnvironmentVariable('Path','User')
$repo = Resolve-Path "$PSScriptRoot\..\.."
if (-not $NoBuild) {
    $log = cmake --build "$repo\build-pc" 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0) {
        ($log -split "`n") | Where-Object { $_ -match 'error' } | Select-Object -First 20
        exit 1
    }
}
$mw = Split-Path (Get-Command x86_64-w64-mingw32-clang).Source
$cmds = "$env:TEMP\zoids_lldb.txt"
@("process handle -p true -s false SIGINT", "run", "bt 20") + $Lldb + @("quit") | Set-Content $cmds -Encoding ascii
$job = Start-Job -ScriptBlock {
    param($lldb, $cmds, $exe, $disc, $save, $extra)
    & $lldb -b -s $cmds -- $exe --disc $disc --save $save @extra 2>&1
} -ArgumentList "$mw\lldb.exe", $cmds, "$repo\build-pc\zoids_bl.exe", $Disc, $Save, $Extra
if (-not (Wait-Job $job -Timeout $Timeout)) { Stop-Process -Name zoids_bl -ErrorAction SilentlyContinue; "TIMEOUT after $Timeout s (still running: no crash)" }
$out = Receive-Job $job | ForEach-Object { "$_" }
Remove-Job $job -Force
$out | Where-Object { $_ -notmatch '^\(lldb\) (target create|settings set|command source|quit)|^Current executable|could not locate the Python' } | Select-Object -Last $Lines
