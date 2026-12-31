# Graviteam Tactics Minimap

[![CI](https://github.com/MattFor/graviteam-tactics-minimap/actions/workflows/ci.yml/badge.svg)](https://github.com/MattFor/graviteam-tactics-minimap/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/MattFor/graviteam-tactics-minimap)](https://github.com/MattFor/graviteam-tactics-minimap/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
![|](https://img.shields.io/badge/-6e7681?style=flat)
[![Discord](https://img.shields.io/badge/Discord-5865F2?logo=discord&logoColor=white)](https://discord.gg/T2yNra8A9x)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-FF5E5B?logo=kofi&logoColor=white)](https://ko-fi.com/mattfor)

Mod for Graviteam Tactics and Steel Armor: Blaze of War that shows the battle on a small map in a corner of the screen.

![Four views of the minimap: an attack with the map in the corner, the map from near, a T-34 platoon in Mius-Front, and the options](docs/images/showcase.png)

## Features

- The ground with its slopes, a grid with a scale, and what the camera sees. North is up.
- Friendly vehicles, guns and soldiers, with the direction of each hull and turret.
- Enemy units, only as far as the friendly side sees them. An outline is the last known place.
- The whole battle, or 2000 m, 1000 m or 500 m around the unit in use.
- It has its own page of options: corner, size, range, soldiers and keys.

## Requirements

- Tunisia 1943, Mius-Front or Steel Armor from Steam, on Windows 11 or on Linux with Proton.
- [Graviteam Tactics Modkit](https://github.com/MattFor/graviteam-tactics-modkit) 1.4.0 or later, which loads the mod.

## Install

Run this in the game folder (Steam: Manage, Browse local files). The first zip is the modkit:

```sh
curl -LO https://github.com/MattFor/graviteam-tactics-modkit/releases/latest/download/graviteam-tactics-modkit.zip
curl -LO https://github.com/MattFor/graviteam-tactics-minimap/releases/latest/download/graviteam-tactics-minimap.zip
unzip graviteam-tactics-modkit.zip
unzip graviteam-tactics-minimap.zip
```

On Windows, extract both zips into the game folder and start the game as usual.

Steel Armor needs the two zips with `-steel-armor` in the name.

On Linux, set the Steam launch options to `WINEDLLOVERRIDES="dinput8,dbghelp,x3daudio1_7=n,b" %command%`
for the first start. The modkit saves this setting. Then clear them.

## Usage

| Key      | Action                                                        |
|----------|---------------------------------------------------------------|
| `,`      | Show or hide the map                                          |
| `.`      | The next range: the whole battle, 2000 m, 1000 m, 500 m       |
| `Insert` | Options of all mods. The page `Minimap` has those of this mod |

| Mark            | Meaning                                                                |
|-----------------|------------------------------------------------------------------------|
| Green           | Friendly. A bar is a vehicle or a gun with its turret, a dot a soldier |
| Red             | The other side                                                         |
| Red outline     | An enemy vehicle, heard or seen before, at its last known place        |
| White           | The unit under Direct Control                                          |
| Black           | A wreck                                                                |
| Two white lines | What the camera sees                                                   |

A smaller range follows the unit under Direct Control, or the camera. The map does not show the goals of the battle.

## Building

With CMake and MinGW-w64. For Steel Armor: preset `mingw32`, folder `build32`.

```sh
cmake --preset mingw && cmake --build --preset mingw
cmake --install build --prefix "GAME FOLDER"
tests/battle map    # draws every range into map-0.png to map-3.png; needs the modkit's gtctl on PATH
```

## Removal

Delete `minimap.dll` and `minimap.ini` from `modkit/mods` in the game folder.

## License

MIT, see [LICENSE](LICENSE). By [MattFor](https://github.com/MattFor).

This project is not affiliated with [Graviteam](https://graviteam.com/). It holds no game files.
