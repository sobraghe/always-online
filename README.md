# Always Online

[![Downloads](https://img.shields.io/github/downloads/sobraghe/always-online/total?label=downloads&color=0ab9e6)](https://github.com/sobraghe/always-online/releases/latest)

*[Leggi in italiano](README.it.md)*

A small background module for modded Nintendo Switch consoles that undoes airplane mode, so the console stays reachable. It comes with an optional Ultrahand overlay, **BT Switch**, that turns off Bluetooth only.

## Why it exists

It is meant for consoles with **remote parental controls**, where a parent sets or stops play time from a phone or computer. I built it to go with [PlayGuard](https://github.com/boreale-labs/PlayGuard) by [JigSawFr](https://github.com/JigSawFr), using its remote access (Boréale agent).

Those controls only work while the console is online. A child can turn on airplane mode and take the console offline on purpose, so the parent's commands no longer arrive. Always Online prevents that: within about 10 seconds airplane mode is undone and the console can be reached again.

![Example of a remote control panel: today's time, history and daily limits](docs/panel-example.png)

*Example: my personal web panel, which controls PlayGuard remotely through an MQTT broker (flespi). From left: today's time, play history, daily limits. Demo data; the text is translated here, the panel itself is in Italian. It is not part of this project.*

It is not a parental control by itself: it sets no time limits and blocks no games. It only keeps the connection available to the tool that does. It also cannot help if the router is off, the saved Wi-Fi network is deleted, or someone removes the module from the SD card.

Nintendo's own parental controls help with the saved network: while they are on, [changing or deleting Internet settings always requires the PIN](https://www.nintendo.com/my/support/switch/parentalcontrols/app/index.html). Adding a new network does not.

### Why BT Switch is included

Most of the time, airplane mode is a child's way around the parental controls. But it can also happen with no such intent: a younger sibling turns on another controller and interferes with the game. Airplane mode disconnects that controller, but it also turns off Wi-Fi, and remote control with it.

BT Switch turns off Bluetooth only, so the player is not disturbed and the console stays reachable.

| Installer, dark theme | Installer, light theme |
|---|---|
| ![Installer in the dark theme](docs/installer.png) | ![Installer in the light theme](docs/installer-light.png) |

| Appearance | BT Switch page | BT Switch overlay |
|---|---|---|
| ![Theme and color choices](docs/appearance.png) | ![BT Switch page](docs/bt-switch-page.png) | ![Overlay](docs/overlay.png) |

## What it does

**Always Online**
- Every 10 seconds it checks whether airplane mode is on. If so, it turns Wi-Fi, Bluetooth and NFC back on, along with their saved settings.
- If only Bluetooth is off, it leaves it alone.
- It does not choose or change Wi-Fi networks. If no known network is in range, the console stays offline.

**BT Switch** (optional)
- An overlay that turns Bluetooth off and on without touching Wi-Fi. Useful to keep unwanted controllers from connecting.
- With Bluetooth off, *all* wireless controllers and headphones disconnect. To turn it on again, use attached Joy-Con, the built-in controls of a Switch Lite, or the touch screen.

The two parts are independent: install either one, or both.

## Requirements

- Nintendo Switch with [Atmosphère](https://github.com/Atmosphere-NX/Atmosphere)
- A homebrew launcher, to open the installer
- For BT Switch only: nx-ovlloader and Ultrahand (or Tesla Menu)

## Install

1. Download `Always-Online.nro` from the **Releases** page and copy it to the `switch` folder of the SD card.
2. Open it and choose **Install**, then restart the console.
3. Optional: choose **BT Switch**, then **Install**. No restart needed.

Prefer to do it by hand? Extract `Always-Online-manual.zip` to the root of the SD card and restart. For the overlay, copy `bt-switch.ovl` to `switch/.overlays`.

The installer speaks English, Italian, French, German, Spanish, Portuguese and Dutch. Tap the language button, or press **-**, to change it.

## Use

Tap the buttons on the touch screen, or move with the arrows and press **A**. The letter in the corner of a button is its shortcut.

| I want to | How |
|---|---|
| Turn off Bluetooth only | Ultrahand > BT Switch > **A** on "Bluetooth" |
| Pause Always Online, **for example on a flight** | Open the installer, choose **Pause** (L), then enter the parental controls PIN. To resume, choose **Resume** (L) |
| See what it is doing | Read `config/always-online/status.txt` |
| Check for updates | Open the installer and choose **Updates** (ZR). Turn on **Include betas** (Y) there to also receive betas. From 0.10.0 the installer also tells you at opening if there is a new version, and you choose: now or later |
| Change theme or color | Open the installer and choose **Appearance** (ZL). By default it follows the console theme |
| Uninstall | Open the installer and choose **Uninstall** (X), then restart |

> **On a plane:** pause or uninstall Always Online before the flight. Otherwise airplane mode will not stay on.

### PIN protection

If the console has a parental controls PIN, the installer asks whether that PIN should be required to uninstall Always Online. It is your choice.

Pausing always requires the PIN, so a child cannot do it alone. If the console has no PIN, anyone can pause it. Resuming does not need it.

The PIN only covers the installer: anyone who can reach the files on the SD card can still remove the module, or pause it by creating the empty file `config/always-online/pause.txt`. BT Switch never asks for a PIN.

## If the console does not start

Turn it off, put the SD card in a computer and delete the folder `atmosphere/contents/4200000000A1F0FF`.

## How it works

The module has a 16 KB stack, uses no heap and sleeps between checks. It asks `nifm` whether wireless communication is on, and turns it back on when needed; `set:sys` restores the saved settings and `btm:sys` turns the Bluetooth radio back on.

When BT Switch turns Bluetooth off it leaves a marker file, `config/bt-switch/bluetooth_off.txt`. While it exists, Always Online restores Wi-Fi but not Bluetooth. If Bluetooth turns out to be on again, the module deletes the marker.

It only writes files to the SD card and changes those wireless settings. Of the console's storage, the module only asks for access to the SD card. The module does not connect to any server. The installer connects to GitHub only to look for new versions, on the Updates page and, from 0.10.0, also when it opens: it reads `updates.txt` from this repository and, if you choose to update, downloads the new file and checks its size and SHA-256 before replacing itself. Nothing collects data.

## Build

You need devkitPro (devkitA64, libnx, switch-tools), clang with lld, Python 3 and zip.

```sh
./build.sh
```

The files end up in `build/`. The release files were built with a toolchain assembled from the official newlib, libnx and switch-tools sources. **The default devkitPro settings in `build.sh` have not been tried yet**, so reports are welcome. Code comments are in Italian.

## Disclaimer

Use it at your own risk. This project is not affiliated with Nintendo, nor with the authors of Atmosphère, Ultrahand or the other tools mentioned.

## Thanks to PlayGuard

This project exists because of **[PlayGuard](https://github.com/boreale-labs/PlayGuard)**, the parental controls app for modded Nintendo Switch consoles made by [JigSawFr](https://github.com/JigSawFr) as part of [Boréale](https://boreale.dev/). Time limits, PIN and remote access are its work: Always Online only helps the console stay reachable. If you need parental controls, start there.

Remote access uses [boreale-link](https://github.com/boreale-labs/boreale-link), by the same author. Both are GPLv3.

Always Online is an independent project: it contains no PlayGuard code and is not made or endorsed by its author. Please report Always Online problems here, not to PlayGuard.

## License and credits

[GPLv2](LICENSE). By sobraghe.

- [libtesla](https://github.com/WerWolv/libtesla) by WerWolv (GPLv2), included in `bt-switch/libtesla`
- [stb_truetype](https://github.com/nothings/stb) by Sean Barrett (public domain / MIT)
- [libnx](https://github.com/switchbrew/libnx) by switchbrew and contributors (ISC)
