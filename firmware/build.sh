#!/bin/sh
# Compile and (optionally) flash AirMouse firmware to the XIAO nRF52840 Sense.
#   ./firmware/build.sh            compile only
#   ./firmware/build.sh upload     compile + upload (auto-detects /dev/cu.usbmodem*)
# Needs: arduino-cli, core Seeeduino:nrf52 1.1.13, library "Seeed Arduino LSM6DS3" 2.0.8.
set -eu
cd "$(dirname "$0")/AirMouse"
FQBN=Seeeduino:nrf52:xiaonRF52840Sense
# workarounds found on this Mac: the core calls `python` (not python3) and ctags needs a writable TMPDIR
mkdir -p build/.bin /tmp/amtmp
ln -sf "$(command -v python3)" build/.bin/python
export PATH="$PWD/build/.bin:$PATH" TMPDIR=/tmp/amtmp
arduino-cli compile --fqbn "$FQBN" --output-dir ./build .
if [ "${1:-}" = "upload" ]; then
  PORT=$(ls /dev/cu.usbmodem* 2>/dev/null | head -1)
  [ -n "$PORT" ] || { echo "No XIAO found on /dev/cu.usbmodem* (double-tap reset for bootloader)"; exit 1; }
  arduino-cli upload --fqbn "$FQBN" -p "$PORT" --input-dir ./build .
fi
