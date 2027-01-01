# BinaryAssetBuilder

Tools that build mods and maps for five Command & Conquer games, with their full source code.

| Game | Short name |
| --- | --- |
| Tiberium Wars | `TW` |
| Kane's Wrath | `KW` |
| Red Alert 3 | `RA3` |
| Uprising | `RA3EP1` |
| Tiberian Twilight | `TT` |

EA never released this source. It is an AI-assisted reconstruction of the tools in EA's Mod SDKs, with the known bugs fixed. See [CHANGELOG.md](CHANGELOG.md) for what changed.

The original reconstruction, which works like EA's tools and has none of their bugs fixed, is at [rubinownz111/binaryassetbuilder](https://github.com/rubinownz111/binaryassetbuilder).

| Program | What it does |
| --- | --- |
| `EALAModStudio` | Builds and installs a whole mod or map. **This is the one most people need** |
| `BinaryAssetBuilder` | Turns XML, art and sounds into files the game can load |
| `AssetResolver` | Makes civilian and terrain objects available to mods and maps |
| `BigTool` | Packs a folder into a `.big` file, or unpacks one |

## 1. Build the tools

1. Install **Visual Studio 2022** (the free Community edition is fine, version 17.14 or later) with:
   - .NET desktop development
   - Desktop development with C++
   - C++/CLI support
2. Open `BinaryAssetBuilder.sln` and build it.

The tools for each game are then in `out\<Game>`. Everything else that is needed is in this repository. If a part of Visual Studio is missing, it offers to install it when you open the solution.

To build from a Visual Studio command prompt instead:

```bat
msbuild BinaryAssetBuilder.sln -restore -m -p:Configuration=Release -p:Platform=x86
```

## 2. Install them

1. Install the [.NET Desktop Runtime](https://dotnet.microsoft.com/download/dotnet) 9 or newer. Take the **x86** version, also on 64-bit Windows.
2. Copy everything from `out\<Game>` into the folder of that game's Mod SDK. This replaces the SDK's own programs.
3. If you built mods with other tools before, delete the old output and caches in `BuiltMods` once.

**Kane's Wrath, Uprising and Tiberian Twilight have no Mod SDK.** Make a folder with these folders in it:

| Folder | Contents |
| --- | --- |
| `Schemas\xsd` | The game's schemas, from EA's `CnC_Modding_Support` |
| `Cnc3Xml` (Kane's Wrath) or `SageXml` (the other two) | The game's XML, from the same place |
| `Mods`, `Art`, `Audio`, `BuiltMods` | Your own files and the results |

The game has to be installed, as EALAModStudio takes missing manifests from it.

## 3. Build a mod or map

Start `EALAModStudio.exe`, choose a mod or map, check the steps you want and press the build button. The finished mod or map is put where the game looks for it.

### Where to put your files

A mod can have all its files in its own folder:

| Folder | Contents |
| --- | --- |
| `Mods\MyMod\Data` | `mod.xml` and your other XML files |
| `Mods\MyMod\Art` | Your textures and models (`ART:`) |
| `Mods\MyMod\Audio` | Your sounds and music (`AUDIO:`) |
| `Mods\MyMod\Misc` or `Mods\MyMod\Additional` | Files that go into the mod as they are, such as `Misc\Data\Maps\...` |

- **Art and sounds:** the mod's own folder is searched first, then the shared `Art` and `Audio` folders next to `Mods`.
- **XML files (`DATA:`):** the game's files are searched first, then the mod's `Data` folder. So `DATA:GDI/Units/GDIZoneTrooper.xml` is the game's unit, even if your mod has a file with that name. Only an include with `type="all"` takes your mod's file first.

### From the command line

```bat
EALAModStudio.exe -mod SampleMod
EALAModStudio.exe -mod SampleMod -with civilian -without lowlod
EALAModStudio.exe -map MyMap -set mod=SampleMod
```

| Option | What it does |
| --- | --- |
| `-mod NAME` | Build the mod in `Mods\NAME` |
| `-map NAME` | Build the map with this name |
| `-with STEP,...` | Turn steps on |
| `-without STEP,...` | Turn steps off |
| `-set KEY=VALUE` | Change a setting, such as `gameversion=1.12` |
| `-game FOLDER` | Where the game is, if it is not found |
| `-script FILE` | Use another build script |
| `-help` | List all steps and settings |

Good to know:

- **Errors:** some errors, such as missing art, do not stop a build. The last line says how many there were, and the Error Log tab lists them. The exit code is 1 only if the build failed.
- **Your files are safe:** EALAModStudio only deletes files it made itself. If you changed its copy of a map in `Mods\Maps`, it stops instead of overwriting it. Use `-without copy` to build your copy.
- **Changing the steps:** they are in `defaultscript.cs`, which you can edit. Save yours under another name and use `-script`, or the next update replaces it.
- **Limits:** the path of the SDK folder can have up to 230 characters. Only one build can run in it at a time, and a mod cannot be called `Maps`.

## Using BinaryAssetBuilder by itself

EALAModStudio runs it for you. To run it yourself, name the input file first:

```bat
BinaryAssetBuilder.exe "C:\MyMod\Data\mod.xml" /dr:"C:\MyMod" /sp:"C:\SDK\Schemas\xsd\CnC3Types.xsd" /data:"C:\MyMod;C:\SDK\SageXml" /art:"C:\MyMod\Art" /audio:"C:\MyMod\Audio" /od:"C:\MyMod\Out" /iod:"C:\MyMod\Out" /ls:true
```

| Option | What it does |
| --- | --- |
| `/dr` | Main folder of your XML files |
| `/sp` | The game's main schema file |
| `/data`, `/art`, `/audio` | Where to look for files, separated by `;` |
| `/od`, `/iod` | Folders for the result and for temporary files |
| `/ls:true` | Write files the game can load |
| `/pc:true` | Do not build the game's own files again if their `.manifest` is there |
| `/bcn:LowLOD` | Build the low detail version |
| `/bps:FILE` | Make a patch: only what is different from this stream |
| `/tp:Xbox360` | Build for `Win32`, `Xbox360` or `PlayStation3` (not for Tiberium Wars and Kane's Wrath) |
| `/el:1` | Stop at the first error |
| `/cl:0` | Do not use the caches. To build everything again, delete the output folder as well |
| `/?` | List all options |

The input can also be a `.babproj` project file. The default folders are in `BinaryAssetBuilder.exe.config`, which also says which game the tool is for. There, `{mod}` stands for the folder in `Mods` that the input file is in. Use `/mod:MyMod` to name another one.

## Using BigTool by itself

```bat
BigTool.exe -create -big "C:\MyMod.big" -path "C:\MyMod\Files" -compress
BigTool.exe -big "C:\MyMod.big" -path "C:\Unpacked"
```

The first line packs a folder, the second unpacks a `.big` file. Start it without options to see all of them.

## What is in this repository

| Folder | Contents |
| --- | --- |
| `source` | The programs. `CnC3` has the parts only for Tiberium Wars and Kane's Wrath, `RA3` those for the other three games |
| `generated` | Code for every asset type of each game, made by a rebuilt version of EA's `xsd2cpp`. `StandAlone` has headers for your own projects |
| `props` | Settings for the projects |
| `third_party` | Other people's libraries with their licences: parts of the Xbox 360 SDK, NVIDIA DXT, QuickTime, ANTLR, Mvp.Xml and Roslyn |

The EALayer3 encoder uses code from LAME 3.96. Its licence is in `source/CnC3/External/rwaudiocore/source/lame396/COPYING`.

`BigTool` and the code it uses (`source/BigTool`, `source/BigFile` and `source/RefPack`) are under the GNU General Public License 3. The licences are in `source/BigTool` and `source/RefPack`.

## Credits

Jonathan Wilson ([jonwil](https://github.com/jonwil)) and Encore ([rubinownz111](https://github.com/rubinownz111))
