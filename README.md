# Agent Console 7″

**English** · [简体中文](README.zh-CN.md)  |  [Build with TuyaOpen](docs/build-with-tuyaopen.md) · [Image gallery · PDF](docs/console-gallery.pdf) · [Build guide](hardware/guides/Agent-Console-7-Guide.en.pdf) · [Hardware files](hardware/) · [Software demo](docs/demo.md)

A desktop voice assistant built with **TuyaOpen and Raspberry Pi Zero 2 W**. Talk to a little duck on a 7-inch touchscreen, ask about tomorrow’s weather or watch it set a timer on a simulated oven. The duck’s beak moves with the reply audio.

[![Desk view of the 7-inch console with the duck assistant and a single USB-C cable](docs/screenshots/console.jpg)](hardware/images/console.png)

## Build your own

Start with the [27-page illustrated guide](hardware/guides/Agent-Console-7-Guide.en.pdf). Compare six filament palettes on [page 4](hardware/guides/Agent-Console-7-Guide.en.pdf#page=4) before choosing your print plates. The part IDs match the workbook and assembly drawings.

| What you need | English | 简体中文 |
| --- | --- | --- |
| Printing, wiring and assembly | [Guide · PDF](hardware/guides/Agent-Console-7-Guide.en.pdf) | [装配手册 · PDF](hardware/guides/Agent-Console-7-Guide.zh.pdf) |
| Parts, pictures and order quantities | [BOM · XLSX](hardware/bom/Agent-Console-7-BOM.en.xlsx) | [图文物料清单 · XLSX](hardware/bom/Agent-Console-7-BOM.zh.xlsx) |
| Plate selection and CAD files | [Hardware index](hardware/README.md) | [硬件目录](hardware/README.zh-CN.md) |

**HW 1.2** puts the ports and panel on the right as you face the screen. For an HW 1.1 build, [reprint only P02](hardware/print/AC07_P2S_020_P02_Only.3mf) and follow the [orientation drawing](hardware/images/orientation.en.png).

1. **Print seven parts.** In the [0.20 mm Bambu Studio project](hardware/print/P2S_Stop_020.3mf), select plates **1, 2, 3 and 5** plus one side panel. Choose **4 · P04A** for Ethernet, USB or other peripheral cables, or **6 · P04B** to close the side opening. Both options route USB-C power out the back of the stand.
2. **Prepare the Pi.** Write the official Raspberry Pi OS (64-bit) desktop image to a 32 GB microSD card. Insert the card, fit the optional [H01 heatsink kit](hardware/README.md#optional-heatsink) and dock the Pi on the Waveshare Zero-DISP-7A. See pages 10–12.
3. **Route the cables before closing the frame.** USB-C power, the four-pin speaker extension and the optional two-pin fan lead pass through the centre of the stand. Only USB-C exits at the back. See pages 14–16.

![Exploded view and cable routing for power, the speaker and the optional fan](hardware/images/assembly.en.png)

[Wired assembly · STEP ZIP](hardware/cad/AC07_Wired_Assembly.step.zip) · [Individual STEP parts](hardware/cad/) · [Printable STLs](hardware/stl/) · [CAD scripts](hardware/cad/source/)

## Pine and ivory

Four clips hold the display in an ivory frame. A pine-green ribbed stand sets the screen at 45° and houses one 8 Ω, 5 W speaker. The speaker and cable restraint lift out with the bottom lid.

![Pine and ivory console from the front, side and rear, showing the 45-degree stand and cable exit](hardware/images/profile.en.png)

## Meet the assistant

Hold the red microphone button to talk and release it to send. Tap the duck to wake it, change its outfit or switch to the particle orb in Settings. The 1024 × 600 LVGL interface also supports touch controls, streaming captions and multiple languages.

| Voice and weather | The duck at the controls |
| --- | --- |
| ![The duck listens as the input meter fills next to the microphone](docs/screenshots/voice.jpg) | ![The duck sets the volume to 80% in Settings](docs/screenshots/volume.jpg) |
| Hold the microphone and speak. | “Turn the volume up to 80%.” |
| ![Hourly temperatures and precipitation on the weather screen](docs/screenshots/weather.jpg) | ![The duck sets the simulated oven to 175°C](docs/screenshots/oven.jpg) |
| “Will it rain this afternoon?” | “Set the simulated oven to 175 degrees.” |

[Full-size screenshots](docs/screenshots/) · [Explore the weather display](docs/weather.en.md) · [Touch controls, MCP tools and tests](docs/demo.md)

## Build with TuyaOpen

Open the project in **TuyaOpen IDE** for VS Code or Cursor. The IDE manages the SDK, builds the application on your computer and deploys it to the Raspberry Pi over SSH. Follow the logs in the same editor.

[![TuyaOpen IDE Home with the Open Project button on the right](docs/tuyaopen/ide-home.png)](docs/build-with-tuyaopen.md)

[Explore the IDE on Raspberry Pi](docs/build-with-tuyaopen.md) · [Install the extension](https://tuyaopen.ai/docs/ide/install) · [Learn more](https://tuyaopen.ai/tuyaopen-ide)

<details>
<summary>Build from the SDK terminal</summary>

After selecting the Raspberry Pi profile, start at the repository root.

```sh
cd source/embedded
tos.py build
```

For an ARM64 cross-build with Docker, run `TUYAOPEN_SDK=/path/to/TuyaOpenSDK tools/pi_cross/build.sh` from the repository root. See [the build script](tools/pi_cross/build.sh) and [firmware sources](source/embedded/). The desktop OS image and the console application are separate installs.

</details>
