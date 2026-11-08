# Build 2.22.154089 (2026-10-03)

`arma3_x64.exe`, 37.4 MB, image base `0x140000000`, ASLR on, CFG off.
Internal PDB name: `O:\Arma3\Arma3Retail_DX11_x64.pdb` (symbols not public).

## Sections

| Section | RVA | Size | Entropy | Notes |
|---|---|---|---|---|
| `.text` | `0x1000` | `0x1a86e68` | 6.46 | Plain code, analyzable as is |
| `.rdata` | `0x1a88000` | `0x5ff9ea` | 5.75 | Strings, vtables, RTTI |
| `.data` | `0x2088000` | `0x1e6ec8` | 5.22 | |
| `.pdata` | `0x226f000` | `0x13cd10` | 6.88 | ~108k RUNTIME_FUNCTION entries = function boundaries |
| `.bind` | `0x263b000` | `0x39248` | 7.96 | Steam DRM stub; entry point (`0x263b310`) is here |

- 2 TLS callbacks (likely the DRM stub). Attach x64dbg to a running process.
- ~3,289 RTTI type descriptors (`.?AV...`) to name classes and vtables.

## Interesting imports

- Rendering: `d3d11` (`D3D11CreateDevice`, `D3D11CreateDeviceAndSwapChain`), `dxgi`
  (`CreateDXGIFactory`), `d3dx11_43`, `D3DCOMPILER_43`.
- Delay-loaded (seen in Ghidra, not in the normal import table):
  `PHYSX_64`, `PHYSXCOOKING_64`, `PHYSXFOUNDATION_64`, `OPENAL32`, `STEAM_API64`,
  `GFSDK_SSAO_D3D11.WIN64` (NVIDIA HBAO+), `TOBII.EYEX.CLIENT`.

## Leads

- **HBAO+ call site**: the engine passes the depth buffer and projection matrix to
  `GFSDK_SSAO_*` each frame. Good anchor for graphics mods.
- **Tobii head tracking**: external head pose already feeds the camera. Where it enters
  the camera code is a candidate hook for VR head pose.
- **SQF command registration table**: each command name string sits next to its native
  handler pointer. Finding it names thousands of engine functions at once.
