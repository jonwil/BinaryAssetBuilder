# Changelog

What changed and why, newest first. It applies to all five games unless a game is named.

## 1 January 2027: mod folders and BigTool

These are new features, not fixes. EA's tools did not have them.

**New**

- **A mod can have all its files in its own folder.** Put art in `Mods\MyMod\Art`, sounds in `Mods\MyMod\Audio` and XML files in `Mods\MyMod\Data`. They used to be found only in the SDK's shared folders, which still work.
- **Other files go into the mod too.** Everything in `Mods\MyMod\Misc` or `Mods\MyMod\Additional` is put into the `.big` file as it is.
- **BigTool replaces MakeBig.** It makes `.big` files the way EA did, with EA's compression, so mods are smaller. It can also unpack them. To get a `.big` file without compression, uncheck "Compress Big File".

**Good to know**

- Your mods build as before. The one difference: if the same art or sound is in both the mod's own folder and the shared one, the mod's own is now used.
- `DATA:` still finds the game's XML files first, so a mod can have files with the same names.
- If your own batch files use `MakeBig.exe`, keep the one you have. BigTool has other options.

## 31 December 2026: one tool for all games

The source is now easy to build, the tools are much faster, and all five games use the same programs.

**When you update**

1. Install the .NET Desktop Runtime 9 or newer (the x86 version).
2. Copy everything from `out\<Game>` into your Mod SDK folder, not only the `Tools` folder.
3. Delete your old build output and caches once. They can still contain mistakes from the old version.

**New**

- **Visual Studio 2022 and .NET 9.** Open `BinaryAssetBuilder.sln` and build. There are no scripts to run and nothing to download any more.
- **EALAModStudio for all five games.** It builds and installs a mod or map with one click or one command. It replaces `BuildMod.bat`, `BuildMap.bat` and `BuildModCivAsset.bat`.
- **AssetResolver and MakeBig** work for all five games too.
- **Tiberium Wars and Kane's Wrath** can now do what the tools of the later games could, such as reusing finished work and building from project files.
- **Clear results.** The last line of a build says how many errors and warnings there were.

**Faster**

- The sample mod builds in about 2 seconds for Tiberium Wars and 4 for Red Alert 3, on a PC with 12 cores. After a small change it takes 1 to 1.5 seconds.
- The tools now use all processor cores and only build what changed.

**Fixed**

- Your own files are safe. EALAModStudio only deletes files it made itself.
- A mod or map is installed completely or not at all. Stopping a build no longer leaves half a mod behind.
- More changes are noticed, for example in schemas and inherited XML files. They used to be missed, and the old version stayed in the mod.
- Damaged caches and output files are made again. They used to stop the build.
- Red Alert 3, Uprising and Tiberian Twilight: the medium and low detail versions of a mod now use the right art.
- Red Alert 3, Uprising and Tiberian Twilight: building a mod no longer overwrites the game's own manifests in `BuiltMods\SageXml`. If yours may be damaged, delete them. EALAModStudio takes new ones from the game.
- DXT1 textures look slightly better, because NVIDIA's library often picked the worse way to compress them.
- Textures of 4096x4096 pixels no longer run out of memory (on 64-bit Windows).
- Folders with long paths or non-English names work.
- The `/gui` window no longer freezes or crashes.

## 29 December 2026: more fixes

- Cleaning up no longer deletes files that the tool did not make.
- An interrupted build no longer breaks the next one.
- If a main XML file is missing, the build stops and says so. Some builds used to finish with parts missing.
- Error messages name the file and say what is wrong.
- XML: fixed inheritance, flag lists and defines that gave wrong values.
- Slow movements and fades in animations are no longer lost.
- Sounds: some valid WAV and AIFF files were rejected, and looped sounds had the wrong length.
- Tiberian Twilight: fixed the ID of one asset type (`ObjectSchmevaEventType`), which did not match the game.

## 28 December 2026: EA's own bugs

EA's tools had many bugs, and the first versions here had copied them on purpose. This update fixed the known ones.

- Damaged files give an error message instead of a crash.
- Two assets whose names have the same hash are no longer mixed up.
- XML: adding and removing flags works as written.
- Animations keep all the movement they need.
- Fixed HDR textures, Xbox 360 textures and broken DDS files.
- Sounds: fixed crashes, memory leaks and wrong output.

## 27 December 2026

- Tiberium Wars and Kane's Wrath: meshes are stored the same way as by EA's tool.
- Tiberian Twilight: fixed audio mixers, unlocks and reading the game's own files.
- Old and new output files are no longer mixed.

## 25-26 December 2026: all five games

- Added Kane's Wrath, Uprising and Tiberian Twilight. EA never released a Mod SDK for these.
- EALayer3 sound encoding works again. EA had removed it from the released tools.

## 22-23 December 2026: first release

- The source of BinaryAssetBuilder for Tiberium Wars and Red Alert 3, rebuilt to match EA's released tools.
