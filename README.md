<p align="center">
  <a href="https://airmouse.net"><img src="images/banner.svg" alt="AirMouse ONE — 1993 to 2026. A ring that turns your index finger into a Bluetooth mouse."></a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/board-XIAO%20nRF52840%20Sense-53d3ff?style=flat-square&labelColor=0b0f19" alt="Board">
  <img src="https://img.shields.io/badge/link-Bluetooth%20LE%20HID-53d3ff?style=flat-square&labelColor=0b0f19" alt="Bluetooth">
  <img src="https://img.shields.io/badge/firmware-v1.0-f2d64b?style=flat-square&labelColor=0b0f19" alt="Firmware v1.0">
  <img src="https://img.shields.io/badge/ring-V9%20printed%20%26%20tested-f2d64b?style=flat-square&labelColor=0b0f19" alt="Ring V9 printed and tested">
  <img src="https://img.shields.io/badge/license-CC%20BY--NC--SA%204.0-ff5fa2?style=flat-square&labelColor=0b0f19" alt="License">
</p>

<p align="center">
  <b>Point to move · flick to click · hold to drag.</b> No app, no driver.<br>
  Free to build for people with special needs and for hobbyists.<br><br>
  <a href="https://airmouse.net"><b>→ airmouse.net</b></a>&nbsp;&nbsp;·&nbsp;&nbsp;<a href="#bill-of-materials">Build one</a>&nbsp;&nbsp;·&nbsp;&nbsp;<a href="#firmware">Firmware</a>
</p>

---

<img src="https://img.shields.io/badge/CH1-1993%20·%20Archive-f2d64b?style=flat-square&labelColor=0b0f19" alt="CH1 · 1993">

## A mouse you controlled with your breath

<img src="images/airmouse-1993.jpg" width="260" align="right" alt="The original AirMouse, Expo Inventiva Juvenil '93">

In 1993 Marvin Nahmias built **AirMouse**: a hands-free computer mouse operated by **breath**.
Six green medical-tubing cones inside an oxygen mask funnelled each puff onto its own microphone:
**up, down, left, right, left click, right click**. Blow into two at once and the cursor moved diagonally.

There was no microcontroller and no software. Analog amplifiers detected each puff, comparators turned it into a
clean on/off, and a handful of logic chips forged the signals a real mouse makes when its ball rolls. A donated
IBM PS/2 mouse carried those signals into an unmodified Windows PC.

| 1993 | |
|---|---|
| 🏆 **First prize** | EXPODIC 1993, Tec de Monterrey, Campus Estado de México |
| 🥇 **First place and medals** | Certamen Nacional Juvenil de Ciencia y Tecnología, Expo Inventiva Juvenil '93 |

The full story, the circuit, a live simulation and the original boards are at **[airmouse.net](https://airmouse.net)**.

<br clear="right">

<p align="center">
  <a href="https://airmouse.net/#boards"><img src="images/board-physical.jpg" width="250" alt="Physical system board"></a>
  <a href="https://airmouse.net/#boards"><img src="images/board-electronics.jpg" width="250" alt="Electronic architecture board"></a>
  <a href="https://airmouse.net/#boards"><img src="images/board-cost.jpg" width="250" alt="Cost and feasibility board"></a>
</p>

---

<img src="https://img.shields.io/badge/CH2-2026%20·%20AirMouse%20ONE-53d3ff?style=flat-square&labelColor=0b0f19" alt="CH2 · 2026">

## The idea returns, on a fingertip

<p align="center">
  <img src="images/ring-finger_side.jpg" width="300" alt="The printed AirMouse ONE ring worn on a finger, side view with the switch window">
  <img src="images/ring-finger_top.jpg" width="300" alt="The printed ring on a finger, top view into the open battery bay">
</p>
<p align="center"><sub>The printed V9 ring (PETG on a Creality K2): side view with the switch window, and the open bay before the lid goes on.</sub></p>

Thirty-three years later the microphones became a motion sensor, the cable became Bluetooth, and the mask
became a ring. One tiny board sits on top of your index finger and pairs as a standard Bluetooth mouse
named **AirMouse**.

| | 1993 | 2026 |
|---|---|---|
| **Gesture** | Breath | A hand and one finger |
| **Sensing** | Six electret microphones | Six-axis motion sensor |
| **Threshold** | LM339 comparators | Firmware |
| **Report** | PS/2 cable | Bluetooth LE HID |
| **Power** | Bench supply | Rechargeable LiPo |

## How to use it

Wear the ring on top of your index finger. Your hand aims, your finger clicks. No buttons and no app: it pairs as a
normal Bluetooth mouse called **AirMouse**.

<p align="center"><img src="images/gestures.svg" width="100%" alt="The four gestures: point to move, flick down and up to click, flick down, move and lift to drag, shake three times to reset"></p>

| Do this | It does |
|---|---|
| **Point**: turn your hand left/right, tilt it up/down | The cursor goes where you point. About 18° of turn crosses the screen width, 16° of tilt the height. The edges act as stops, so pointing back always brings it back. |
| **Flick** your finger down and back up | Click. Only a sudden flick counts, slow aiming never clicks, and the cursor freezes for a moment so the click lands where you aimed. |
| Flick down, **keep it down**, move your hand, lift | Drag and drop |
| **Shake** left-right 3 times, then hold still | Recalibrate and recentre. Use it whenever the cursor starts to drift. |

**First time:** switch it on and keep your hand still for about 2 seconds: **red** LED while it calibrates, then
**two green flashes**. Pair "AirMouse" from your computer's Bluetooth settings.

**Lights:** blinking blue = waiting to pair, solid green = connected, short blue flash = click detected.

Tested on macOS. Windows, Android and iPad should work the same way (standard HID) but are not tested yet.

---

<img src="https://img.shields.io/badge/CH3-Build%20one-ff5fa2?style=flat-square&labelColor=0b0f19" alt="CH3 · Build">

## Bill of materials

| # | Part | Notes |
|---|---|---|
| 1 | [Seeed Studio XIAO nRF52840 **Sense**](https://wiki.seeedstudio.com/XIAO_BLE/) | Must be the **Sense** version: it has the 6-axis IMU (LSM6DS3) on board. Bluetooth LE + LiPo charger built in |
| 1 | LiPo cell 3.7 V, ~100 mAh, **with protection circuit** | Must fit **22 × 15 × 6 mm** (e.g. a 401522-size cell) |
| 1 | Mini slide switch **SS-12D00** (SPDT, through-hole) | Body 8.6 × 3.7 × 3.5 mm |
| — | 30 AWG silicone or Kynar wire | 3 short leads |
| — | Kapton tape | Insulates the back of the board from the cell |
| — | PETG filament (PLA works, PETG is better) | Ring body + lid |

Tools: soldering iron with a fine tip, flush cutters, a USB-C data cable.

## Print the ring

<img src="images/lid_clips.png" width="300" align="right" alt="Lid with its two snap clips">

- File: [`hardware/AirMouse_ONE_V9_20mm.3mf`](hardware/AirMouse_ONE_V9_20mm.3mf) — body + lid on one plate,
  already oriented. Finger hole: **20 mm**.
- **No supports** (they would fill the clip slots and the switch pocket). Add a **brim** to the body.
- 0.12–0.16 mm layers, 3 walls, 20 % infill. PETG recommended: the lid clips flex about 2 %.
- The lid uses a **zero-play wedge latch**: each hook overlaps its ledge by 0.06 mm, so the clips stay slightly
  bent and pull the lid down tight. It clicks shut and does not rattle.
- Designed on a Creality K2; any 0.4 mm nozzle printer should do.

<br clear="right">

## Electronics

<p align="center">
  <img src="images/ring-parts.jpg" width="300" alt="Printed body, printed lid and the Seeed XIAO nRF52840 Sense board">
  <img src="images/ring-assembly_open.jpg" width="300" alt="The XIAO board seated in the lid next to the ring body">
</p>
<p align="center"><sub>Body, lid and the XIAO nRF52840 Sense · the board seated in the lid, USB-C through the slot.</sub></p>

<p align="center"><img src="images/wiring.svg" width="640" alt="Wiring: LiPo + to switch middle pin, switch outer pin to BAT+, LiPo − to BAT−"></p>

1. **Flash and test the bare board first** (see [Firmware](#firmware)) while it is only on USB.
2. **Switch:** cut its pins to about 1.5 mm. Solder one wire to the **middle** pin and one to an **outer** pin.
3. **Battery red (+)** → switch **middle** pin.
4. Switch **outer** pin → **BAT+** pad on the back of the XIAO.
5. **Battery black (−)** → **BAT−** pad on the back of the XIAO.
   ⚠️ The XIAO has **no reverse-polarity protection**. Check red/black twice before you solder.
6. Put a piece of **Kapton tape** over the back of the board.
7. **Assemble:** battery flat in the bay (leads toward the back), switch into the side pocket from inside with its
   lever sticking out (a dot of glue keeps it in place), board into the lid with the **USB-C port through the lid
   slot**, then lower the lid onto the body and press until **both clips click**. Keep the wires short so nothing
   gets pinched.
8. Switch **ON**, hold still, pair **AirMouse** in your Bluetooth settings.

Charging: plug USB-C in with the switch **ON** (OFF disconnects the battery completely). Do not charge while wearing it.

## Firmware

[`firmware/AirMouse/AirMouse.ino`](firmware/AirMouse/AirMouse.ino) — one file, fully commented.

**Arduino IDE:** add the board manager URL
`https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`, install **Seeed nRF52 Boards 1.1.13**
(the non-mbed one), install the library **Seeed Arduino LSM6DS3 2.0.8**, select *Seeed XIAO nRF52840 Sense*
and upload.

**Command line** (`arduino-cli` with the same core and library):

```sh
./firmware/build.sh            # compile
./firmware/build.sh upload     # compile and flash the board on USB
```

If upload can't find the board, double-tap the reset button to enter the bootloader.

### How it works

- **Absolute pointing.** Gyro rotation is integrated into an aim angle that maps straight to a screen position.
  The screen edges act as stops, so you re-centre just by pointing.
- **Axes from gravity.** The accelerometer finds "up", so the ring works even if it sits a bit rotated on the finger.
- **Click = a sudden, vertical finger flick.** Aiming is never that sudden. Release happens when the finger has come
  back halfway. The cursor freezes for a moment around each click so it lands where you aimed.
- **No drift.** The gyro zero point is measured only when the ring is truly still, stored in flash, and refined
  only after 3 s of total stillness. Every threshold came from recorded sensor data.
- Diagnostics: set `#define DEBUG 1` and open the serial monitor at 115200.

## Status

| | |
|---|---|
| Firmware v1.0 | ✅ tested on macOS: pointing, click, drag, no drift |
| Windows / Android / iPad | ⏳ should work (standard HID), not tested yet |
| Ring V9 | ✅ printed and tested |
| Battery level | reports a fixed 100 % for now |

---

## License

**[CC BY-NC-SA 4.0](LICENSE)** © 2026 Marvin Nahmias — firmware, 3D files, images and docs (see also [NOTICE](NOTICE)).

AirMouse ONE is made for **people with special needs and for hobbyists**.

- ✅ Build it, use it, modify it and share it **for free** (personal, educational, accessibility, hobby use).
- ✅ Credit **AirMouse ONE by Marvin Nahmias** and share your remixes under the same license.
- ❌ **No commercial use** of AirMouse ONE or any remix of it: no selling devices, kits, printed parts, firmware or
  services, and no use in a commercial product.

**Commercial use requires my written permission** — contact me through [airmouse.net](https://airmouse.net)
or [GitHub](https://github.com/mexmarv).

<p align="center"><br><a href="https://airmouse.net"><b>airmouse.net</b></a><br><sub>Dedicated to the memory of Dr. Albert Nahmias, who gave AirMouse its mask.</sub></p>
