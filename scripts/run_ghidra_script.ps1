# Run a Ghidra script headless against an already-analyzed build (no re-analysis).
# Read-only by default; -Write saves the script's changes into the project (close the
# Ghidra GUI first, and back up ghidra-project\ before big edits).
# Usage: powershell -File run_ghidra_script.ps1 -Build <build> -Script XrefDump.java [-Exe arma3_x64.exe] [-Write] -- <script args>
[CmdletBinding(PositionalBinding = $false)]
param(
    [Parameter(Mandatory)] [string] $Build,
    [Parameter(Mandatory)] [string] $Script,
    [string] $Exe = "arma3_x64.exe",
    [string] $MaxMem = "6G",
    [switch] $Write,
    [Parameter(ValueFromRemainingArguments)] [string[]] $ScriptArgs
)
$root    = Join-Path $env:USERPROFILE "Tools\arma-re"
$ghidra  = Join-Path $env:USERPROFILE "Tools\ghidra\ghidra_12.2_PUBLIC\support\analyzeHeadless.bat"
$env:GHIDRA_HEADLESS_MAXMEM = $MaxMem
$mode = if ($Write) { @() } else { @("-readOnly") }
"" | & $ghidra (Join-Path $root "ghidra-project") "Arma3/$Build" -process $Exe -noanalysis $mode `
    -scriptPath (Join-Path $root "scripts\ghidra") -postScript $Script @ScriptArgs 2>&1 |
    ForEach-Object { "$_" } |
    Where-Object { $_ -match '\(GhidraScript\)|^\s|ERROR|Exception|REPORT' } |
    ForEach-Object { $_ -replace '^INFO\s+', '' -replace '^\S+\.java>\s?', '' -replace '\s*\(GhidraScript\)\s*$', '' }
