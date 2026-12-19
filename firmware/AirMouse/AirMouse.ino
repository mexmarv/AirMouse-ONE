/*
  ============================================================================
  AirMouse ONE firmware v1.0
  ============================================================================
  Board : Seeed XIAO nRF52840 Sense (built-in LSM6DS3 6-axis IMU)
  Output: Bluetooth LE HID mouse, advertised as "AirMouse"
  Author: Marvin Nahmias
  License: CC BY-NC-SA 4.0 - free for personal, accessibility and hobby use;
           commercial use only with written permission (see LICENSE and NOTICE)

  How it is worn and used
    The board sits in a ring on top of the index finger.
    - Point left/right/up/down  -> the cursor goes where you point.
        The whole screen width is about 18 degrees of hand turn,
        the whole height about 16 degrees of tilt (RANGE_X / RANGE_Y).
    - Flick the finger down     -> button press.
      Bring the finger back up  -> button release.
        Quick down+up = click. Hold down + move the hand = drag.
    - Shake left-right 3 times  -> recalibrate the gyro and recentre the cursor.

  Why the pointer is ABSOLUTE (like a touch screen, not like a desk mouse)
    The ring reports a screen position (0..32767 on X and Y), not a movement.
    The firmware keeps an "aim angle" for X and Y; the angle maps straight to
    a screen position. Pointing back to the same spot puts the cursor back on
    the same spot, and the edges act as stops: keep turning past the edge and
    the cursor stays there, so you can re-centre your hand naturally.

  History: v0.8 relative -> v0.9..v0.13 absolute + click work -> v0.14 tested
  2026-12-18 -> v1.0 = v0.14 with serial logging switched off (DEBUG 0).
  Every constant below was tuned from real IMU captures (tools/capture.py),
  not guessed. Do not change one without a capture that shows the problem.

  Set DEBUG to 1 to get diagnostics on USB serial (115200 baud).
*/
#define DEBUG 0
#if DEBUG
#define DBG(...) Serial.printf(__VA_ARGS__)
#else
#define DBG(...) do {} while (0)
#endif

#include <bluefruit.h>               // Adafruit Bluefruit BLE stack (Seeeduino nrf52 core 1.1.13)
#include <LSM6DS3.h>                 // Seeed Arduino LSM6DS3 library 2.0.8
#include <Wire.h>
#include <InternalFileSystem.h>      // on-chip flash file system: keeps the gyro zero point across power cycles
using namespace Adafruit_LittleFS_Namespace;

// ----------------------------------------------------------------------------
// HID report descriptor: one mouse "pointer" with
//   3 buttons (1 bit each) + 5 bits padding,
//   X and Y as 16-bit ABSOLUTE positions 0..32767,
//   a relative wheel byte (used only for the short calibration "blip" below).
// Operating systems treat absolute X/Y like a pen or touch screen: no driver needed.
// NOTE: macOS caches this descriptor. If you ever change it, "Forget" AirMouse
//       in Bluetooth settings and pair again.
// ----------------------------------------------------------------------------
enum { RID_PTR = 1 };
uint8_t const hidReportMap[] = {
  0x05, 0x01, 0x09, 0x02, 0xA1, 0x01,             // Generic Desktop, Mouse, Collection(App)
  0x85, RID_PTR,                                  //   Report ID
  0x09, 0x01, 0xA1, 0x00,                         //   Pointer, Collection(Physical)
  0x05, 0x09, 0x19, 0x01, 0x29, 0x03,             //     Buttons 1..3
  0x15, 0x00, 0x25, 0x01, 0x95, 0x03, 0x75, 0x01, 0x81, 0x02,
  0x95, 0x01, 0x75, 0x05, 0x81, 0x03,             //     padding
  0x05, 0x01, 0x09, 0x30, 0x09, 0x31,             //     X, Y
  0x16, 0x00, 0x00, 0x26, 0xFF, 0x7F,             //     0..32767
  0x75, 0x10, 0x95, 0x02, 0x81, 0x02,             //     absolute
  0x05, 0x01, 0x09, 0x38, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x01, 0x81, 0x06, // wheel (relative, for status blips)
  0xC0, 0xC0
};
struct __attribute__((packed)) PtrReport { uint8_t buttons; uint16_t x, y; int8_t wheel; };   // 6 bytes, matches the map
uint16_t reportLen[] = { sizeof(PtrReport) };

BLEDis dis;                          // Device Information service (manufacturer / model)
BLEBas bas;                          // Battery service (fixed 100% for now - real measurement is a TODO)
BLEHidGeneric hid(1);                // generic HID with our own report map, 1 input report
LSM6DS3 imu(I2C_MODE, 0x6A);         // XIAO Sense IMU address

// ----------------------------------------------------------------------------
// Tuning (all measured, see header)
// ----------------------------------------------------------------------------
const float RANGE_X = 18.0f;        // degrees of turn for full screen width
const float RANGE_Y = 16.0f;        // degrees of tilt for full screen height
const float DOWN_DPS = 55.0f;       // finger-down rate that presses...
const float RISE_DPS = 50.0f;       // ...if it rose this much within 60 ms (a flick is sudden, aiming is not)
const float FLICK_ONSET = 55.0f;    // sudden vertical move = finger gesture, not pointing
const float RET_DPS = 35.0f;        // while held, upward rate counted as finger returning
const float RET_FRACTION = 0.5f;    // release after returning this share of the press angle
const uint32_t HOLD_MAX_MS = 10000; // safety: a press never lasts longer than 10 s (no stuck button)
const float SHAKE_DPS = 380.0f;     // a shake swing must exceed this turn rate...
const uint32_t SHAKE_WINDOW = 900;  // ...and 3 direction changes must happen within this time (ms)
const float STILL_DPS = 1.5f;        // truly still: only then re-learn gyro zero
const float RATE_DZ = 1.2f;          // ignore rotation slower than this (deg/s) -> no drift
const uint32_t CLICK_LOCK_MS = 350;  // cursor locked after a press so a click stays a click
const uint32_t SAMPLE_MS = 10;       // 100 Hz processing and reporting

// ----------------------------------------------------------------------------
// State
// ----------------------------------------------------------------------------
// gyro zero point (deg/s). Default = value measured on the prototype when perfectly still;
// replaced by a stored/measured value when one is available.  gv* = low-passed gravity vector (g).
float bx = -0.02f, by = -0.95f, bz = -0.11f, gvx = 0, gvy = 0, gvz = 1;   // default = measured good zero point
float angX = 0, angY = 0;           // pointing angles (deg), 0 = centre
float outX = 16384, outY = 16384;   // smoothed output
float fingerAng = 0, pressAng = 0, pressMin = 0;          // integrated finger angle, angle at press, lowest angle while held
uint8_t btn = 0; bool downArmed = true;                    // button state; a new press needs the finger back near rest first
uint32_t lastSample = 0, gestureUntil = 0, pressT = 0, stillSince = 0, ledFlashUntil = 0;
int shakeCount = 0, shakeLastSign = 0; uint32_t shakeStart = 0;
float hX[8], hY[8]; int hi = 0; bool hInit = false;      // recent output positions
float pH[8] = {0}; int pi = 0;                          // recent pitch rates
float gPeakD = 0, gPeakU = 0, gYaw = 0, gRise = 0; bool gOn = false, gPressed = false;   // per-gesture stats (debug only)
float lockX = 16384, lockY = 16384; uint32_t lockUntil = 0; bool wasGesture = false;   // cursor freeze while clicking

// RGB LEDs on the XIAO are active-LOW (LOW = on)
void ledsOff() { digitalWrite(LED_RED, HIGH); digitalWrite(LED_GREEN, HIGH); digitalWrite(LED_BLUE, HIGH); }

// send the current button + position (only when a host is connected)
void sendPtr(int8_t wheel = 0) {
  if (!Bluefruit.connected()) return;
  PtrReport r = { btn, (uint16_t)outX, (uint16_t)outY, wheel };
  hid.inputReport(RID_PTR, &r, sizeof(r));
}

// tiny wheel +1/-1 pulse: invisible in normal use, lets a test page see "calibration started/finished"
void blip() { sendPtr(1); delay(25); sendPtr(-1); delay(25); sendPtr(0); }   // dashboard status signal

// ----------------------------------------------------------------------------
// Gyro zero point storage (/bias.bin in internal flash)
// ----------------------------------------------------------------------------
void loadBias() {
  File f(InternalFS);
  if (f.open("/bias.bin", FILE_O_READ)) {
    float v[3]; if (f.read(v, sizeof(v)) == sizeof(v)) { bx = v[0]; by = v[1]; bz = v[2]; DBG("Loaded bias %.2f %.2f %.2f\n", bx, by, bz); }
    f.close();
  } else DBG("No stored bias, using default\n");
}
void saveBias() {
  InternalFS.remove("/bias.bin");
  File f(InternalFS);
  if (f.open("/bias.bin", FILE_O_WRITE)) { float v[3] = { bx, by, bz }; f.write((uint8_t*)v, sizeof(v)); f.close(); }
}

// One second of samples; accepted only if the board was truly still (every sample within 2 deg/s
// of the mean) and the result is plausible (|mean| < 8 deg/s). This strict check is what fixed all
// the drift seen during development: the old version calibrated while the hand was moving.
bool measureBias() {
  const int N = 100;
  float x[N], y[N], z[N], ax = 0, ay = 0, az = 0;
  float mx = 0, my = 0, mz = 0;
  for (int i = 0; i < N; i++) {
    x[i] = imu.readFloatGyroX(); y[i] = imu.readFloatGyroY(); z[i] = imu.readFloatGyroZ();
    ax += imu.readFloatAccelX(); ay += imu.readFloatAccelY(); az += imu.readFloatAccelZ();
    mx += x[i]; my += y[i]; mz += z[i];
    delay(10);
  }
  mx /= N; my /= N; mz /= N;
  float dev = 0;
  for (int i = 0; i < N; i++) dev = max(dev, max(fabsf(x[i] - mx), max(fabsf(y[i] - my), fabsf(z[i] - mz))));
  bool ok = dev < 2.0f && fabsf(mx) < 8 && fabsf(my) < 8 && fabsf(mz) < 8;
  DBG("Bias sample %.2f %.2f %.2f dev %.2f -> %s\n", mx, my, mz, dev, ok ? "OK" : "rejected");
  if (ok) { bx = mx; by = my; bz = mz; gvx = ax / N; gvy = ay / N; gvz = az / N; }
  return ok;
}

// Calibrate: red LED while measuring, two green flashes when done. A rejected (moving) measurement
// keeps the previous zero point. Always recentres the cursor and releases the button.
void calibrate(uint32_t tries = 3) {
  blip();
  ledsOff(); digitalWrite(LED_RED, LOW);
  bool ok = false;
  for (uint32_t i = 0; i < tries && !ok; i++) ok = measureBias();
  if (ok) saveBias();
  else DBG("Calibration rejected (moving), keeping %.2f %.2f %.2f\n", bx, by, bz);
  angX = angY = 0; outX = outY = 16384; fingerAng = 0; btn = 0;
  ledsOff();
  for (int i = 0; i < 2; i++) { digitalWrite(LED_GREEN, LOW); delay(120); ledsOff(); delay(90); }
  sendPtr(); blip();
}

// BLE advertising as a HID mouse; restarts automatically after a disconnect
void startAdv() {
  Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
  Bluefruit.Advertising.addTxPower();
  Bluefruit.Advertising.addAppearance(BLE_APPEARANCE_HID_MOUSE);
  Bluefruit.Advertising.addService(hid);
  Bluefruit.Advertising.addName();
  Bluefruit.Advertising.restartOnDisconnect(true);
  Bluefruit.Advertising.setInterval(32, 244);    // fast (20 ms) then slow (152.5 ms) advertising
  Bluefruit.Advertising.setFastTimeout(30);      // seconds of fast advertising
  Bluefruit.Advertising.start(0);                // advertise forever
}

void setup() {
  Serial.begin(115200);                   // never waits for USB: works on battery
  pinMode(LED_RED, OUTPUT); pinMode(LED_GREEN, OUTPUT); pinMode(LED_BLUE, OUTPUT);
  ledsOff();
  if (imu.begin() != 0) DBG("IMU not found\n");
  delay(300);
  InternalFS.begin();
  loadBias();
  calibrate(2);                           // only replaces the stored value if the board is truly still
  Bluefruit.begin();
  Bluefruit.setTxPower(4);
  Bluefruit.setName("AirMouse");
  Bluefruit.setAppearance(BLE_APPEARANCE_HID_MOUSE);   // shows the mouse icon when pairing
  Bluefruit.autoConnLed(false);           // we drive the LEDs ourselves
  dis.setManufacturer("Marvin Nahmias");
  dis.setModel("AirMouse");
  dis.begin();
  bas.begin(); bas.write(100);
  hid.enableMouse(false);                 // report protocol only (absolute)
  hid.setReportLen(reportLen);
  hid.setReportMap(hidReportMap, sizeof(hidReportMap));
  hid.begin();
  startAdv();
  DBG("AirMouse v1.0 advertising\n");
}

void loop() {
  uint32_t now = millis();
  bool connected = Bluefruit.connected();

  // LEDs: blue flash = press detected, solid green = connected, blinking blue = waiting to pair
  ledsOff();
  if (now < ledFlashUntil) digitalWrite(LED_BLUE, LOW);
  else if (connected) digitalWrite(LED_GREEN, LOW);
  else if ((now / 400) % 2) digitalWrite(LED_BLUE, LOW);
  if (now - lastSample < SAMPLE_MS) return;
  float dt = (now - lastSample) / 1000.0f; if (dt > 0.05f) dt = 0.05f;
  lastSample = now;

  // --- read IMU: gyro in deg/s (minus zero point), accel in g ---
  float rx = imu.readFloatGyroX(), ry = imu.readFloatGyroY(), rz = imu.readFloatGyroZ();
  float gx = rx - bx, gy = ry - by, gz = rz - bz;
  float ax = imu.readFloatAccelX(), ay = imu.readFloatAccelY(), az = imu.readFloatAccelZ();

  // --- orientation-independent axes ---
  // gravity (low-passed accel) tells which way is "up", whatever angle the ring sits at on the finger.
  // yaw   = rotation around "up"          -> left/right pointing
  // pitch = rotation around the right axis -> up/down pointing AND finger flicks
  gvx += (ax - gvx) * 0.04f; gvy += (ay - gvy) * 0.04f; gvz += (az - gvz) * 0.04f;
  float gn = sqrtf(gvx * gvx + gvy * gvy + gvz * gvz); if (gn < 0.1f) gn = 1;
  float ux = gvx / gn, uy = gvy / gn, uz = gvz / gn;
  float yaw = gx * ux + gy * uy + gz * uz;
  float rY = uz, rZ = -uy, rn = sqrtf(rY * rY + rZ * rZ);     // right axis = up x boardX
  float pitch = rn > 0.2f ? (gy * rY + gz * rZ) / rn : gy;
  bool vertical = fabsf(pitch) > 1.5f * fabsf(yaw);            // mostly up/down motion (a flick is vertical)
  float pitchAgo = pH[pi]; pH[pi] = pitch; pi = (pi + 1) % 6;   // value from ~60 ms ago
  float rise = fabsf(pitch) - fabsf(pitchAgo);
  bool sudden = rise > RISE_DPS;                                // flicks start suddenly, aiming does not

  // --- slow gyro zero correction, only after 3 s of being truly still ---
  if (fabsf(gx) + fabsf(gy) + fabsf(gz) < STILL_DPS) {
    if (!stillSince) stillSince = now;
    if (now - stillSince > 3000) { bx += (rx - bx) * 0.005f; by += (ry - by) * 0.005f; bz += (rz - bz) * 0.005f; }
  } else stillSince = 0;

  // --- shake x3 -> recalibrate and recentre ---
  if (fabsf(yaw) > SHAKE_DPS) {
    int s = yaw > 0 ? 1 : -1;
    if (s != shakeLastSign) {
      if (shakeCount == 0 || now - shakeStart > SHAKE_WINDOW) { shakeCount = 1; shakeStart = now; } else shakeCount++;
      shakeLastSign = s;
      if (shakeCount >= 3) { shakeCount = 0; shakeLastSign = 0; calibrate(); return; }
    }
  }

  // --- finger gesture detection ---
  // finger angle (always integrated) for press/release
  fingerAng += pitch * dt;
  float down = -pitch;
  bool gesture = vertical && ((fabsf(pitch) > FLICK_ONSET && (sudden || wasGesture)) || (btn && pitch > RET_DPS));
  if (gesture) gestureUntil = now + 120;
  if (gesture && !wasGesture && now >= lockUntil) {            // lock where the cursor was ~70 ms before the finger moved
    int o = (hi + 1) % 8; lockX = hX[o]; lockY = hY[o];
  }
  if (gesture) lockUntil = max(lockUntil, now + 120);
  wasGesture = gesture;

  // press: a sudden downward flick
  if (!btn && downArmed && vertical && down > DOWN_DPS && (sudden || wasGesture)) {
    btn = 1; pressT = now; downArmed = false; pressAng = fingerAng + down * dt * 3; pressMin = fingerAng;
    ledFlashUntil = now + 150; lockUntil = now + CLICK_LOCK_MS; DBG("PRESS\n");
  }
  // release: finger came back up by RET_FRACTION of how far it went down (or 10 s safety)
  if (btn) {
    if (fingerAng < pressMin) pressMin = fingerAng;
    float depth = pressAng - pressMin;                         // how far the finger went down (deg)
    bool back = depth > 3 && (fingerAng - pressMin) > depth * RET_FRACTION;
    if ((back && now - pressT > 50) || now - pressT > HOLD_MAX_MS) {
      btn = 0; DBG("%s\n", now - pressT > HOLD_MAX_MS ? "AUTO RELEASE" : "RELEASE");
      gestureUntil = now + 150; lockUntil = max(lockUntil, now + 150);
    }
  }
  // per-gesture statistics for tuning (only printed with DEBUG 1)
  if (fabsf(pitch) > 40) {
    if (!gOn) { gOn = true; gPeakD = gPeakU = gYaw = gRise = 0; gPressed = false; }
    gPeakD = max(gPeakD, down); gPeakU = max(gPeakU, -down); gYaw = max(gYaw, fabsf(yaw)); gRise = max(gRise, rise);
    if (btn) gPressed = true;
  } else if (gOn && fabsf(pitch) < 20) {
    gOn = false;
    DBG("G down %.0f up %.0f yaw %.0f rise %.0f pressed %d\n", gPeakD, gPeakU, gYaw, gRise, gPressed);
  }
  if (!btn && !downArmed && fabsf(pitch) < 30) { downArmed = true; fingerAng = 0; }   // re-arm once the finger is calm

  // --- pointing: integrate only when not in a finger gesture ---
  // dzr() removes the tiny rates below RATE_DZ so the cursor never creeps while the hand is still.
  auto dzr = [](float v) { return fabsf(v) < RATE_DZ ? 0.0f : (v > 0 ? v - RATE_DZ : v + RATE_DZ); };
  if (now >= gestureUntil && now >= lockUntil) {
    angX = constrain(angX + (-dzr(yaw)) * dt, -RANGE_X / 2, RANGE_X / 2);      // edges act as stops
    angY = constrain(angY + (-dzr(pitch)) * dt, -RANGE_Y / 2, RANGE_Y / 2);
  }
  // aim angle -> screen position 0..32767
  float tx = 16384 + angX / (RANGE_X / 2) * 16383, ty = 16384 + angY / (RANGE_Y / 2) * 16383;
  float sp = fabsf(yaw) + fabsf(pitch);
  float a = constrain(0.12f + sp / 250.0f, 0.12f, 1.0f);       // smooth when slow, snappy when fast
  outX += (tx - outX) * a; outY += (ty - outY) * a;
  if (!hInit) { for (int i = 0; i < 8; i++) { hX[i] = outX; hY[i] = outY; } hInit = true; }

  if (now < lockUntil) {                                       // hold the cursor perfectly still
    outX = lockX; outY = lockY;
  }
  hX[hi] = outX; hY[hi] = outY; hi = (hi + 1) % 8;

  // once-a-second status line (DEBUG 1 only)
  static uint32_t dbgT = 0; static float sy = 0, sp2 = 0; static int sn = 0;
  sy += yaw; sp2 += pitch; sn++;
  if (now - dbgT > 1000) {
    DBG("S yaw %.2f pitch %.2f bias %.2f %.2f %.2f ang %.1f %.1f out %d %d btn %d lock %d\n",
      sy / sn, sp2 / sn, bx, by, bz, angX, angY, (int)outX, (int)outY, btn, now < lockUntil);
    dbgT = now; sy = sp2 = 0; sn = 0;
  }
  if (connected) sendPtr();
}
