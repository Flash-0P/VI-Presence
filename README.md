<div align="center">

<img src="images/lucia.png" width="88" alt="Lucia"> <img src="images/jason.png" width="88" alt="Jason">

# VI-Presence

**Discord Rich Presence for GTA VI.**

Shows your friends what you're up to in Leonida: the mission you're on, whether you're driving, flying or sailing,
your wanted stars, and whether you're playing as Jason or Lucia. You choose what your status shows.
It's one small DLL with no other mods needed.

[**Download**](https://github.com/IkBrian/VI-Presence/releases/latest) ·
[Install](#install) ·
[What it shows](#what-it-shows) ·
[Settings](#settings) ·
[Coming soon](#coming-soon) ·
[More mods](#more-gta-vi-mods)

[![Release](https://img.shields.io/github/v/release/IkBrian/VI-Presence?style=flat-square&color=c9349b&label=release)](https://github.com/IkBrian/VI-Presence/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/IkBrian/VI-Presence/total?style=flat-square&color=8e2a8c)](https://github.com/IkBrian/VI-Presence/releases)
[![License](https://img.shields.io/github/license/IkBrian/VI-Presence?style=flat-square&color=ff9b55)](LICENSE)
![C++](https://img.shields.io/badge/C++-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Discord](https://img.shields.io/badge/Discord_RPC-5865F2?style=flat-square&logo=discord&logoColor=white)

<img src="docs/modpage/banner.png" width="720" alt="VI-Presence: Discord Rich Presence for GTA VI">

<img src="docs/preview-lucia.png" width="270" alt="Driving through Leonida, playing as Lucia with three wanted stars">
<img src="docs/preview-sailing.png" width="270" alt="Sailing through Leonida, playing as Jason with six wanted stars">
<img src="docs/preview-flying.png" width="270" alt="Flying through Leonida, playing as Lucia">
<img src="docs/preview-time-exploring.png" width="270" alt="Exploring Leonida at 14:05, playing as Jason">
<img src="docs/preview-time-mission.png" width="270" alt="Mission: Credit Check at 10:15, playing as Jason">
<img src="docs/preview-time-mission-wanted.png" width="270" alt="Mission: Bird in the Hand, playing as Lucia at 11:40 PM with four wanted stars">
<img src="docs/preview-time-sailing.png" width="270" alt="Sailing through Leonida, 6:15 AM with two wanted stars">
<img src="docs/preview-time-flying.png" width="270" alt="Flying through Leonida at 19:30, Sunset flight with the crew">
<img src="docs/preview-time-driving.png" width="270" alt="Driving through Leonida, Late night cruise at 02:47">

<sub>Preview mockups of the Discord card: the defaults on top, then a few ways to <a href="#settings">set it up</a> with the in-game time and your own text.</sub>

</div>

> [!IMPORTANT]
> The live game info (character, missions, vehicle, wanted level and clock) needs the Xbox Series ("Scarlett") build **1.0.2.1**. On any other
> build, VI-Presence still shows that you're playing GTA VI, with a timer.
>
> It works with any runner that runs this build and can load a DLL into the game.

## Install

1. Download `VI-Presence.dll` from the [latest release](https://github.com/IkBrian/VI-Presence/releases/latest).
2. Put it in your runner's `mods` folder.
3. Have the **Discord desktop app** open, with *Settings → Activity Privacy → Share your detected activities* on.
4. Start the game as usual. Your status appears within a few seconds.

To remove it, close the game and delete `VI-Presence.dll` (and `VI-Presence.ini`, if you like) from the `mods` folder.

## What it shows

With the default settings:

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
- **Button:** your card has a *Get VI-Presence* button. Other people see it, you don't (that's how Discord works).
- **Closing:** your status clears as soon as you close the game.

## Settings

You can change what your status shows, and you don't need to restart the game for it.

### How to change a setting

1. Start the game once with VI-Presence installed. It creates **`VI-Presence.ini`** in your `mods` folder, next to the DLL.
2. Open `VI-Presence.ini` with Notepad (right-click → *Open with* → *Notepad*).
3. Change the text after the `=` on the line you want. Lines starting with `;` are notes and are ignored.
4. Save the file (Ctrl+S). Your Discord status changes within a few seconds, even while you're playing.

To go back to the defaults, delete `VI-Presence.ini`. A fresh one is created the next time the game starts.

### What lines 2 and 3 can show

Set `Line2` and `Line3` to one or more of these parts, joined with `+`:

| Part | Shows |
| --- | --- |
| `activity` | Exploring / Driving / Flying / Sailing through Leonida, or the mission you're on |
| `character` | Playing as Jason / Playing as Lucia |
| `stars` | Your wanted stars, e.g. ★★★ (nothing while you're not wanted) |
| `time` | The in-game clock, e.g. 14:05 (or 2:05 PM with `TimeFormat=12h`) |
| anything else | Your own text, shown exactly as you typed it |

Leave a line empty (`Line3=`) to hide it.

<table>
<tr>
<td align="center"><img src="docs/example-time.png" width="270" alt="Exploring Leonida, then 14:05 and two wanted stars"></td>
<td align="center"><img src="docs/example-custom.png" width="270" alt="Driving through Leonida at 9:30 PM, then Cruising with the crew"></td>
<td align="center"><img src="docs/example-button.png" width="270" alt="Driving through Leonida with the Get VI-Presence button under the card"></td>
</tr>
<tr>
<td><b>Clock instead of character</b><br><code>Line3=time+stars</code></td>
<td><b>Your own text, 12-hour clock</b><br><code>Line2=activity+time</code><br><code>Line3=Cruising with the crew</code><br><code>TimeFormat=12h</code></td>
<td><b>What your friends see</b><br>The default card with the<br><i>Get VI-Presence</i> button</td>
</tr>
</table>

More ideas:

- `Line3=character` hides your wanted stars.
- `Line3=character+time` shows *Playing as Lucia · 14:05*.
- `Line2=activity+stars` puts the stars next to what you're doing.

### The default settings

This is the `VI-Presence.ini` you get on first run (the notes are left out here):

```ini
[Lines]
Line2=activity
Line3=character+stars
Separator=" · "
TimeFormat=24h

[Text]
MenuText=In the main menu
MissionFormat=Mission: %s
MissionText=On a mission
ExploringText=Exploring Leonida
DrivingText=Driving through Leonida
FlyingText=Flying through Leonida
SailingText=Sailing through Leonida
JasonText=Playing as Jason
LuciaText=Playing as Lucia
StarText=★

[Buttons]
Button1Label=Get VI-Presence
Button1Url=https://github.com/IkBrian/VI-Presence
Button2Label=
Button2Url=
```

- **`Separator`** goes between joined parts. Keep the quotes if it starts or ends with a space.
- **`[Text]`** has every message, so you can reword anything. In `MissionFormat`, `%s` is the mission name.
- **`[Buttons]`** sets up to two buttons. The URL must start with `https://`. To remove the *Get VI-Presence* button,
  leave its label empty: `Button1Label=`.

## Coming soon

- **Region names:** *Exploring Vice City* or *Driving through Hamlet* instead of *Leonida*.
- **Weather:** a `weather` part for your status, e.g. *Sunny* or *Thunderstorm*.
- **Story progression:** a part that shows how far you are in the story.

## Safe by design

- **Read-only:** it only reads game memory. It never writes to the game, hooks it or calls game code.
- **Checked reads:** it only uses its game addresses when the game file is exactly build 1.0.2.1, and every read is
  guarded so a bad address can't crash the game. For the character, mission and clock reads it also checks that the game's
  own instructions are exactly as expected. If anything doesn't match, it falls back to the basic presence.
- **Local only:** it talks to Discord through the Discord app on your PC. It has no internet code of its own and
  collects nothing.
- **Logging:** a log is written to `mods\VI-Presence.log`.

## Build from source

You need Visual Studio (or the Build Tools) with the **C++ desktop** workload.

```bat
build.bat
```

This creates `VI-Presence.dll`. To also copy it into a runner's `mods` folder, set `VODKA_DIR` to the runner's folder first:

```bat
set VODKA_DIR=C:\Games\YourRunner
build.bat
```

The default settings, the images and the Discord app ID are at the top of [`VI-Presence.cpp`](VI-Presence.cpp).
Mission titles live in [`missions.h`](missions.h).

## More GTA VI mods

All free, open source and made to work together on game build 1.0.2.1.

<table>
<tr>
<td align="center" width="33%" valign="top">
<a href="https://github.com/IkBrian/VI-Trainer"><img src="https://raw.githubusercontent.com/IkBrian/VI-Trainer/main/docs/store/icon.png" width="80" alt="VI Trainer icon"><br><b>VI Trainer</b></a><br>
<sub>God mode, noclip, 329 vehicles, 106 weapons, a gravity gun and teleports</sub><br><sub><a href="https://github.com/IkBrian/VI-Trainer/releases/latest">Download</a></sub>
</td>
<td align="center" width="33%" valign="top">
<a href="https://github.com/IkBrian/VI-Presence"><img src="docs/modpage/icon.png" width="80" alt="VI-Presence icon"><br><b>VI-Presence</b></a><br>
<sub>Discord Rich Presence: your mission, vehicle, wanted stars and character</sub><br><sub><i>you're here</i></sub>
</td>
<td align="center" width="33%" valign="top">
<a href="https://github.com/IkBrian/VI-CopBlips"><img src="https://raw.githubusercontent.com/IkBrian/VI-CopBlips/main/docs/modpage/icon.png" width="80" alt="VI-CopBlips icon"><br><b>VI-CopBlips</b></a><br>
<sub>Red and blue flashing cop dots back on the minimap</sub><br><sub><a href="https://github.com/IkBrian/VI-CopBlips/releases/latest">Download</a></sub>
</td>
</tr>
</table>

## Credits

- Game memory research and the mission list come from **[VISE](https://github.com/letilav0/VISE)** (MIT). See
  [`THIRD_PARTY_NOTICES.txt`](THIRD_PARTY_NOTICES.txt).
- Made by **[IkBrian](https://github.com/IkBrian)**.

<sub>VI-Presence is a fan project and isn't affiliated with Rockstar Games or Take-Two Interactive. Grand Theft Auto,
GTA VI and the character art are trademarks and © of Rockstar Games.</sub>

## License

[MIT](LICENSE)

<sub>PortWatch verification: portwatch-verify-m6642jpaqcep</sub>
