<div align="center">

<img src="images/lucia.png" width="88" alt="Lucia"> <img src="images/jason.png" width="88" alt="Jason">

# VI-Presence

**Discord Rich Presence for GTA VI.**

Shows your friends what you're up to in Leonida: the mission you're on, whether you're driving, flying or sailing,
your wanted stars, and whether you're playing as Jason or Lucia.
It's one small DLL with no other mods needed.

[**Download**](https://github.com/IkBrian/VI-Presence/releases/latest) ·
[Install](#install) ·
[What it shows](#what-it-shows) ·
[Build from source](#build-from-source)

[![Release](https://img.shields.io/github/v/release/IkBrian/VI-Presence?style=flat-square&color=c9349b&label=release)](https://github.com/IkBrian/VI-Presence/releases/latest)
[![License](https://img.shields.io/github/license/IkBrian/VI-Presence?style=flat-square&color=ff9b55)](LICENSE)
![C++](https://img.shields.io/badge/C++-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Discord](https://img.shields.io/badge/Discord_RPC-5865F2?style=flat-square&logo=discord&logoColor=white)

<img src="docs/preview-lucia.png" width="420" alt="Driving through Leonida, playing as Lucia with three wanted stars">
<img src="docs/preview-sailing.png" width="420" alt="Sailing through Leonida, playing as Jason with six wanted stars">
<img src="docs/preview-flying.png" width="420" alt="Flying through Leonida, playing as Lucia">
<img src="docs/preview-jason.png" width="420" alt="Mission: Credit Check, playing as Jason">

<sub>Preview mockups of the Discord card.</sub>

</div>

> [!IMPORTANT]
> The live game info (character, missions, vehicle and wanted level) needs the Xbox Series ("Scarlett") build **1.0.2.1**. On any other
> build, VI-Presence still shows that you're playing GTA VI, with a timer.
>
> It works with any runner that runs this build and can load a DLL into the game.

## Install

1. Download `VI-Presence.dll` from the [latest release](https://github.com/IkBrian/VI-Presence/releases/latest).
2. Put it in the `mods` folder next to VODKA: `VODKA\mods\VI-Presence.dll`.
3. Have the **Discord desktop app** open, with *Settings → Activity Privacy → Share your detected activities* on.
4. Start the game through VODKA as usual. Your status appears within a few seconds.

To remove it, close the game and delete `VI-Presence.dll` from the `mods` folder.

## What it shows

| In the game | Line 2 | Line 3 | Corner icon |
| --- | --- | --- | --- |
| Main menu / loading | In the main menu | | |
| Free roam, on foot | Exploring Leonida | Playing as Jason / Lucia | Jason / Lucia |
| In a car, bike or quad | Driving through Leonida | Playing as Jason / Lucia | Jason / Lucia |
| In a plane, helicopter or blimp | Flying through Leonida | Playing as Jason / Lucia | Jason / Lucia |
| In a boat or canoe | Sailing through Leonida | Playing as Jason / Lucia | Jason / Lucia |
| Wanted | *(as above)* | Playing as Lucia · ★★★ | Jason / Lucia |
| Mission | Mission: *name* | Playing as Jason / Lucia | Jason / Lucia |

- **Character switch:** the status and icon follow you within about 2 seconds of switching between Jason and Lucia.
- **Wanted stars:** while you're wanted, line 3 shows one ★ per star. They go away when you lose the cops.
- **Mission names:** 105 story missions are known by name. Any other mission shows as *On a mission*.
- **Timer:** counts from when you started the game.
- **Closing:** your status clears as soon as you close the game.

## Safe by design

- **Read-only:** it only reads game memory. It never writes to the game, hooks it or calls game code.
- **Checked reads:** it only uses its game addresses when the game file is exactly build 1.0.2.1, and every read is
  guarded so a bad address can't crash the game. For the character and mission reads it also checks that the game's
  own instructions are exactly as expected. If anything doesn't match, it falls back to the basic presence.
- **Local only:** it talks to Discord through the Discord app on your PC. It has no internet code of its own and
  collects nothing.
- **Logging:** a log is written to `mods\VI-Presence.log`.

## Build from source

You need Visual Studio (or the Build Tools) with the **C++ desktop** workload.

```bat
build.bat
```

This creates `VI-Presence.dll`. To install it straight into VODKA, set `VODKA_DIR` first:

```bat
set VODKA_DIR=C:\Games\VODKA
build.bat
```

All the text, images and the Discord app ID are settings at the top of [`VI-Presence.cpp`](VI-Presence.cpp).
Mission titles live in [`missions.h`](missions.h).

## Credits

- Game memory research and the mission list come from **[VISE](https://github.com/letilav0/VISE)** (MIT). See
  [`THIRD_PARTY_NOTICES.txt`](THIRD_PARTY_NOTICES.txt).
- Made by **[IkBrian](https://github.com/IkBrian)**. Also see **[VI Trainer](https://github.com/IkBrian/VI-Trainer)**.

<sub>VI-Presence is a fan project and isn't affiliated with Rockstar Games or Take-Two Interactive. Grand Theft Auto,
GTA VI and the character art are trademarks and © of Rockstar Games.</sub>

## License

[MIT](LICENSE)

<sub>PortWatch verification: portwatch-verify-m6642jpaqcep</sub>
