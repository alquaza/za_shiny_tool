# Switch Pokemon ZA Shiny Helper

Uses a microcontroller (ESP32-S3) to act as a controller for switch games and spam certain pre-programmed buttons. Created specifically Pokemon Legends Z-A shiny hunting. Since shinies don't really despawn, you can let this run while you AFK and come back to a bunch of shinies.

Made by Alex with help from Claude.


## Requirements
Hardware:
- ESP32-S3 dev kit
- Cord (make sure it can transfer data and not just power)

## Setup and usage
Arduino IDE settings (Tools menu):
- Board:            ESP32S3 Dev Module
- USB Mode:         USB-OTG (TinyUSB)
- USB CDC On Boot:  Disabled
- Upload Mode:      UART0 / Hardware CDC     (upload through the COM/UART port)

### Patterns
If your board has the RGB LED on GPIO48, it should show the modes via the light colour as well.
- Mode 0 (red): PAUSED - sends nothing (default on startup or reset)
- Mode 1 (green): BENCH - holds the left stick DOWN and taps A (reactivates benches repeatedly)
- Mode 2 (blue): TURBO A - taps A only (reactivates Lysandre lab teleporters repeatedly)
- Mode 3 (purple): HOLD DOWN - holds the left stick DOWN only (wild zone 3 ladder reset)

### Changing modes
- Tap the BOOT button on the board to step to the next mode
- Hold BOOT for about 1 second, then let go: pauses and presses L+R once (for HOME > Controllers > Change Grip/Order)
- With the COM/UART port connected to a computer, open a serial monitor at 115200 baud and type 0, 1, 2 or 3. Type g to press L+R once.
- Always starts paused, unplug to stop it

## Credit
- switch_ESP32 by esp32beans (https://github.com/esp32beans/switch_ESP32, MIT licence). Files are already included in this project.
