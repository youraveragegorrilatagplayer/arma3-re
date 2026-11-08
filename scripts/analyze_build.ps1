# Import one Arma 3 build into Ghidra and run full auto-analysis, headless.
# Usage: powershell -File analyze_build.ps1 -Build 2026-10-03_v2.22.154089 [-Exe arma3_x64.exe] [-MaxMem 6G]
param(
    [Parameter(Mandatory)] [string] $Build,
    [string] $Exe = "arma3_x64.exe",
    [string] $MaxMem = "6G"
)
$root    = Join-Path $env:USERPROFILE "Tools\arma-re"
$ghidra  = Join-Path $env:USERPROFILE "Tools\ghidra\ghidra_12.2_PUBLIC\support\analyzeHeadless.bat"
$binary  = Join-Path $root "builds\$Build\$Exe"
$project = Join-Path $root "ghidra-project"
$log     = Join-Path $root "logs\analyze_$Build`_$Exe.log"

if (-not (Test-Path $binary)) { throw "Missing $binary" }

# One project, one folder per build, so old and new versions sit side by side
# (Ghidra's Version Tracking can then carry names across updates).
$env:GHIDRA_HEADLESS_MAXMEM = $MaxMem
# Piping empty input means the .bat's "pause" on error returns instead of hanging.
"" | & $ghidra $project "Arma3/$Build" -import $binary -overwrite -log $log
"exit code: $LASTEXITCODE"
