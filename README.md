# VI-Presence

Discord Rich Presence for GTA VI on the **VODKA** runner. It's a single DLL and needs no other mods.

```
Grand Theft Auto VI
Playing as Lucia          (Jason/Lucia icon in the corner, switches with you)
Mission: Credit Check     (or "Exploring Vice City")
```

## Install

1. Download `VI-Presence.dll` from [Releases](../../releases).
2. Put it in the `mods` folder next to `vodka.exe`.
3. Start the game with the Discord desktop app open. Activity sharing must be on.

## What it shows

| When | Status |
|---|---|
| Main menu / loading | In the main menu |
| In game | Playing as Jason / Lucia, with a character icon |
| Free roam | Exploring *city* (Leonida when the zone isn't known) |
| Mission | Mission: *title* (On a mission for missions not in the list) |

Character, mission and zone only work on game build **1.0.2.1**. On other builds the mod shows the basic presence. It only reads game memory, and every read is checked first. It never writes to the game.

A log is written to `mods\VI-Presence.log`.

## Build

Needs Visual Studio Build Tools (C++). Edit the settings at the top of `VI-Presence.cpp`, then run `build.bat`.
Paths in `build.bat` point to the author's PC, so adjust them.

## Credits

Game memory research and the mission table come from [VISE](https://github.com/letilav0/VISE) (MIT); see `THIRD_PARTY_NOTICES.txt`.
Not affiliated with Rockstar Games. Character art © Rockstar Games.
