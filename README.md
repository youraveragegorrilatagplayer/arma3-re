# arma3-re

Private research notes and tooling for studying the Arma 3 engine (Real Virtuality 4)
to build native mods that don't rely on SQF: VR, graphics overhauls, C++ game logic.

Everything here runs singleplayer / BattlEye off. Nothing here bypasses BattlEye or
Steam DRM, and no Bohemia binaries or decompiled engine code are committed.

## Layout

| Path | In git | What it is |
|---|---|---|
| `scripts/` | yes | Triage, Ghidra and signature tooling |
| `notes/` | yes | Findings per build and per engine system |
| `builds/<date>_v<version>/` | **no** | Copies of `arma3_x64.exe` / `arma3server_x64.exe` + `build-info.txt` |
| `ghidra-project/` | **no** | Ghidra project, one folder per build (`Arma3/<build>`) |
| `logs/` | **no** | Ghidra headless logs |

## Workflow per game update

1. Copy the new exes into `builds/<date>_v<version>/` (keep the old build).
2. Triage: `python -I scripts/pe_triage.py builds/<build>/arma3_x64.exe`
3. Analyze: `powershell -File scripts/analyze_build.ps1 -Build <build>`
   (1-2 hours; done when the log shows `REPORT: Save succeeded`).
4. Rescan signatures against the new build and fix the ones that broke.

## Addressing scheme

- Record functions as **RVAs** (offset from module base), never absolute addresses: ASLR
  moves the base every launch.
- For each function also keep a **byte signature** with wildcards for bytes that change
  between builds. The signature is what survives updates; the RVA is per build.

## Tools (all under `C:\Users\Gabe\Tools`)

- Ghidra 12.2 (`ghidra\ghidra_12.2_PUBLIC`), using JDK 25 (`jdk\`).
  `support\launch.properties` points Ghidra's settings/cache/temp at `ghidra-userdata\`
  because AppData writes from the Claude app are redirected and break Ghidra's OSGi cache.
- x64dbg (`x64dbg\release\x96dbg.exe`) - attach to a running game rather than launching it.
- Frida 17 in its own venv (`frida-venv\Scripts\frida.exe`).
- Git (`git\cmd\git.exe`) and GitHub CLI (`gh\bin\gh.exe`, with `GH_CONFIG_DIR=C:\Users\Gabe\Tools\gh-config`).
