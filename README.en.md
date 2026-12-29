# Pulsium

[Türkçe](README.md)

Pulsium shows the battery level and connection status of your wireless mouse, keyboard, headset and controller in the Windows taskbar, next to the clock.

![Taskbar widget](docs/taskbar.png)

It is a single small `.exe` with no installer, admin rights or extra runtime. It never connects to the internet.

## Supported devices

Requires 64-bit Windows 10 or 11.

Any Bluetooth device that reports its battery to Windows works, whatever the brand. Devices on their own USB receiver need a protocol per brand:

| Type | Supported |
| --- | --- |
| Mice and keyboards | Logitech (Unifying, Bolt, Lightspeed), Razer, SteelSeries, Corsair, ASUS ROG / TUF, HyperX, ATK / VXE / VGN, MCHOSE, Glorious, Pulsar, LAMZU, WLmouse, G-Wolves, VAXEE, Attack Shark, Inphic, AJAZZ, Rapoo, Keychron, Cooler Master, MSI, and many CompX, Rongyuan and Sonix based boards (AULA, Akko, MonsGeek, Epomaker, Redragon) |
| Headsets | Logitech G series, SteelSeries Arctis and Nova, HyperX Cloud, Corsair Void / HS / Virtuoso, Razer BlackShark / Barracuda / Kraken V4, JBL Quantum, Sony INZONE H5 and H9 II, Audeze Maxwell, Jabra Link 380 / 390, Astro A50 Gen 5 |
| Controllers | Xbox, DualSense, DualShock 4, Switch Pro and Joy-Con (Bluetooth), 8BitDo, GameSir |

The [Turkish README](README.md#desteklenen-cihazlar) lists the models. Most of this follows public protocol notes and **has not been tried on every model**. Not supported yet: BlackShark V2 Pro (2020), Logitech G435, G535, G522 and PRO X 2. Over Bluetooth, PlayStation controllers show a level only after Steam or a game has enabled full reports.

## Install

1. Download `pulsium.exe` from [Releases](https://github.com/xiorxd/pulsium/releases). If there is no release yet, [build it](#build).
2. Move it to a permanent folder and run it. The file is unsigned, so SmartScreen may warn you; choose **More info > Run anyway** if you downloaded it from this repository. You can compare its hash with `pulsium.exe.sha256` first.
3. Your devices appear on the taskbar, left of the clock, after a few seconds. A smaller notification icon is also added; Windows may hide it under `^`.
4. The Pulsium window opens at start. Turn on **Start with Windows** under **General** if you want it; at sign-in Pulsium then starts in the background without a window. Closing the window leaves Pulsium running.

## Use

On the taskbar each device has its own symbol and percentage. Red means 20% or below, green with a lightning bolt means charging, and faded means asleep or off with the last known level. The refresh button at the right end reads the devices again. Clicking anything else on the bar does nothing, unless you enable **Open the menu with a right click on the bar** in the settings. Turn the widget off with **Show on taskbar**.

The notification icon shows the lowest battery among connected devices: green above 50%, orange from 21 to 50%, red at 20% or below, blue while charging, grey when no battery level is available.

Click the notification icon, or run `pulsium.exe` again, to open the window. Right-click the icon for a short menu with the device list, **Refresh now** and **Exit**. To keep one device on the icon, select it under **Devices** and choose **This device**. `~` marks an approximate value. If a device is missing, wake it, choose **General > Diagnostic report** and attach the file to an [issue](https://github.com/xiorxd/pulsium/issues). It contains model ids and raw battery replies, no serial numbers or key presses.

The **General** page sets the low battery alert (off, 10, 20, 30%; default 20%) and the refresh interval (1, 5, 15, 30 minutes; default 5). Receivers and Bluetooth connections are picked up within seconds regardless of the interval; while a device behind a receiver is asleep, only that device is checked about every 20 seconds (headsets every 40-60) as long as you are using the PC. The refresh button skips the wait.

### Customize

Everything is set in the Pulsium window. Changes show in the live preview and on the taskbar immediately.

- **Appearance:** percentage, battery, ring, text only or icon only; icon and text size, weight, spacing, position, background
- **Content:** device names, percent sign, charging mark, separators, refresh button, sleeping devices
- **Colors:** simple or by battery level, six colors, low and medium levels
- **Devices:** hide, rename, change the icon, reorder
- **General:** startup, right-click menu, alerts, refresh interval, language, diagnostic report, quitting

The window follows the Windows light or dark theme and runs in its own process, so closing it returns all of its memory.

For ATK, VXE, VGN, Pulsar, LAMZU, MCHOSE and Corsair, Pulsium asks which model is paired with the receiver, so you see the mouse's name instead of the dongle's.

To write the device list to a file:

```powershell
Start-Process .\pulsium.exe -ArgumentList '--list' -RedirectStandardOutput devices.txt -Wait
```

## Uninstall

Turn off **Start with Windows**, choose **Quit** on the same page and delete the file. To remove the settings too:

```powershell
Remove-Item HKCU:\Software\Pulsium -Recurse
```

## Build

On Debian or Ubuntu:

```bash
sudo apt install git make gcc gcc-mingw-w64-x86-64
```

```bash
git clone https://github.com/xiorxd/pulsium.git && cd pulsium && make
```

On Windows, install `git make mingw-w64-ucrt-x86_64-gcc` in an MSYS2 UCRT64 shell and run `make CROSS=`. The output is `build/pulsium.exe`; `make test` runs the tests and `make preview` builds a demo with sample devices.

Protocol sources are credited in the [Turkish README](README.md#teşekkür).

## License

[GNU AGPL v3.0](LICENSE)
