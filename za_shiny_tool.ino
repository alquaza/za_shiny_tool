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
const uint32_t A_PRESS_MS = 100;     // how long A is held down on each tap
const uint32_t A_RELEASE_MS = 300;   // gap between taps
const uint32_t PAIR_PRESS_MS = 500;  // how long L+R is held for the 'g' command / long press
const uint32_t LONG_PRESS_MS = 1000; // hold BOOT at least this long to press L+R
const uint32_t DEBOUNCE_MS = 200;    // after BOOT is pressed or released, ignore it for this long (bounce)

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
  MODE_COUNT
};
const char *MODE_NAMES[MODE_COUNT] = {
    "PAUSED (no input)",
    "TURBO A (tap A)",
    "BENCH (stick down + tap A)"};

Mode mode = PAUSED;
uint32_t cycleStart = 0;
uint32_t pairUntil = 0;

void showMode()
{
#ifdef RGB_BUILTIN
  switch (mode)
  {
  case PAUSED:
    rgbLedWrite(RGB_BUILTIN, 8, 0, 0);
    break;
  case BENCH:
    rgbLedWrite(RGB_BUILTIN, 0, 16, 0);
    break;
  case TURBO_A:
    rgbLedWrite(RGB_BUILTIN, 0, 0, 16);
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
  cycleStart = millis();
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
      Serial.println("0=pause 1=turbo A 2=bench g=press L+R");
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
  bool aDown = ((now - cycleStart) % (A_PRESS_MS + A_RELEASE_MS)) < A_PRESS_MS;

  // Start every report from "nothing pressed, stick centred".
  Gamepad.releaseAll();
  Gamepad.leftXAxis(STICK_CENTRE);
  Gamepad.leftYAxis(STICK_CENTRE);

  switch (mode)
  {
  case BENCH:
    Gamepad.leftYAxis(STICK_DOWN);
    if (aDown)
      Gamepad.press(NSButton_A);
    break;
  case TURBO_A:
    if (aDown)
      Gamepad.press(NSButton_A);
    break;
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
