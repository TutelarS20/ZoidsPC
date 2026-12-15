# Run the port under lldb, interrupt it after -Seconds and print the backtrace of the main
# thread: shows where the game is stuck. usage: port\tools\hang.ps1 [-Seconds 8] [-Extra "--input","A@300"]
param([int]$Seconds = 8, [string]$Disc = "$PSScriptRoot\..\..\..\data-pc", [string]$Save = "$PSScriptRoot\..\..\..\save",
      [string[]]$Extra = @())
$env:Path = [Environment]::GetEnvironmentVariable('Path','Machine') + ';' + [Environment]::GetEnvironmentVariable('Path','User')
$repo = Resolve-Path "$PSScriptRoot\..\.."
$mw = Split-Path (Get-Command x86_64-w64-mingw32-clang).Source
$psi = New-Object System.Diagnostics.ProcessStartInfo
$psi.FileName = "$mw\lldb.exe"
$psi.Arguments = "-- `"$repo\build-pc\zoids_bl.exe`" --headless --disc `"$Disc`" --save `"$Save`" " + (($Extra | ForEach-Object { "`"$_`"" }) -join " ")
$psi.UseShellExecute = $false
$psi.RedirectStandardInput = $true
$psi.RedirectStandardOutput = $true
$psi.RedirectStandardError = $true
$p = [System.Diagnostics.Process]::Start($psi)
$outTask = $p.StandardOutput.ReadToEndAsync()
$errTask = $p.StandardError.ReadToEndAsync()
$p.StandardInput.WriteLine("")  # absorbs the BOM .NET puts on stdin
$p.StandardInput.WriteLine("process launch")
Start-Sleep -Seconds $Seconds
$p.StandardInput.WriteLine("process interrupt")
Start-Sleep -Milliseconds 1500
$p.StandardInput.WriteLine("thread select 1")
$p.StandardInput.WriteLine("bt 25")
Start-Sleep -Milliseconds 1500
$p.StandardInput.WriteLine("process kill")
$p.StandardInput.WriteLine("quit")
if (-not $p.WaitForExit(15000)) { $p.Kill() }
Stop-Process -Name zoids_bl -ErrorAction SilentlyContinue
($outTask.Result + "`n" + $errTask.Result) -split "`n" | Where-Object { $_ -notmatch '^\[stub\]' } | Select-Object -Last 60
