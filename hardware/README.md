# Agent Console 7″ · Hardware

[Project home](../README.md) · **English** · [简体中文](README.zh-CN.md) · [Image gallery · PDF](../docs/console-gallery.pdf) · [Build with TuyaOpen](../docs/build-with-tuyaopen.md)

**HW 1.1** pairs the Waveshare Zero-DISP-7A with a Raspberry Pi Zero 2 W. The four-clip frame has stops to limit travel. Inside the 45° ribbed stand, two bars hold a single speaker on silicone pads. The aluminium heatsink and 5 V fan are independent options.

![Front, side and cable exit views in pine and ivory](images/profile.en.png)

## Choose your files

| Task | Files | Where to start |
| --- | --- | --- |
| Follow the assembly | [English PDF](guides/Agent-Console-7-Guide.en.pdf) · [中文 PDF](guides/Agent-Console-7-Guide.zh.pdf) | Page 2 has a clickable contents page. Page 21 shows how to open the case. |
| Order parts | [English XLSX](bom/Agent-Console-7-BOM.en.xlsx) · [中文 XLSX](bom/Agent-Console-7-BOM.zh.xlsx) | Set the number of consoles, heatsink, fan and feet. Each speaker includes its lead. |
| Print with Bambu Studio | [P2S 0.20 mm](print/P2S_Stop_020.3mf) · [P2S 0.24 mm](print/P2S_Stop_024.3mf) | Pick one project and keep the saved part orientations. |
| Use a different slicer | [STL parts](stl/) · [Optional test pieces](print/samples/) | Import in millimetres. Print P06 twice. |
| Inspect or modify | [Wired assembly · ZIP](cad/AC07_Wired_Assembly.step.zip) · [Individual STEP files](cad/) · [Clip section](cad/Stop_Section.step) | Unzip the assembly before importing it. |

## Select five plates

Open the **0.20 mm** project and select **3, 4, 5, 6 and 7**. The P2S estimate is **336 g of PETG and 14 h 07 min** with a 0.4 mm nozzle, four walls and 15% infill. Re-slice for your own printer and material.

| Plate | ID | Part | Qty | Colour |
| --- | --- | --- | ---: | --- |
| 3 | P01 | [Front frame](stl/01_SnapFrame.stl) | 1 | Ivory |
| 4 | P02 | [Rear shell with clip stops](stl/02_SnapRear_Stop.stl) | 1 | Ivory |
| 5 | P03 | [Ribbed stand](stl/03_RibBase.stl) | 1 | Pine |
| 6 | P04A | [Cable panel](stl/04_CableGuide.stl) | 1 | Charcoal |
| 7 | P05 | [Lid with speaker cradle](stl/05_BottomLid.stl) | 1 | Pine |
| 7 | P06 | [Speaker retaining bar](stl/06_SpeakerClamp.stl) | 2 | Pine |

- Plates **1–2** are optional samples for the clips, cable exit and screw fit.
- For a [solid side panel](stl/04B_FlushPanel.stl), select **8 instead of 6**.
- Plates **9–14** contain alternative screw-fastened shells. Skip them for this build.

## Prepare the bench

1. **System card · page 8.** Back up the 32 GB microSD card before writing it. In [Raspberry Pi Imager](https://www.raspberrypi.com/software/), choose Zero 2 W and [Raspberry Pi OS (64-bit) with desktop](https://www.raspberrypi.com/software/operating-systems/). Write, verify and safely eject. With the power off, insert the card into the Pi before docking it. Use a board without a fitted GPIO header.
2. **Power · page 3.** Use the USB-C port rated **5 V / 3 A** with a cable rated for at least 3 A. Leave the adapter’s 5 V / 2 A USB-A port free. Follow the [display’s power requirements](https://www.waveshare.com/wiki/Zero-DISP-7A#Electrical_Parameters). This build uses 5 V and assumes no higher-voltage PD negotiation.
3. **Fasteners · page 5.** Use M3 × 0.35 socket head cap screws measured under the head. Set aside six 10 mm screws for the stand (four) and speaker bars (two), one 6 mm screw for the recessed lid and four 16 mm screws if fitting the fan.
4. **Silicone pads · page 22.** Print this page alone on A4 at 100%. Check the 100 mm scale with a ruler before cutting. Place all ten speaker pads as shown on page 18. Keep both diaphragms clear.

## Optional heatsink

Choose **Fit** in cell **C4** of the parts list for one **H01 kit** per console. The four screws, brass standoffs, nuts and thermal material are included. **G5** controls the fan separately. Neither option changes the printed parts.

![Exploded and installed views of the heatsink kit, thermal pads and underside nuts](images/cooling.en.png)

Install the kit **after inserting the microSD card and before docking the Pi**. See [guide page 9](guides/Agent-Console-7-Guide.en.pdf#page=9). Fit the standoffs on the component side, nuts underneath and screws from above. Follow the kit instructions for the thermal material. The drawing shows pads on the processor and shield. Thermal grease needs close contact and should never be used to fill a visible gap.

**Check the underside before docking.** In the provided models the Pi has 1.80 mm of space above the display backplate. The example nut and stud project 1.50 mm in total, leaving 0.30 mm. This projection is an assumption. Measure to the lowest point of the supplied hardware. If the assembly cannot clear the backplate, omit H01. Do not press the board down.

| Reference | Geometry |
| --- | --- |
| [Heatsink STEP](cad/H01_Zero_Heatsink.step) | 63.60 × 28 × 3 mm, four Ø2.70 holes on 58 × 23 mm centres |
| [H01 kit STEP](cad/H01_Kit.step) | One complete kit in console coordinates for adding to an earlier assembly |
| [Pi with H01 · STEP ZIP](cad/Zero2W_H01_Assembly.step.zip) | Local assembly with the processor, shield, interfaces and fittings |
| [Complete console · STEP ZIP](cad/AC07_Wired_Assembly.step.zip) | H01 and the optional fan are both shown. Hide the H01 components to view the original layout. |

The dimensions come from the [selected kit’s drawing](https://item.taobao.com/item.htm?id=1068210855067). The [Waveshare Zero-HEATSINK](https://www.waveshare.com/product/zero-heatsink.htm) is a comparable reference. Fin details, post height, nut profile and interface thickness are illustrative. The prototype has yet to be checked with the supplied hardware or tested for cooling performance.

## Route the cables

![Exploded case and the three cable paths through the central openings](images/assembly.en.png)

Disconnect power before working on the board. Pass the leads through the rear shell and the sloped opening before snapping the frame shut. See pages 6–7 and 12–19.

| Lead | At the display, viewed from behind | At the stand |
| --- | --- | --- |
| E05 · USB-C | Feed the small plug up to the display power input. | Fasten the jacket to the saddle with two ties. Only this cable leaves through the rear slot. |
| [A03 · 4-pin, 2.0 mm, 150 mm](cad/A03_4P_P200_Extension.step) | Plug the straight-through extension into the wider upper-right speaker socket. Keep all four wires. | [Mate it](cad/A03_4P_P200_Mated.step) with the original A01 lead. Use one 8 Ω, 5 W speaker, SKU 14539. |
| [F02 · 2-pin, XH2.54, 150 mm](cad/F02_2P_XH254_Extension.step) | Optional. Verify USB **Type-A** VBUS, GND and available current on the actual board first. Follow page 7 to solder with power disconnected and insulate each joint. | Keep the end that [mates with the 5 V 3010 fan](cad/F02_2P_XH254_Mated.step). Check polarity and secure both wires clear of the blades. |

For A01, retain the positive and negative leads of one channel. Remove or individually insulate the unused pair. Never bridge the channels or ground a speaker return. If the fan supply or pinout is uncertain, omit the fan and skip pages 7 and 15.

Seat the four clips by pressing the frame, keeping pressure off the glass. When closing the base, slide the rear tabs into place first. Hand-tighten the short front screw with its head inside the recess.

## Work with the CAD

The [assembled harness](cad/AC07_Harness.step) shows the cable paths in assembly coordinates. The plugs and board models are clearance references. Some mating surfaces overlap in the Pi connector models. Check the real parts before committing to a production run. The illustrations show a digital design. Physical fit and electrical operation remain unverified.

The [CAD sources](cad/source/) were run with Python 3.13 and `cadquery-ocp-novtk==8.0.1.1.0`. From the repository root, use a virtual environment and run the following.

```sh
cd hardware/cad/source
python -m pip install cadquery-ocp-novtk==8.0.1.1.0
python rebuild.py
python harness_s1.py
python route.py
python heatsink.py
```

The scripts write to `Rebuilt/`. They regenerate P01, P02, P03, P05, test pieces, the H01 kit, connector pairs, extension cables and internal routes. Use the supplied STEP files for both P04 variants, P06 and the complete assembly. Verify downloads with `shasum -a 256 -c SHA256SUMS` from `hardware/`.

**References** · [Waveshare display](https://www.waveshare.com/wiki/Zero-DISP-7A) · [Raspberry Pi Zero 2 W geometry by Hasanain Shuja](https://grabcad.com/library/raspberry-pi-zero-2-w-1) · [Board model source](https://github.com/AeybelV/Raspberry-Pi-Zero-2-W-Enclosure) · [Speaker reference](https://grabcad.com/library/mini-speaker-5w-8ohm-100mmx45mm-1)
