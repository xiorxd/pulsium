# Pulsium

[Türkçe](README.md)

Pulsium shows the battery level and connection status of your wireless mouse, keyboard, headset and controller in the Windows taskbar, next to the clock.

![Taskbar widget](docs/taskbar.png)

It is a single small `.exe` with no installer, admin rights or extra runtime. It never connects to the internet.

## Supported devices

Requires 64-bit Windows 10 or 11.

| Connection | Devices | Shown |
| --- | --- | --- |
| Bluetooth | Any device that reports its battery to Windows | Percentage, connection |
| Logitech USB receiver (Unifying, Bolt, Lightspeed) | HID++ 2.0 and later | Percentage, charging, connection |
| ATK, VXE, MCHOSE USB receiver | Most mice and several keyboards | Percentage, charging where reported, connection |
| Razer USB receiver | BlackShark V2 HyperSpeed, V2 Pro (2023), V3, V3 Pro, V3 X; Barracuda Pro, X (2022), X Chroma; Kraken V4 | Percentage, charging, connection |
| Xbox Wireless Adapter | Xbox controllers | Approximate level, connection |

ATK, MCHOSE and Razer support follows public protocol notes and has not been tried on every model. Receivers from SteelSeries, Corsair, HyperX and others are **not supported** yet, nor are Razer mice, the BlackShark V2 Pro (2020) or older Logitech devices that use HID++ 1.0. Charging state is not available over Bluetooth.

## Install

1. Download `pulsium.exe` from [Releases](https://github.com/xiorxd/pulsium/releases). If there is no release yet, [build it](#build).
2. Move it to a permanent folder and run it. The file is unsigned, so SmartScreen may warn you; choose **More info > Run anyway** if you downloaded it from this repository. You can compare its hash with `pulsium.exe.sha256` first.
3. Your devices appear on the taskbar, left of the clock, after a few seconds. A smaller notification icon is also added; Windows may hide it under `^`.
4. Click the widget and tick **Start with Windows** if you want it to start automatically.

## Use

On the taskbar each device has its own symbol and percentage. Red means 20% or below, green with `+` means charging, and faded means asleep or off with the last known level. Turn the widget off with **Show on taskbar**.

The notification icon shows the lowest battery among connected devices: green above 50%, orange from 21 to 50%, red at 20% or below, blue while charging, grey when no battery level is available.

Click either one to list every device. Click a device to keep it on the notification icon, or **Show lowest battery** to go back to automatic. `~` marks an approximate value. If a device is missing, wake it, choose **Diagnostic report** and attach the file to an [issue](https://github.com/xiorxd/pulsium/issues). It contains model ids and raw battery replies, no serial numbers or key presses.

The same menu sets the low battery alert (off, 10, 20, 30%; default 20%) and the refresh interval (1, 5, 15, 30 minutes; default 5). Receivers and Bluetooth connections are picked up within seconds regardless of the interval; a device switching on or off behind a receiver shows at the next refresh.

To write the device list to a file:

```powershell
Start-Process .\pulsium.exe -ArgumentList '--list' -RedirectStandardOutput devices.txt -Wait
```

## Uninstall

Untick **Start with Windows**, choose **Exit** and delete the file. To remove the settings too:

```powershell
Remove-Item HKCU:\Software\Pulsium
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
