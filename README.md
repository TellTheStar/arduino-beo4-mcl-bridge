# Beo4 to MCL bridge for Arduino

An Arduino Nano sketch that receives button presses from a Bang & Olufsen Beo4 remote through a B&O IR Eye, forwards them to the amplifier over MCL (Master Control Link) and switches a relay.

- Buttons that are not in the button table are forwarded unchanged and leave the relay as it is.
- **Mute** only switches the relay off. It is not sent to the amplifier.
- **Off** switches the relay off and is sent to the amplifier.
- All other buttons in the table switch the relay on and are sent to the amplifier.

> **Status:** this version has been tested in simulation, but not yet confirmed on real hardware.

## Components

### B&O IR Eye

The IR Eye receives the signal from the Beo4 and passes it on as pulses on the white wire.

![IR Eye with its five wires: white is DATA to D3, green is +5 V, brown is GND, yellow and blue/grey are not used](images/ir-eye-wires.svg)

| Wire | Signal | Arduino |
|---|---|---|
| White | DATA | D3 |
| Green | +5 V | 5V |
| Brown | GND | GND |
| Yellow | Not used in this build | – |
| Blue/grey | Not used in this build | – |

The wire functions are those of the unit used in this project, so check yours before connecting it. Photos of the same type of unit are in [this Auctionet listing](https://auctionet.com/en/2256392-bang-olufsen-beocenter-9000-speaker-beovox-cx50-1990s-link-system-3-types-2046).

### Transistor and voltage regulator

| 2N2222A | L7805CV |
|:---:|:---:|
| <img src="images/2n2222a.jpg" width="260" alt="2N2222A transistor with its three legs, marked side up"> | <img src="images/l7805cv.jpg" width="260" alt="L7805CV regulator with pink, violet and orange wires"> |
| Pulls the MCL wire low when the Arduino transmits | Makes 5 V from the roughly 7 V supply. Pink is IN, violet is GND, orange is OUT |

The leg order of a 2N2222A differs between manufacturers, so check the datasheet for yours.

### Relay module

![5 V relay module with VCC, GND and IN on one side and NO, COM and NC on the other](images/relay-module.svg)

A 5 V module with a Songle SRD-5VDC-SL-C relay. The order of the pins and terminals varies between modules, so follow the markings on yours.

## Wiring

![Wiring diagram for the MCL cable, IR Eye, relay module, L7805CV and Arduino Nano](images/wiring.svg)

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

### Circuit board

<img src="images/pcb-rev5-top.png" width="420" alt="Top side of the circuit board, revision 5">

A 50 × 53.5 mm board for the same circuit, with the relay on the board instead of on a separate module. This is a rendering of revision 5, which has not been built or tested yet. Resistor numbers on the board can differ from the wiring diagram.

## Getting started

1. Clone the repository and keep the folder name `arduino-beo4-mcl-bridge`. The Arduino IDE requires the folder and the sketch to have the same name. If you download the ZIP instead, rename the extracted folder to that name.
2. Open `arduino-beo4-mcl-bridge.ino` in the Arduino IDE.
3. Select **Arduino Nano** and the right port, then upload.
4. Open the Serial Monitor at 115200 baud to see the buttons and MCL traffic.

No extra libraries are needed.

## Adding a button

Press the button with the Serial Monitor open. An unknown button prints a ready-made row for the `BUTTONS` table in the sketch:

```cpp
{0x001, 0x81, "NAME", SEND, RELAY_UNCHANGED},
```

Paste it into the table, end the row before it with a comma, and replace `NAME` with a name of at most 10 characters.

| Setting | Values |
|---|---|
| Send to MCL | `SEND` (send), `DONT_SEND` (do not send) |
| Relay | `RELAY_ON` (on), `RELAY_OFF` (off), `RELAY_UNCHANGED` (unchanged) |

Use `ANY_ADDRESS` as the address if the button should match in every mode.
