// Stop with a clear message if the two required Tools-menu settings are wrong.
#if ARDUINO_USB_MODE == 1
#error "Wrong setting: in the Tools menu, set 'USB Mode' to 'USB-OTG (TinyUSB)', then click Upload again."
#endif
#if ARDUINO_USB_CDC_ON_BOOT == 1
#error "Wrong setting: in the Tools menu, set 'USB CDC On Boot' to 'Disabled', then click Upload again."
#endif

#include "switch_ESP32.h"

NSGamepad Gamepad;

// ---------- Timing you can tweak ----------
const uint32_t A_PRESS_MS = 100;           // how long A is held down on each tap
const uint32_t A_RELEASE_MS = 400;         // gap between taps
const uint32_t BENCH_DOWN_MS = 1000;       // BENCH: how long the stick is held down
const uint32_t BENCH_PAUSE_MS = 100;       // BENCH: no input after the stick and after the A taps
const uint32_t BENCH_A_MS = 5000;          // BENCH: how long A is tapped for
const uint32_t ZL_HOLD_MS = 300;           // BATTLE: how long ZL is held before A is tapped (ZL stays held during the tap)
const uint32_t ZL_PAUSE_MS = 100;          // BATTLE: no input after ZL and A are released, before repeating
const uint32_t PAIR_PRESS_MS = 500;        // how long L+R is held for the 'g' command / long press
const uint32_t LONG_PRESS_MS = 1000;       // hold BOOT at least this long to press L+R
const uint32_t MODE_START_DELAY_MS = 1000; // after a mode change, send no input for this long before the mode's loop starts
const uint32_t DEBOUNCE_MS = 200;          // after BOOT is pressed or released, ignore it for this long (bounce)

// ---------- Pins ----------
const uint8_t MODE_BUTTON_PIN = 0; // the BOOT button on ESP32-S3 dev boards

// ---------- Stick values (0 = up/left, 128 = centre, 255 = down/right) ----------
const uint8_t STICK_CENTRE = 128;
const uint8_t STICK_DOWN = 255;

enum Mode : uint8_t
{
  PAUSED = 0,
  TURBO_A,
  BENCH,
  DOWN,
  BATTLE,
  MODE_COUNT
};
const char *MODE_NAMES[MODE_COUNT] = {
    "PAUSED (no input)",
    "TURBO A (tap A)",
    "BENCH (stick down, pause, tap A, pause, repeat)",
    "DOWN (stick down + tap A)",
    "BATTLE (hold ZL, tap A with ZL held, release both, pause, repeat)"};

Mode mode = PAUSED;
uint32_t cycleStart = 0; // when the current mode's loop starts (MODE_START_DELAY_MS after the mode change)
uint32_t pairUntil = 0;

void showMode()
{
#ifdef RGB_BUILTIN
  switch (mode)
  {
  case PAUSED:
    rgbLedWrite(RGB_BUILTIN, 8, 8, 8); // white
    break;
  case TURBO_A:
    rgbLedWrite(RGB_BUILTIN, 0, 0, 16); // blue
    break;
  case BENCH:
    rgbLedWrite(RGB_BUILTIN, 0, 16, 0); // green
    break;
  case DOWN:
    rgbLedWrite(RGB_BUILTIN, 16, 0, 0); // red
    break;
  case BATTLE:
    rgbLedWrite(RGB_BUILTIN, 16, 0, 16); // purple
    break;
  default:
    break;
  }
#endif
  Serial.printf("Mode %u: %s\n", (unsigned)mode, MODE_NAMES[mode]);
}

void setMode(Mode m)
{
  mode = m;
  cycleStart = millis() + MODE_START_DELAY_MS;
  showMode();
}

void handleBootButton()
{
  static bool lastPressed = false;
  static uint32_t lastChange = 0;
  static uint32_t pressStart = 0;
  bool pressed = (digitalRead(MODE_BUTTON_PIN) == LOW);
  uint32_t now = millis();
  // Debounce: act on the first change, then ignore the button for DEBOUNCE_MS
  // (this window restarts on both press and release).
  if (pressed != lastPressed && now - lastChange > DEBOUNCE_MS)
  {
    lastChange = now;
    lastPressed = pressed;
    if (pressed)
    {
      pressStart = now;
    }
    else if (now - pressStart >= LONG_PRESS_MS)
    {
      // Long press: switch to PAUSED and press L+R once (for Change Grip/Order).
      setMode(PAUSED);
      pairUntil = now + PAIR_PRESS_MS;
      Serial.println("Long press: pressing L+R");
    }
    else
    {
      // Short press: next mode.
      setMode((Mode)((mode + 1) % MODE_COUNT));
    }
  }
}

void handleSerial()
{
  while (Serial.available())
  {
    char c = Serial.read();
    if (c >= '0' && c < (char)('0' + MODE_COUNT))
    {
      setMode((Mode)(c - '0'));
    }
    else if (c == 'g' || c == 'G')
    {
      pairUntil = millis() + PAIR_PRESS_MS;
      Serial.println("Pressing L+R");
    }
    else if (c == '?' || c == 'h' || c == 'H')
    {
      Serial.println("0=pause 1=turbo A 2=bench 3=down 4=battle g=press L+R");
      showMode();
    }
  }
}

void setup()
{
  pinMode(MODE_BUTTON_PIN, INPUT_PULLUP);
  Serial.begin(115200); // the COM/UART port, for optional control from a computer

  // Identify to the Switch as a HORI "HORIPAD S" wired controller.
  // The library also tries to set these, but on newer ESP32 cores the board's own USB
  // object is set up after the library and resets them to generic Espressif values,
  // which the Switch ignores. Setting them here, right before USB.begin(), always works.
  USB.VID(0x0F0D);
  USB.PID(0x00C1);
  USB.usbClass(0);
  USB.usbSubClass(0);
  USB.usbProtocol(0);
  USB.usbVersion(0x0200);
  USB.firmwareVersion(0x0572);
  USB.manufacturerName("HORI CO.,LTD.");
  USB.productName("HORIPAD S");

  Gamepad.begin();
  USB.begin(); // the USB/OTG port, which the Switch sees as a gamepad
  Serial.println("USB started as 0f0d:00c1 (HORIPAD S)");
  setMode(PAUSED);
}

void loop()
{
  handleBootButton();
  handleSerial();

  uint32_t now = millis();
  // During the start delay after a mode change, the mode sends no input.
  bool started = (int32_t)(now - cycleStart) >= 0;
  uint32_t elapsed = now - cycleStart; // time since the mode's loop started
  bool aDown = (elapsed % (A_PRESS_MS + A_RELEASE_MS)) < A_PRESS_MS;

  // Start every report from "nothing pressed, stick centred".
  Gamepad.releaseAll();
  Gamepad.leftXAxis(STICK_CENTRE);
  Gamepad.leftYAxis(STICK_CENTRE);

  switch (started ? mode : PAUSED)
  {
  case TURBO_A:
    if (aDown)
      Gamepad.press(NSButton_A);
    break;
  case BENCH:
  {
    // Stick down, pause, tap A for BENCH_A_MS (stick centred), pause, repeat.
    // The pauses make sure down and A are never sent together.
    uint32_t t = elapsed % (BENCH_DOWN_MS + BENCH_PAUSE_MS + BENCH_A_MS + BENCH_PAUSE_MS);
    if (t < BENCH_DOWN_MS)
    {
      Gamepad.leftYAxis(STICK_DOWN);
    }
    else if (t >= BENCH_DOWN_MS + BENCH_PAUSE_MS && t < BENCH_DOWN_MS + BENCH_PAUSE_MS + BENCH_A_MS)
    {
      uint32_t tA = t - (BENCH_DOWN_MS + BENCH_PAUSE_MS); // time since A tapping started
      if (tA % (A_PRESS_MS + A_RELEASE_MS) < A_PRESS_MS)
        Gamepad.press(NSButton_A);
    }
    break;
  }
  case DOWN:
    Gamepad.leftYAxis(STICK_DOWN);
    if (aDown)
      Gamepad.press(NSButton_A);
    break;
  case BATTLE:
  {
    // Hold ZL for ZL_HOLD_MS, then also press A for A_PRESS_MS (ZL still held),
    // release both together, send nothing for ZL_PAUSE_MS, repeat.
    uint32_t t = elapsed % (ZL_HOLD_MS + A_PRESS_MS + ZL_PAUSE_MS);
    if (t < ZL_HOLD_MS + A_PRESS_MS)
      Gamepad.press(NSButton_LeftThrottle); // ZL
    if (t >= ZL_HOLD_MS && t < ZL_HOLD_MS + A_PRESS_MS)
      Gamepad.press(NSButton_A);
    break;
  }
  default:
    break;
  }

  if ((int32_t)(pairUntil - now) > 0)
  {
    Gamepad.press(NSButton_LeftTrigger);  // L
    Gamepad.press(NSButton_RightTrigger); // R
  }

  Gamepad.loop(); // sends the report to the Switch (at most once per millisecond)
  delay(1);
}
