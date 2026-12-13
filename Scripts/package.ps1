param(
    [string]$EngineDir,
    [ValidateSet('Development','Shipping')][string]$Configuration = 'Development'
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
if (-not $EngineDir) {
    $EngineDir = (Get-ItemProperty -Path 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.8' -Name InstalledDirectory -ErrorAction Stop).InstalledDirectory
}
$uat = Join-Path $EngineDir 'Engine\Build\BatchFiles\RunUAT.bat'
if (-not (Test-Path $uat)) { throw "RunUAT not found: $uat" }
$archive = Join-Path $root "Packages\$Configuration"
& $uat BuildCookRun "-project=$(Join-Path $root 'AutoPlaySample.uproject')" -platform=Win64 "-clientconfig=$Configuration" -build -cook -stage -pak -archive "-archivedirectory=$archive" -noP4 -utf8output
exit $LASTEXITCODE
