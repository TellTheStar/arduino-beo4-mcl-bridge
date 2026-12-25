# Beo4 to MCL bridge for Arduino

An Arduino Nano sketch that receives button presses from a Bang & Olufsen Beo4 remote through a B&O IR Eye, forwards them to the amplifier over MCL (Master Control Link) and switches a relay.

- Buttons that are not in the button table are forwarded unchanged and leave the relay as it is.
- **Mute** only switches the relay off. It is not sent to the amplifier.
- **Off** switches the relay off and is sent to the amplifier.
- All other buttons in the table switch the relay on and are sent to the amplifier.

> **Status:** reading MCL and sending to the amplifier were each tested on the real system with an Arduino Uno. This combined version compiles for the Nano and has been tested in simulation, but is not yet confirmed on real hardware.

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

**Disconnect the 5V pin before you plug in USB** (on the circuit board, remove jumper JP1). Do not feed 5 V into VIN, which needs 7–12 V.

Keep these parts as drawn if you change the circuit:

- Never connect D8 straight to the MCL wire. It must go through the 1 kΩ resistor and the transistor.
- Keep the 10 kΩ resistor between D2 and the MCL wire. It protects both the Arduino and the B&O system.
- Do not add a resistor from D2 to ground. It halved the signal and made it unreadable.

## Circuit board

<img src="images/pcb-rev5-top.png" width="420" alt="Top side of the circuit board, revision 5">

A two-layer, 50 × 53.5 mm board for the same circuit, with the relay on the board instead of on a separate module. Fabrication files: [pcb/Beo4_MCL_rev5_gerber.zip](pcb/Beo4_MCL_rev5_gerber.zip).

> **Untested:** revision 5 has not been built or tested yet. The picture is a rendering.

The board has four 3.2 mm holes for M3 screws, centred 3 mm from the edges. Use screws with heads of at most 5.5 mm. The text on the board is partly in Swedish: *till Nano, ta av vid USB* means "to the Nano, remove for USB", and *UT* means "out".

### Bill of materials

All parts are through-hole. Quantities are for one board.

| Designator | Qty | Part | Notes |
|---|:---:|---|---|
| A1 | 1 | Arduino Nano, ATmega328P, 5 V | Classic Nano. 3.3 V models do not fit this design |
| A1 (socket) | 2 | Female header, 1 × 15, 2.54 mm | Recommended, so the Nano can be removed |
| K1 | 1 | Relay, Songle SRD-05VDC-SL-C | Bare relay, not the ready-made module |
| U1 | 1 | Voltage regulator L7805CV, TO-220 | Metal tab faces the Nano |
| Q1, Q2 | 2 | NPN transistor 2N2222A, TO-92 | Leg order must be E-B-C, see [Assembly](#assembly) |
| D1 | 1 | Diode 1N4007 | Band faces the pad marked K |
| R1, R2, R5 | 3 | Resistor 10 kΩ, 1/4 W | |
| R3, R4 | 2 | Resistor 1 kΩ, 1/4 W | |
| J1, J4 | 2 | Screw terminal, 2-pole, 3.5 mm pitch | E.g. Phoenix Contact PT 1,5/2-3,5-H. Wires can be soldered directly instead |
| J2, J3 | 2 | Screw terminal, 3-pole, 3.5 mm pitch | E.g. Phoenix Contact PT 1,5/3-3,5-H. Wires can be soldered directly instead |
| JP1 | 1 | Pin header, 1 × 2, 2.54 mm, with jumper cap | Must be fitted in normal use |
| J5, J6 | 2 | Pin header, 1 × 15, 2.54 mm | Optional, only for expansion |

You also need a B&O IR Eye and a Beo4 remote.

### Board connections

| Terminal | Connects to |
|---|---|
| COM, NC, NO (J3) | High-level speaker signal. Break the positive wire: in on COM, out on NO |
| MCL, GND (J1) | MCL cable. MCL: white/black, GND: black |
| IR, 5V, GND (J2) | IR Eye. IR: white, 5V: green, GND: brown |
| +7V, GND (J4) | About 7 V DC from the B&O system. **Check the polarity: there is no reverse-polarity protection** |

D4 high switches the relay on. When the relay is off, or the board has no power, COM is connected to NC, so Mute and Off cut a speaker signal wired to NO. The relay contacts are not connected to the board's ground.

### Ordering

The board was prepared for PCBWay. Upload the Gerber zip under *Quick-order PCB*, check these values and leave the rest as they are:

| Field | Value |
|---|---|
| Board type | Single pieces |
| Size | 50 × 53.5 mm |
| Layers | 2 |
| Material | FR-4 |
| Thickness | 1.6 mm |
| Min track/spacing | 6/6 mil |
| Min hole size | 0.3 mm |
| Solder mask / Silkscreen | Green / White |
| Surface finish | HASL with lead (the cheapest, contains lead) |
| Finished copper | 1 oz Cu |

### Assembly

1. Check Q1 and Q2 before soldering. The board is drawn for the leg order E-B-C, with the marking towards you and the legs down. The P2N2222A variant is reversed (C-B-E) and must be turned half a turn.
2. Solder the resistors and D1 first, then Q1, Q2, U1, JP1, the terminals, the Nano headers and finally the relay.
3. Before fitting the Nano, connect the supply and check for 5 V between 5V and GND on the IR terminal.
4. Disconnect the supply and fit the Nano with its USB connector at the edge marked USB.

### USB and jumper JP1

**Remove JP1 before connecting the Nano to a computer.** This separates the computer's 5 V from the board's 5 V. Put it back once the USB cable is unplugged.

### Expansion

- Every Nano pin has its own extra hole just outside the Nano, labelled with the pin name.
- D2, D3, D4 and D8 are already in use.
- A0 is connected to D2 (MCL) and A1 to D3 (IR Eye) for voltage measurement. Use A0 and A1 as inputs only.
- TX1 and RX0 are used by USB, and D13 is also connected to the Nano's LED.

## How the signal works

- The MCL wire rests at 4.8 V. A pulse pulls it down to 0 V for about 1.6 ms.
- The information is in the time between pulses, in steps of 3.125 ms.
- The IR Eye and MCL use the same 17-bit telegram: 1 link bit, 8 address bits and 8 command bits. RADIO, for example, is address 0x01 and command 0x81. No translation is needed.
- The amplifier sends back a 40-bit status that appears to include the volume. This is our own interpretation and has not been checked against the display.

## Getting started

1. Clone the repository and keep the folder name `arduino-beo4-mcl-bridge`. The Arduino IDE requires the folder and the sketch to have the same name. If you download the ZIP instead, rename the extracted folder to that name.
2. Open `arduino-beo4-mcl-bridge.ino` in the Arduino IDE.
3. Disconnect the external 5 V supply from the Nano (see [Wiring](#wiring)) and plug in USB.
4. Select **Arduino Nano** and the right port, then upload.
5. Open the Serial Monitor at 115200 baud to see the buttons and MCL traffic.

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
