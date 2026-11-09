# Build HamonNative.dll and HamonInject.exe into native\build\ with the VS 2022 Build Tools.
# Usage: powershell -File native\build.ps1 [-DebugBuild]
#
# ImGui (thirdparty) compiles at a relaxed warning level; our own code is /W4 /WX.
[CmdletBinding()]
param([switch] $DebugBuild)
$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$out  = Join-Path $here "build"
$imgui = Join-Path $here "thirdparty\imgui"
New-Item -ItemType Directory -Force $out | Out-Null

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw "Visual Studio C++ build tools not found" }
$vcvars = Join-Path $vs "VC\Auxiliary\Build\vcvars64.bat"

$rt  = if ($DebugBuild) { "/Od /Zi /MTd" } else { "/O2 /Zi /MT" }
$std = "/nologo /std:c++20 /EHsc /permissive- /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNOMINMAX $rt"
$incImgui = "/I`"$imgui`""
$incOurs  = "/I`"$here\include`" /I`"$imgui`""

# Relaxed group: ImGui + the ImGui-heavy overlay glue. No /WX.
$relaxedSrc = @(
    "$imgui\imgui.cpp", "$imgui\imgui_draw.cpp", "$imgui\imgui_tables.cpp", "$imgui\imgui_widgets.cpp",
    "$imgui\backends\imgui_impl_dx11.cpp", "$imgui\backends\imgui_impl_win32.cpp",
    "$here\hamon\overlay.cpp"
) | ForEach-Object { "`"$_`"" }
$relaxed = "cl /c $std /W1 /DIMGUI_IMPL_WIN32_DISABLE_GAMEPAD $incImgui " + ($relaxedSrc -join " ")

# Strict group: our core. /W4 /WX.
$strictSrc = @("$here\hamon\dllmain.cpp", "$here\hamon\log.cpp", "$here\hamon\present_hook.cpp", "$here\hamon\features.cpp", "$here\hamon\self_more.cpp", "$here\hamon\vehicle.cpp", "$here\hamon\weapons.cpp", "$here\hamon\esp.cpp") |
    ForEach-Object { "`"$_`"" }
$strict = "cl /c $std /W4 /WX $incOurs " + ($strictSrc -join " ")

# Link the DLL from every object, then build the injector.
$link = "link /nologo /DLL /DEBUG /OUT:HamonNative.dll *.obj d3d11.lib dxgi.lib user32.lib gdi32.lib imm32.lib"
$inj  = "cl $std /W4 /WX `"$here\injector\inject.cpp`" /Fe:HamonInject.exe /link /DEBUG user32.lib"

$cmd = "`"$vcvars`" >nul && cd /d `"$out`" && $relaxed && $strict && $link && $inj"
cmd /c $cmd
if ($LASTEXITCODE -ne 0) { throw "build failed ($LASTEXITCODE)" }
Get-ChildItem $out -Include HamonNative.dll, HamonInject.exe -File -Recurse | Select-Object Name, Length, LastWriteTime
