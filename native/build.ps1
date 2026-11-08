# Build HamonNative.dll and HamonInject.exe into native\build\ with the VS 2022 Build Tools.
# Usage: powershell -File native\build.ps1 [-DebugBuild]
[CmdletBinding()]
param([switch] $DebugBuild)
$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$out  = Join-Path $here "build"
New-Item -ItemType Directory -Force $out | Out-Null

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw "Visual Studio C++ build tools not found" }
$vcvars = Join-Path $vs "VC\Auxiliary\Build\vcvars64.bat"

$opt    = if ($DebugBuild) { "/Od /Zi /MTd" } else { "/O2 /Zi /MT" }
$common = "/nologo /std:c++20 /W4 /WX /EHsc /permissive- /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN $opt"
$inc    = "/I`"$here\include`""
$dllSrc = "`"$here\hamon\dllmain.cpp`" `"$here\hamon\log.cpp`" `"$here\hamon\present_hook.cpp`""
$injSrc = "`"$here\injector\inject.cpp`""

$cmd = "`"$vcvars`" >nul && cd /d `"$out`" && " +
       "cl $common $inc /LD $dllSrc /Fe:HamonNative.dll /link /DEBUG d3d11.lib dxgi.lib user32.lib && " +
       "cl $common $injSrc /Fe:HamonInject.exe /link /DEBUG user32.lib"
cmd /c $cmd
if ($LASTEXITCODE -ne 0) { throw "build failed ($LASTEXITCODE)" }
Get-ChildItem $out -Include HamonNative.dll, HamonInject.exe -File -Recurse | Select-Object Name, Length, LastWriteTime
