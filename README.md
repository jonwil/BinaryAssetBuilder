# BinaryAssetBuilder

AI-assisted reconstruction of the SAGE Mod SDK `BinaryAssetBuilder` toolsets (**Command & Conquer 3: Tiberium Wars** and **Red Alert 3**), along with generated `SageBinaryData` C++ declarations, marshalers, and type metadata for all five SAGE games (**Tiberium Wars**, **Kane's Wrath**, **Red Alert 3**, **Uprising**, and **Tiberian Twilight**).

EA never released the Mod SDK source code or its internal `xsd2cpp` tool. The files under `generated/` were produced by an AI-rebuilt `xsd2cpp` stand-in whose rules were inferred from the published Mod SDK binaries, EA's `CnC_Modding_Support` schemas, and source code EA has released for other projects, matching the original output as closely as possible.

Prebuilt `BinaryAssetBuilder` binaries for Tiberium Wars and Red Alert 3 are published under **Releases**.

## Layout

| Path | Contents |
| --- | --- |
| `source/TW/`, `source/RA3/` | `BinaryAssetBuilder`, compiler plugins, and rebuilt native libraries (`SIMEX`, `rwaudiocore`, `EAThread`, `PPMalloc`, `rwstdc`, `coreallocator`, plus `EASTL` for RA3) |
| `generated/<game>/` | `SageBinaryData/`, `StandAlone/` headers, and `types.json` for `tw`, `kw`, `ra3`, `ra3ep1`, and `tt` |
| `build.ps1`, `scripts/` | Unattended dependency setup (`setup-deps.py`) and standalone builder (`build.py`) |
| `third_party/` | Bundled libraries (`netfx20`, `nvdxt`, `quicktime`, `antlr.runtime`, `Mvp.Xml` with license notices) |

## Building

Requires Windows 10 or 11. On first run, `build.ps1` checks for .NET Framework 3.5 (which includes 2.0), the Visual C++ 2005 x86 runtime, and Python 3.8+, then downloads the build toolchain from `archive.org` and compiles both toolsets:

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

Built tools are written to `out\TW\` and `out\RA3\`.

*(On Windows 11 26H1+, if enabling the `NetFx3` feature fails, install .NET Framework 3.5 using [Microsoft's standalone installer](https://learn.microsoft.com/dotnet/framework/install/dotnet-35-windows-11).)*

### Common options

```powershell
.\build.ps1 -Sdk TW                              # build TW only (skips RA3's XDK)
.\build.ps1 -Sdk RA3                             # build RA3 only (skips TW's XDK)
.\build.ps1 -NoRtm                               # skip VC++ 2005 RTM; build everything with SP1
.\build.ps1 -Assembly BinaryAssetBuilder.Core    # build one assembly and its dependencies
.\build.ps1 -DeleteDownloads                     # delete cached archives (~2.35 GB) after unpacking
.\build.ps1 -PackageRelease                      # package out\TW and out\RA3 into release\*.zip
```

Or run the Python scripts directly:

```powershell
python scripts/setup-deps.py [--sdk TW|RA3|all] [--no-rtm] [--delete-downloads]
python scripts/build.py [--sdk TW|RA3|all] [--sp1-only] [--debug] [--clean]
```

## Dependencies

**Visual C++ 2005 SP1 is fine for building everything.** Visual C++ 2005 RTM is only needed to compile one specific TW native library (`rwaudiocore`) for byte-exact matching; pass `-NoRtm` (or `--sp1-only`) to skip it.

`scripts/setup-deps.py` downloads the Microsoft and Xbox 360 packages from `archive.org`, verifies their SHA-256 hashes, and unpacks them locally into `toolchain/` with no installation, elevation, or registry changes:

| Dependency | Source | Used by |
| --- | --- | --- |
| .NET Framework 2.0 (`csc.exe`) | Windows (`NetFx3` feature) | C# compiler and runtime helpers |
| .NET Framework 2.0 reference DLLs (`2.0.50727.42` / `.832`) | Bundled in `third_party/netfx20/` | `/clr` references matching EA's builds |
| Visual C++ 2005 SP1 *(+ optional RTM)* | `archive.org` (`vs80sp1-all-langs`) | All C++/CLI assemblies and native libraries |
| Platform SDK (Win2003 SP1 `5.2.3790.1830`) | `archive.org` | Win32 headers and import libraries |
| Xbox 360 SDK `4929` | `archive.org` (`xdkcollection`) | TW `TextureCompiler` and `XmlCompiler` |
| Xbox 360 SDK `2.0.7645.0` | `archive.org` (`xdkcollection`) | RA3 `TextureCompiler`, `AudioCompiler`, `W3XCompiler` |
| NVDXT `8.31`, QuickTime `4.1.2`, ANTLR `2.7.5`, Mvp.Xml `2.0` | Bundled in `third_party/` | Texture/audio plugins, expression eval, `xi:include` |

To point at existing local folders instead of `toolchain/` or `third_party/`, set `VS80`, `VS80RTM`, `PSDK`, `NETFX20`, `XDK`, `XDK7645`, `NVDXT`, or `QUICKTIME`.

## Notes

- **64-bit Windows compatibility:** RA3's `BinaryAssetBuilder.exe` is built as `x86` so it runs directly on 64-bit Windows without `corflags` (EA's original `AnyCPU` binary fails to load the 32-bit C++/CLI plugins in a 64-bit process).
- **Preserved SDK bugs:** Original EA bugs are kept intact in `source/` and marked with `// SDK bug:`.
- **Standalone `SageBinaryData`:** Each `generated/<game>/StandAlone/` folder provides minimal support headers for compiling `SageBinaryData` outside the SDK tools.

## Credits

A joint effort by **Encore** ([@rubinownz111](https://github.com/rubinownz111)) and **Jonathan Wilson** ([@jonwil](https://github.com/jonwil)).
