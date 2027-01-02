# Building Control Map

## What is where

| Folder | Content |
| --- | --- |
| `core/` | The rules. Knows neither Windows nor Fusion. Read `inputs`, `settings`, then `control_map` |
| `extension/` | The Fusion object. `menus.py` is the one list of all actions, conditions and expressions. `Platform.hpp` is all that a new platform has to provide |
| `extension/windows/` | Windows: the keyboard, and the windows of the editor |
| `tests/` | Tests. `tests/fusion/` has a small stand-in for the SDK, so that events are tested without Fusion. `tests/upgrade/` opens an object of an older version with the built extension |
| `tools/` | A program that opens the windows of the editor without Fusion |
| `ci/` | The script that puts the extension into the SDK |
| `example/` | The example that comes with the download |

## Without Fusion, on Linux or a Mac

```bash
make -j test          # all tests
make -j test-safe     # the same with checks for memory errors
make windows          # the windows of the editor as a Windows program, see tools/windows.cpp (needs MinGW)
```

## The extension

GitHub builds it on every push (`.github/workflows/build.yml`). To build it on Windows yourself you need Visual Studio 2022
with *Desktop development with C++*, Git and PowerShell 7:

```powershell
git init sdk
git -C sdk remote add origin https://github.com/SortaCore/MMF2Exts.git
git -C sdk fetch --depth 1 origin 6bdf798e7733806a53fca3a7ac36e6eb6b8db57b
git -C sdk checkout -B master FETCH_HEAD
./ci/assemble.ps1 -Sdk sdk
```

Then open `sdk/DarkEdif/Control Map/Control Map.Windows.vcxproj` and build *Edittime Unicode* (for the editor) and *Runtime
Unicode* (for built games). The files are in `sdk/MFX`.

## Changing actions, conditions and expressions

1. Change the list in `extension/menus.py`.
2. Run `python3 extension/menus.py`. It writes `DarkExt.json`, `MenuIds.hpp` and the links in `Extension.cpp`, and tells you
   which function is missing in `Extension.hpp`.
3. When a version is published, run `python3 extension/menus.py --release` once. From then on every entry keeps its number,
   which the events in people's games refer to.

## What must not change

- **Names of inputs** (`core/inputs.cpp`): they are in people's projects and in the saved files of players. New ones can be added.
- **`settingsStart` and `settingsSize`** in `extension/Common.hpp`: they stay the first two after the header.

## Changing the properties

1. Change the list in `extension/menus.py`, and make `Extension::Version` in `extension/Extension.hpp` one higher. Without that,
   Fusion does not upgrade existing objects, and they break. Other changes don't need a new version.
2. Add an object of the version before to `tests/upgrade/`. GitHub then tests that it keeps its actions
   (`extension/ObjectData.hpp` explains how).
3. Write in the release notes that a project saved with the new version can't be opened with an older one.

## A newer SDK

1. Check that `Properties::VersionFlags` in the SDK's `DarkEdif.hpp` has not changed. If it has, old objects would lose their actions.
2. Change `SDK_VERSION` in the workflow, and the command above. If `ci/assemble.ps1` stops, it says which line of the SDK it no
   longer finds.
3. Open an older project in Fusion before you publish.
