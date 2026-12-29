# BinaryAssetBuilder

Source code of `BinaryAssetBuilder`, the tool that turns XML, art and audio into game files for mods, for all five SAGE games: **Tiberium Wars**, **Kane's Wrath**, **Red Alert 3**, **Uprising** and **Tiberian Twilight**.

EA never released this source. It is an AI-assisted reconstruction, made from the published Mod SDK tools, EA's `CnC_Modding_Support` schemas and source code EA released for other projects. The known bugs of EA's tools are fixed, and EALayer3 audio encoding, which EA had removed from the SDKs, works again.

See [CHANGELOG.md](CHANGELOG.md) for what changed.

| Name used here | Game |
| --- | --- |
| `TW` | Tiberium Wars |
| `KW` | Kane's Wrath |
| `RA3` | Red Alert 3 |
| `RA3EP1` | Uprising |
| `TT` | Tiberian Twilight |

## Building

You need Windows 10 or 11 and an internet connection. This builds the tools for all five games:

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

The first run installs what is missing (.NET Framework 3.5, the Visual C++ 2005 runtime, Python 3) and downloads the old compilers and SDKs (about 2.35 GB) into `toolchain\`. The built tools are in `out\<SDK>\`.

If .NET Framework 3.5 cannot be turned on (Windows 11 26H1 and later), use [Microsoft's standalone installer](https://learn.microsoft.com/dotnet/framework/install/dotnet-35-windows-11).

| Option | What it does |
| --- | --- |
| `-Sdk TW` | Build one game only: `TW`, `KW`, `RA3`, `RA3EP1` or `TT`. Also downloads less |
| `-Assembly BinaryAssetBuilder.Core` | Build only this assembly and what it needs |
| `-Clean` | Remove the previous build first |
| `-DebugBuild` | No optimisation, keep debug information |
| `-Out DIR` | Put the tools in another folder |
| `-PackageRelease` | Also pack each game's tools into `release\BinaryAssetBuilder-<SDK>.zip` |
| `-SkipPrerequisites`, `-SkipSetup` | Skip the checks for installed programs or for the downloaded compilers |
| `-NoRtm` | Leave out the first release of Visual C++ 2005 (see Dependencies) |
| `-Cache DIR`, `-DeleteDownloads` | Keep the downloaded archives elsewhere, or delete them after unpacking |
| `-Insecure` | Skip the certificate check if downloads fail. The files are still checked by SHA-256 |

`scripts/setup-deps.py` and `scripts/build.py` do the same two steps without `build.ps1`. Run them with `--help` for their options.

## Using the tool

```bat
BinaryAssetBuilder.exe "C:\MyMod\Data\mod.xml" /dr:"C:\MyMod" /sp:"C:\SDK\Schemas\xsd\CnC3Types.xsd" /data:"C:\MyMod;C:\SDK\SageXml" /art:"C:\MyMod\Art" /audio:"C:\MyMod\Audio" /od:"C:\MyMod\Out" /iod:"C:\MyMod\Out" /ls:true
```

| Option | What it does |
| --- | --- |
| `/dr` | Root folder of your XML files |
| `/sp` | The game's main schema file |
| `/data`, `/art`, `/audio` | Folders searched for `DATA:`, `ART:` and `AUDIO:` paths, separated by `;` |
| `/od`, `/iod` | Output folder and folder for intermediate files |
| `/ls:true` | Write linked streams |
| `/bcn:LowLOD` | Build configuration to use, from `BinaryAssetBuilder.exe.config` |
| `/bps:FILE` | Base stream to make a patch for |
| `/pc:true` | Do not rebuild referenced streams that already have a `.manifest` |
| `/vf:true` | Write a `.version` file for each stream |
| `/el:1` | Stop at the first error, including missing files. The default `/el:0` reports some errors and goes on |
| `/tl:0` to `/tl:9` | How much to print (default 3) |
| `/tp:Xbox360` | Target platform: `Win32`, `Xbox360` or `PlayStation3` (`RA3`, `RA3EP1`, `TT`) |
| `/sc:false`, `/bc:false` | Turn off the session cache or build cache (`RA3`, `RA3EP1`, `TT`) |

Default folders and plugins are set in `BinaryAssetBuilder.exe.config`. `TW` and `KW` have no caches. The other three can only run one build at a time.

**After updating the tools,** delete your old output, session cache and build cache once. Otherwise files built with the old bugs are reused.

## Folders

| Path | Contents |
| --- | --- |
| `source/<SDK>/` | The tool, its plugins and the native libraries they use (audio, EALayer3, memory, threads, EASTL) |
| `generated/<game>/` | `SageBinaryData`: C++ structures, marshalers and type hashes of every asset type, with `types.json`. `StandAlone/` has small headers for using them in your own project |
| `scripts/`, `build.ps1` | Setup and build scripts |
| `third_party/` | Bundled libraries and their licences |

The files in `generated/` come from a rebuilt version of `xsd2cpp`, EA's internal generator, which was never released.

## Dependencies

The setup script downloads the compilers and SDKs from `archive.org`, checks their SHA-256 and unpacks them into `toolchain/`. Nothing of these is installed.

| Dependency | From | Used by |
| --- | --- | --- |
| .NET Framework 2.0 | Windows (part of .NET 3.5) | C# compiler |
| .NET Framework 2.0 reference DLLs | `third_party/` | C++/CLI plugins |
| Visual C++ 2005 SP1 | Download | All C++ code |
| Visual C++ 2005, first release | Download, optional | Native libraries of `TW` and `KW` |
| Platform SDK, Windows Server 2003 SP1 | Download | Windows headers and libraries |
| Xbox 360 SDK 4929 | Download | `TW`, `KW` |
| Xbox 360 SDK 2.0.7645.0 | Download | `RA3`, `RA3EP1`, `TT` |
| NVDXT 8.31, QuickTime 4.1.2, ANTLR 2.7.5, Mvp.Xml 2.0 | `third_party/` | Textures, audio, expressions, `xi:include` |

The first release of Visual C++ 2005 is only needed to match EA's original code byte for byte. SP1 works for everything.

To use your own copies, set `VS80`, `VS80RTM`, `PSDK`, `NETFX20`, `XDK`, `XDK7645`, `NVDXT` or `QUICKTIME` to their folder.

## Good to know

- Output can differ from EA's tools where one of their bugs was fixed.
- `BinaryAssetBuilder.exe` is built as 32-bit for every game, so it runs on 64-bit Windows as it is. EA's own for Red Alert 3 needed `corflags` first.
- The EALayer3 encoder uses code from LAME 3.96. Its licence is in `source/<SDK>/External/rwaudiocore/source/lame396/COPYING`.

## Credits

Made by **Encore** ([@rubinownz111](https://github.com/rubinownz111)) and **Jonathan Wilson** ([@jonwil](https://github.com/jonwil)).
