# Agent Console 7″ · Hardware

[Project home](../README.md) · **English** · [简体中文](README.zh-CN.md) · [Image gallery · PDF](../docs/console-gallery.pdf) · [Build with TuyaOpen](../docs/build-with-tuyaopen.md)

**HW 1.2** pairs the Waveshare Zero-DISP-7A with a Raspberry Pi Zero 2 W. The four-clip frame has stops to limit travel. Inside the 45° ribbed stand, two bars hold a single speaker on silicone pads. The aluminium heatsink and 5 V fan are independent options.

![Front, side and cable exit views in pine and ivory](images/profile.en.png)

**HW 1.2 orientation**　The ports and side panel are on your right when you face the screen. Lay the glass face down with the top edge away from you. USB-C is now at the lower left and the Pi is on the right.

![Port positions from the front and rear](images/orientation.en.png)

**Upgrading from HW 1.1**　Reprint only P02. Rotate the frame and display 180° in their own plane and move the panel with them. Keep the stand upright. The four mounting bosses sit low on the new shell. Put the narrow B04 pad at the bottom and the wider B05 at the top.

[P02 only · 0.20 mm](print/AC07_P2S_020_P02_Only.3mf) · [P02 only · 0.24 mm](print/AC07_P2S_024_P02_Only.3mf)

## Choose your files

| Task | Files | Where to start |
| --- | --- | --- |
| Follow the assembly | [English PDF](guides/Agent-Console-7-Guide.en.pdf) · [中文 PDF](guides/Agent-Console-7-Guide.zh.pdf) | Use the contents on page 2 to jump to the six palettes on page 4, the plates on page 5 or disassembly on page 23. |
| Order parts | [English XLSX](bom/Agent-Console-7-BOM.en.xlsx) · [中文 XLSX](bom/Agent-Console-7-BOM.zh.xlsx) | Choose P04A or P04B in **E5**. Set the number of consoles and select the heatsink, fan and feet as needed. Each speaker includes its lead. |
| Print with Bambu Studio | [P2S 0.20 mm](print/P2S_Stop_020.3mf) · [P2S 0.24 mm](print/P2S_Stop_024.3mf) | Pick one project and keep the saved part orientations. |
| Use a different slicer | [STL parts](stl/) · [Optional test pieces](print/samples/) | Import in millimetres. Print P06 twice. |
| Inspect or modify | [Wired assembly · ZIP](cad/AC07_Wired_Assembly.step.zip) · [Individual STEP files](cad/) · [Clip section](cad/Stop_Section.step) | Unzip the assembly before importing it. |

## Select five plates

Open the **0.20 mm** project and select plates **1, 2, 3 and 5**. Add **one side panel** per console. The default P04A build uses about **336 g of PETG and 14 h 06 min** on a P2S with a 0.4 mm nozzle, four walls and 15% infill. Re-slice for your own printer and material.

| Plate | ID | Part | Qty | Colour |
| --- | --- | --- | ---: | --- |
| 1 | P01 | [Front frame](stl/01_SnapFrame.stl) | 1 | Ivory |
| 2 | P02 | [Rear shell with clip stops](stl/02_SnapRear_Stop.stl) | 1 | Ivory |
| 3 | P03 | [Ribbed stand](stl/03_RibBase.stl) | 1 | Pine |
| 4 | P04A | [Slotted side panel](stl/04_CableGuide.stl) · [STEP](cad/04_CableGuide.step) | 1 if selected | Charcoal |
| 6 | P04B | [Solid side panel](stl/04B_FlushPanel.stl) · [STEP](cad/04B_FlushPanel.step) | 1 if selected | Charcoal |
| 5 | P05 | [Lid with speaker cradle](stl/05_BottomLid.stl) | 1 | Pine |
| 5 | P06 | [Speaker retaining bar](stl/06_SpeakerClamp.stl) | 2 | Pine |

- **P04A** lets Ethernet, USB and other peripheral cables exit on the right. Connect them first and lay the cables in the open slots. **P04B** closes the side opening. Fit it with the raised face out.
- With either panel, route **E05 USB-C power** through both centre openings and out the rear slot of the stand. See pages 13–15.

## Prepare the bench

1. **System card · page 10.** Back up the 32 GB microSD card before writing it. In [Raspberry Pi Imager](https://www.raspberrypi.com/software/), choose Zero 2 W and [Raspberry Pi OS (64-bit) with desktop](https://www.raspberrypi.com/software/operating-systems/). Write, verify and safely eject. With the power off, insert the card into the Pi before docking it. Use a board without a fitted GPIO header.
2. **Power · page 3.** Use a **5 V / 3 A** single-port USB-C adapter (E04) and a USB-C to USB-C cable rated for at least 3 A (E05). Connect the cable to the [display board’s power input](https://www.waveshare.com/wiki/Zero-DISP-7A#Electrical_Parameters). The board also powers the Pi.
3. **Fasteners · page 6.** Use **fully threaded M3 × 0.35 fine-thread socket head cap screws**. The thread runs up to the head. Measure length from the underside of the head. Use six 10 mm screws for the stand (four) and speaker bars (two), one 6 mm screw for the lid and four 16 mm screws if fitting the fan.
4. **Silicone pads · page 24.** Print this page alone on A4 at 100%. Check the 100 mm scale with a ruler before cutting. Place all ten speaker pads as shown on page 20. Keep both diaphragms clear.

## Optional heatsink

Choose **Fit** in cell **C4** of the parts list for one **H01 kit** per console. The four screws, brass standoffs, nuts and thermal material are included. **G5** controls the fan separately. Neither option changes the printed parts.

![Exploded and installed views of the heatsink kit, thermal pads and underside nuts](images/cooling.en.png)

Install the kit **after inserting the microSD card and before docking the Pi**. See [guide page 11](guides/Agent-Console-7-Guide.en.pdf#page=11). Fit the standoffs on the component side, nuts underneath and screws from above. Follow the kit instructions for the thermal material. The drawing shows pads on the processor and shield. Thermal grease needs close contact and should never be used to fill a visible gap.

**Check the underside before docking.** In the provided models the Pi has 1.80 mm of space above the display backplate. The example nut and stud project 1.50 mm in total, leaving 0.30 mm. This projection is an assumption. Measure to the lowest point of the supplied hardware. If the assembly cannot clear the backplate, omit H01. Do not press the board down.

| Reference | Geometry |
| --- | --- |
| [Heatsink STEP](cad/H01_Zero_Heatsink.step) | 63.60 × 28 × 3 mm, four Ø2.70 holes on 58 × 23 mm centres |
| [H01 kit STEP](cad/H01_Kit.step) | Kit in HW 1.2 console coordinates, aligned to the Pi opposite the ports |
| [Pi with H01 · STEP ZIP](cad/Zero2W_H01_Assembly.step.zip) | Local assembly with the processor, shield, interfaces and fittings |
| [Complete console · STEP ZIP](cad/AC07_Wired_Assembly.step.zip) | H01 and the optional fan are both shown. Hide the H01 components to view the original layout. |

The dimensions come from the [selected kit’s drawing](https://item.taobao.com/item.htm?id=1068210855067). The [Waveshare Zero-HEATSINK](https://www.waveshare.com/product/zero-heatsink.htm) is a comparable reference. Fin details, post height, nut profile and interface thickness are illustrative. The prototype has yet to be checked with the supplied hardware or tested for cooling performance.

## Route the cables

![Exploded case and the three cable paths through the central openings](images/assembly.en.png)

Disconnect power before working on the board. Pass the leads through the rear shell and the sloped opening before snapping the frame shut. See pages 7–9 and 14–21.

| Lead | At the display, viewed from behind | At the stand |
| --- | --- | --- |
| E05 · USB-C | Feed the small plug up to the display power input. | Fasten the jacket to the saddle with two ties. Only this cable leaves through the rear slot. |
| [A03 · 4-pin, 2.0 mm, 150 mm](cad/A03_4P_P200_Extension.step) | Plug the straight-through extension into the wider of the two sockets on the lower edge, on the left of the pair. Keep all four wires. | [Mate it](cad/A03_4P_P200_Mated.step) with the original A01 lead. Use one 8 Ω, 5 W speaker, SKU 14539. |
| [F02 · 2-pin, XH2.54, 150 mm](cad/F02_2P_XH254_Extension.step) | Optional. Verify USB **Type-A** VBUS, GND and available current on the board. Cut only the board end of F02. Follow pages 8–9 to solder with power disconnected and insulate each joint. | The [5 V 3010 fan (F01)](cad/F02_2P_XH254_Mated.step) includes a red and black lead with a two-pin plug. Keep it intact, check polarity and connect it to F02. Secure both wires clear of the blades. |

[USB-A solder detail and 3D models · ZIP](cad/AC07-USB-A-5V.zip) includes three STEP files, a bilingual offline viewer and illustrated views of the mid-mount socket beside Ethernet. The terminals are reconstructed from the four holes in the supplied PCB model. See [page 9](guides/Agent-Console-7-Guide.en.pdf#page=9). Unplug all power and peripherals. Verify pin 1 (VBUS) and pin 4 (GND) by continuity to a passive breakout before soldering. Leave pins 2 and 3 and the shield untouched. Skip the fan if the tails are covered. The port’s spare current has not been established.

For A01, retain the positive and negative leads of one channel. Remove or individually insulate the unused pair. Never bridge the channels or ground a speaker return. If the fan supply or pinout is uncertain, omit the fan and skip pages 8, 9 and 17.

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
