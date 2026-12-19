<p align="center">
  <img src="images/ring_exploded.png" width="520" alt="AirMouse ONE ring: body and snap-on lid">
</p>

<h1 align="center">AirMouse ONE</h1>

<p align="center">
  <b>A ring that turns your index finger into a Bluetooth mouse.</b><br>
  Point to move · flick to click · hold to drag. No app, no driver.
</p>

<p align="center">
  <a href="https://airmouse.net"><b>airmouse.net</b> — the story, from 1993 to today</a>
</p>

---

## From breath to a fingertip

<img src="images/airmouse-1993.jpg" width="240" align="right" alt="The original AirMouse, 1993">

In **1993** Marvin Nahmias built the first **AirMouse**: a computer mouse you controlled by **blowing**.
An oxygen mask held six tubes over six microphones (up, down, left, right, left click, right click);
analog comparators and 74HC logic drove a modified IBM PS/2 mouse on a Windows PC. It won first prize at
EXPODIC 1993 and first place and medals at Mexico's national youth science and technology contest,
Expo Inventiva Juvenil '93.

**AirMouse ONE** is the same idea 33 years later: one tiny board on your finger, a motion sensor instead
of microphones, Bluetooth instead of a cable.

👉 The full 1993 story, circuit, live demo and photos are at **[airmouse.net](https://airmouse.net)**.

<br clear="right">

## How you use it

| Do this | It does |
|---|---|
| **Point** left / right / up / down | The cursor goes where you point (about 18° of turn = screen width, 16° of tilt = height) |
| **Flick** your finger down and back | Click |
| Flick down, **keep it down**, move your hand, lift | Drag |
| **Shake** left-right 3 times | Recalibrate and recentre |

Switch it on and keep your hand still for about 2 seconds: **red** LED while it calibrates, then **two green
flashes**. Blinking blue = waiting to pair, solid green = connected.

It pairs as a standard Bluetooth mouse named **AirMouse**. Tested on macOS; Windows, Android and iPad
should work the same way (standard HID) but have not been tested yet.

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

<p>
  <img src="images/ring_closed.png" width="360" alt="Closed ring">
  <img src="images/lid_clips.png" width="360" alt="Lid with its two snap clips">
</p>

- File: [`hardware/AirMouse_ONE_V9_20mm.3mf`](hardware/AirMouse_ONE_V9_20mm.3mf) — body + lid on one plate,
  already oriented. Finger hole: **20 mm**.
- **No supports** (they would fill the clip slots and the switch pocket). Add a **brim** to the body.
- 0.12–0.16 mm layers, 3 walls, 20 % infill, PETG recommended: the lid clips flex about 2 %.
- The lid uses a **zero-play wedge latch**: each hook overlaps its ledge by 0.06 mm, so the clips stay
  slightly bent and pull the lid down tight. It clicks shut and does not rattle.
- Designed on a Creality K2; any 0.4 mm nozzle printer should do.

## Electronics

<p align="center"><img src="images/wiring.svg" width="640" alt="Wiring: LiPo + to switch middle pin, switch outer pin to BAT+, LiPo − to BAT−"></p>

1. **Flash and test the bare board first** (next section) while it is only on USB.
2. **Switch:** cut its pins to about 1.5 mm. Solder one wire to the **middle** pin and one to an **outer** pin.
3. **Battery red (+)** → switch **middle** pin.
4. Switch **outer** pin → **BAT+** pad on the back of the XIAO.
5. **Battery black (−)** → **BAT−** pad on the back of the XIAO.
   ⚠️ The XIAO has **no reverse-polarity protection**. Check red/black twice before you solder.
6. Put a piece of **Kapton tape** over the back of the board.
7. **Assemble:** battery flat in the bay (leads toward the back), switch into the side pocket from inside
   with its lever sticking out (a dot of glue keeps it in place), board into the lid with the **USB-C port
   through the lid slot**, then lower the lid onto the body and press until **both clips click**.
   Keep the wires short so nothing gets pinched.
8. Switch **ON**, hold still, pair **AirMouse** in your Bluetooth settings.

Charging: plug USB-C in with the switch **ON** (OFF disconnects the battery completely).
Do not charge while wearing it.

## Firmware

[`firmware/AirMouse/AirMouse.ino`](firmware/AirMouse/AirMouse.ino) — one file, fully commented.

**Arduino IDE:** add the board manager URL
`https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`, install
**Seeed nRF52 Boards 1.1.13** (the non-mbed one), install the library **Seeed Arduino LSM6DS3 2.0.8**,
select *Seeed XIAO nRF52840 Sense* and upload.

**Command line:** with `arduino-cli` and the same core + library installed:

```sh
./firmware/build.sh            # compile
./firmware/build.sh upload     # compile and flash the board on USB
```

If upload can't find the board, double-tap the reset button to enter the bootloader.

### How it works, in short
- **Absolute pointing:** gyro rotation is integrated into an aim angle that maps straight to a screen position;
  the screen edges act as stops, so you re-centre just by pointing.
- **Axes from gravity:** the accelerometer finds "up", so the ring works even if it sits a bit rotated on the finger.
- **Click = a sudden, vertical finger flick.** Aiming is never that sudden. Release happens when the finger has
  come back halfway. The cursor freezes for a moment around each click so it lands where you aimed.
- **No drift:** the gyro zero point is only measured when the ring is truly still, stored in flash, and slowly
  refined only after 3 s of total stillness. Every threshold came from recorded sensor data.
- Want diagnostics? Set `#define DEBUG 1` and open the serial monitor at 115200.

## Status

| | |
|---|---|
| Firmware v1.0 | ✅ tested on macOS: pointing, click, drag, no drift |
| Windows / Android / iPad | ⏳ should work (standard HID), not tested yet |
| Ring V9 | 🖨️ first print in progress |
| Battery level | reports a fixed 100 % for now |

## License

**[CC BY-NC-SA 4.0](LICENSE)** © 2026 Marvin Nahmias — firmware, 3D files, images and docs (see also [NOTICE](NOTICE)).

AirMouse ONE is made for **people with special needs and for hobbyists**.

- ✅ Build it, use it, modify it and share it **for free** (personal, educational, accessibility, hobby use).
- ✅ Credit **AirMouse ONE by Marvin Nahmias** and share your remixes under the same license.
- ❌ **No commercial use** of AirMouse ONE or any remix of it: no selling devices, kits, printed parts,
  firmware or services, and no use in a commercial product.

**Commercial use requires my written permission** — contact me through [airmouse.net](https://airmouse.net)
or [GitHub](https://github.com/mexmarv).

<p align="center"><a href="https://airmouse.net">airmouse.net</a></p>
