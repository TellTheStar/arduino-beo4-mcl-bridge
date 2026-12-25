# Beo4 to MCL bridge for Arduino

An Arduino Nano sketch that receives button presses from a Bang & Olufsen Beo4 remote through a B&O IR Eye, forwards them to the amplifier over MCL (Master Control Link) and switches a relay.

- Buttons that are not in the button table are forwarded unchanged and leave the relay as it is.
- **Mute** only switches the relay off. It is not sent to the amplifier.
- **Off** switches the relay off and is sent to the amplifier.
- All other buttons in the table switch the relay on and are sent to the amplifier.

> **Status:** this version has been tested in simulation, but not yet confirmed on real hardware.

## Wiring

| Arduino | Connects to |
|---|---|
| D2 | MCL signal wire through a 10 kΩ resistor (receive) |
| D3 | IR Eye DATA (white) |
| D4 | Relay IN |
| D8 | Base of a 2N2222A through 1 kΩ (transmit) |
| 5V | 5 V from an L7805CV, which also powers the IR Eye (green) and the relay |
| GND | Common ground: L7805CV, MCL data ground, IR Eye (brown), relay, transistor emitter |

The 2N2222A also needs 10 kΩ from base to ground. Its collector goes to the MCL signal wire, on the MCL side of the 10 kΩ resistor to D2.

The MCL wire measured 4.8 V at idle on the system this was built for. Measure yours before connecting it: the Arduino inputs tolerate at most 5 V.

**Disconnect the 5V pin before you plug in USB.** Do not feed 5 V into VIN, which needs 7–12 V.

## Getting started

1. Clone the repository and keep the folder name `arduino-beo4-mcl-bridge`. The Arduino IDE requires the folder and the sketch to have the same name. If you download the ZIP instead, rename the extracted folder to that name.
2. Open `arduino-beo4-mcl-bridge.ino` in the Arduino IDE.
3. Select **Arduino Nano** and the right port, then upload.
4. Open the Serial Monitor at 115200 baud to see the buttons and MCL traffic.

No extra libraries are needed.

## Adding a button

Press the button with the Serial Monitor open. An unknown button prints a ready-made row for the `KNAPPAR` table in the sketch:

```cpp
{0x001, 0x81, "NAMN", SKICKA, RELA_ORORD},
```

Paste it into the table, end the row before it with a comma, and replace `NAMN` with a name of at most 10 characters.

| Setting | Values |
|---|---|
| Send to MCL | `SKICKA` (send), `SKICKA_INTE` (do not send) |
| Relay | `RELA_PA` (on), `RELA_AV` (off), `RELA_ORORD` (unchanged) |

Use `ALLA` as the address if the button should match in every mode.
