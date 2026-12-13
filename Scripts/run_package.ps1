# パッケージを起動して自動プレイし、クリアなら 0、失敗なら 1 を返す
param(
    [ValidateSet('Gamepad', 'Keyboard')]
    [string]$InputDevice = 'Gamepad',

    [ValidateSet('Rules', 'Steps')]
    [string]$Mode = 'Rules',

    [string]$Scenario = 'ClearGame',
    [switch]$RandomGoal,
    [switch]$BreakJumpInput,
    [int]$TimeoutSec = 60
)

$ErrorActionPreference = 'Stop'

$root = Split-Path $PSScriptRoot -Parent
$exe = Join-Path $root 'Packages\Development\Windows\AutoPlaySample\Binaries\Win64\AutoPlaySample.exe'
if (-not (Test-Path $exe)) {
    throw "Package not found. Run package.ps1 first: $exe"
}

$logDir = Join-Path $root 'Saved\AutoPlay'
New-Item -ItemType Directory -Path $logDir -Force | Out-Null
$logName = Get-Date -Format 'yyyyMMdd-HHmmss'
$log = Join-Path $logDir "$logName.log"

$commands = @()
if ($BreakJumpInput) { $commands += 'Sample.BreakJumpInput 1' }
if ($RandomGoal) { $commands += 'Sample.RandomGoal 1' }
$commands += "AutoPlay.Start Mode=$Mode Scenario=$Scenario Input=$InputDevice TimeoutSec=$TimeoutSec Quit=1"

$arguments = @(
    '-windowed'
    '-ResX=1280'
    '-ResY=720'
    "-abslog=`"$log`""
    "-ExecCmds=`"$($commands -join ',')`""
)
$process = Start-Process $exe -ArgumentList $arguments -PassThru

# ゲームの終了コードは失敗しても 0 なので、ログの Result= で判断する
$result = $null
$deadline = (Get-Date).AddSeconds($TimeoutSec + 60)
while (-not $result -and (Get-Date) -lt $deadline) {
    Start-Sleep -Seconds 1
    $hasExited = $process.HasExited
    if (Test-Path $log) {
        $result = Select-String $log -Pattern '\[AutoPlay\] Result=' | Select-Object -Last 1
    }
    if ($hasExited) { break }
}

# 結果が出た後は、自分で閉じるのを少し待つ
if ($result) { $process.WaitForExit(15000) | Out-Null }
if (-not $process.HasExited) { Stop-Process $process -Force }

if (-not $result) {
    Write-Host "AutoPlay result not found: $log"
    exit 1
}

# 自動プレイの行だけを抜き出す
$autoPlayLog = Join-Path $logDir "$logName.autoplay.txt"
Select-String $log -Pattern '\[AutoPlay\]' -Encoding UTF8 | ForEach-Object Line | Set-Content $autoPlayLog -Encoding UTF8

$result.Line
$autoPlayLog
if ($result.Line -match 'Result=Clear') { exit 0 }
exit 1
