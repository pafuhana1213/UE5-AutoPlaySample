param(
    [ValidateSet('Gamepad','Keyboard')][string]$InputDevice = 'Gamepad',
    [ValidateSet('Rules','Steps')][string]$Mode = 'Rules',
    [string]$Scenario = 'ClearGame',
    [switch]$RandomGoal,
    [switch]$BreakJumpInput,
    [int]$TimeoutSec = 60
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$package = Join-Path $root 'Packages\Development'
$exe = Get-ChildItem $package -Recurse -Filter 'AutoPlaySample-Win64-Development.exe' -File | Select-Object -First 1 -ExpandProperty FullName
if (-not $exe) { $exe = Get-ChildItem $package -Recurse -Filter 'AutoPlaySample.exe' -File | Select-Object -First 1 -ExpandProperty FullName }
if (-not $exe) { throw 'Package executable not found' }
$logDir = Join-Path $root 'Saved\AutoPlay'
New-Item -ItemType Directory -Path $logDir -Force | Out-Null
$log = Join-Path $logDir ((Get-Date -Format 'yyyyMMdd-HHmmss') + '.log')
$commands = @()
if ($BreakJumpInput) { $commands += 'Sample.BreakJumpInput 1' }
if ($RandomGoal) { $commands += 'Sample.RandomGoal 1' }
$commands += "AutoPlay.Start Mode=$Mode Scenario=$Scenario Input=$InputDevice TimeoutSec=$TimeoutSec Quit=1"
$arguments = @('-windowed','-ResX=1280','-ResY=720',"-abslog=$log",('-ExecCmds=' + '"' + ($commands -join ',') + '"'))
$process = Start-Process -FilePath $exe -ArgumentList $arguments -PassThru
$deadline = (Get-Date).AddSeconds($TimeoutSec + 60)
while ((Get-Date) -lt $deadline) {
    Start-Sleep -Seconds 1
    $line = if (Test-Path $log) { Select-String -Path $log -Pattern '\[AutoPlay\] Result=' | Select-Object -Last 1 } else { $null }
    if ($line) {
        if (-not $process.WaitForExit(15000)) {
            Stop-Process -Id $process.Id -Force
        }
        $autoLog = [System.IO.Path]::ChangeExtension($log, '.autoplay.txt')
        $autoLines = Get-Content -Path $log | Where-Object { $_ -match '\[AutoPlay\]' }
        [System.IO.File]::WriteAllLines($autoLog, [string[]]$autoLines, (New-Object System.Text.UTF8Encoding($false)))
        Write-Output $line.Line
        Write-Output $autoLog
        if ($line.Line -match 'Result=Clear') { exit 0 }
        exit 1
    }
    if ($process.HasExited) {
        Write-Error 'Game process exited before AutoPlay result'
        exit 1
    }
}
if (-not $process.HasExited) { Stop-Process -Id $process.Id -Force }
Write-Error 'AutoPlay result not found before timeout or process exit'
exit 1
