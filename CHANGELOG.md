# Changelog

Newest first. Everything applies to all five games unless a game is named.

**After updating:** delete your old output, session cache and build cache once. Otherwise files built with the old bugs are reused.

## Latest

**Building**
- Cleanup only removes files the builder made. It could delete your own files when no output folder was set.
- An interrupted build or an empty or damaged cache file no longer breaks later builds or leaves wrong data behind.
- A locked `.bin` during a patch build no longer leaves old data in the output.
- A stream whose XML file is missing, or a named reference stream that was not built, now stops the build. Some gave an empty or incomplete stream without a word.
- `/el:1` (stop on errors) also stops on missing files in TW and KW, as it already did in the later games.
- Building works in folders with `#` or `%` in their name.
- A file that is included first and needed as its own stream later is now built.
- `StreamReference` works without a `ReferenceManifest` (RA3, Uprising, TT).
- Manifests no longer list weak references, same as the games' own files (RA3, Uprising, TT).

**XML**
- Inheritance: a child's text replaces the parent's instead of being added to it, nothing is applied twice, and circular inheritance gives an error.
- `+FLAG` and `-FLAG` match whole flag names, and flag lists can span several lines.
- Schema errors show the line number (RA3, Uprising, TT). It was always "line 0".
- Errors in includes, tags, `xi:include`, expressions and textures name the file and say what is wrong, instead of a .NET stack trace or no name at all.
- `override="1"` on a define works the same as `override="true"`.
- A define with `;` in its value no longer breaks the session cache (RA3, Uprising, TT).
- TT: fixed the type hash of `ObjectSchmevaEventType`, which did not match the game.

**Art**
- Slow fades and movements are no longer flattened by animation compression.
- Meshes with missing data or more than 256 bones, and animations with bad frame ranges, give a clear error.
- Xbox 360: volume textures and DDS files keep the right pixels and format.

**Audio**
- Some valid WAV and AIFF files that the last update rejected import again.
- Damaged sound files give a useful error instead of "No Error" or a crash.
- Fixed a memory overrun in the EALayer3 decoder (TW, KW).
- Path music event IDs and the length of looped sounds are correct.

**Build scripts and licences**
- Fixed `--clean`, `--debug`, `--assembly` and `-PackageRelease`.
- An interrupted download can always be continued. Its state file could be cut off and stop the setup.
- Added the missing LAME licence text.
- The README covers all five games and explains how to use the tool.

## 28 December 2026: EA's own bugs

EA's tools had many bugs, which the source had kept on purpose. This update fixes the known ones.

- **Building:** damaged manifests give an error instead of a crash, names with the same hash are no longer mixed up, and reference counts are right.
- **XML:** `ALL -FLAG` works, and removing a flag that was not set no longer turns it on.
- **Animation:** compression no longer drops keys it needs.
- **Textures:** fixed HDR images, Xbox 360 volume textures and crashes on bad DDS files.
- **Audio:** many fixes for memory leaks, crashes on damaged files and wrong output. PS3 data has the right byte order.

## 27 December 2026

- Meshes use the same blend index type as EA's tool (TW, KW).
- A stream's `.bin`, `.imp` and `.relo` files are checked and rewritten together, so a stale one is never kept.
- TT: fixed audio mixers, unlock ID checks and reading of the game's manifests.
- Fixed a memory leak in the EALayer3 encoder (TW, KW).
- Setup and build now notice missing Xbox 360 SDK files.

## 25-26 December 2026: all five games

- Added the tools for Kane's Wrath, Uprising and Tiberian Twilight. Before this there were only Tiberium Wars and Red Alert 3.
- EALayer3 audio encoding works again. EA had removed it from the released SDKs, so it was rebuilt on LAME 3.96.

## 22-23 December 2026: first release

- Source of BinaryAssetBuilder for Tiberium Wars and Red Alert 3, rebuilt to match EA's released tools.
- Generated `SageBinaryData` code for all five games. Kane's Wrath got its correct type hashes a day later.
- `build.ps1` downloads everything it needs and builds the tools. It was then fixed for PCs with unusual Python installs or Windows certificate errors.
