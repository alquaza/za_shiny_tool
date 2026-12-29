# Switch Pokemon ZA Shiny Helper

Uses a microcontroller (ESP32-S3) to act as a controller for the Nintendo Switch and spam certain pre-programmed buttons. Created specifically Pokemon Legends Z-A shiny hunting. Since shinies don't really despawn, you can let this run while you're AFK and (hopefully) come back to a bunch of shinies.

Made by Alex with help from Claude.

## Installation

### Requirements

Hardware:

- ESP32-S3 dev kit
- Make sure the cord can transfer data and not just power

### Setup

I'm not going to go over all the steps for uploading to the ESP32, I'm sure you can find that information elsewhere or already know how if you own it.

Arduino IDE settings (Tools menu):

- Use the COM/UART port for uploading
- Board: ESP32S3 Dev Module
- USB Mode: USB-OTG (TinyUSB)
- USB CDC On Boot: Disabled
- Upload Mode: UART0 / Hardware CDC (upload through the COM/UART port)

## Usage

### How to use

1. Pokemon ZA only recognizes the controller for player one, so first go into the game and position your player as needed
2. Go back to the switch main menu (without quitting the game), navigate to: Controllers > Change Grip/Order
3. Plug the USB/OTG port (the other one) into the switch dock (all this assumes your switch is docked)
4. Register the ESP32 as player one by holding BOOT for at least a second and releasing (sends the signal for L+R)
5. Register your actual switch controller as player two so that you can navigate the switch main menu
6. Open your game again (your player two controller should immediately stop working)
7. Press the boot button however many times as needed to activate the correct mode for what you need (see below)
8. Simply unplug the ESP32 at any time to stop it, then activate your other controller to switch to it automatically

See some online guides and such for information on shiny hunting, I won't go over all of it here. However, I will list some of the common/easy locations that I've tested at the bottom of this document.

### Modes

If your board has the RGB LED on GPIO48, it should show the modes via the light colour as well.

- Mode 0 (white): PAUSED - sends nothing (default on startup or reset)
- Mode 1 (blue): TURBO A - spams A only (reactivates Lysandre lab teleporters)
- Mode 2 (green): BENCH - repeats a sequence of joystick down and A presses (reactivates benches repeatedly, also works for the wild zone 3 building)
- Mode 3 (red): DOWN - holds the joystick down and spams A (used for wild zone 3 stairs, button spam is just to prevent screen sleep which can apparently happen even when you're holding the joystick)
- Mode 4 (purple): BATTLE - holds ZL then presses A, releases both, pauses, and repeats (for the 1000 battles needed for shiny charm)

Note that after each mode change, the board pauses for 1 second before the new mode starts. This is to ensure your stuff isn't screwed up while changing modes.

Options for changing modes:

1. Press the BOOT button on the board to step to the next mode (hold BOOT for 1 second then let go to press L+R once for controller pairing with your switch)
2. Alternatively, with the COM/UART port connected to a computer (the other port still connected to the switch), open a serial monitor at 115200 baud and type 0, 1, 2, 3 or 4 (type g to press L+R once)

## Credit

- switch_ESP32 by esp32beans (https://github.com/esp32beans/switch_ESP32, MIT licence). Files are already included in this project.

## Uses

### Areas I've tried

Lysandre Lab teleporters (use mode 1):

- beldum/metang, honedge/doublade, ekans/arbok, noivern, houndoor/houndoom, elektrike/manectric
- There's some weird stuff about sneaking up on them first to make them spawn before using the teleporters, I don't understand how it works at all but you should look it up before you try this

Wild zone 3 building stairs (use mode 3):

- litleo (alpha), pancham, skiddo, fletchling, flabebe, pidgey, espurr, pikachu, swirlix, spritzee, scatterbug/vivillon (building just outside wild zone), budew, goomy (during rain)

Wild zone 18 roof bench (mode 2):

- bagon/salamence (alpha), fennekin, noibat/noivern, swablu/altaria, lopunny (alpha)

Take a look at Game8's interactive map of Pokemon locations (https://game8.co/games/Pokemon-Legends-Z-A/archives/557774). It's not perfect but is the only interactive map I found that at least tries to show bench ranges.

### Some I haven't tried yet

Wild zones 20 (multiple bench options), 12, 10, 6/11 (bench between the two), 14, 2, 8

Various other wild zone benches

Various rooftop benches where you can get ralts, eevee, abra, dratini, larvitar, and so on
