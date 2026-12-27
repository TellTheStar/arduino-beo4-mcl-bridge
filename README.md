# Beo4 to MCL bridge for Arduino

An Arduino Nano sketch that receives button presses from a Bang & Olufsen Beo4 remote through a B&O IR Eye, forwards them to the amplifier over MCL (Master Control Link) and switches two relays, one for each speaker channel.

This library makes it possible to add additional "rooms" and speakers to an existing system.

This is how the relays are triggered. Both switch together, but each has its own pin and can be [controlled separately](#adding-a-button):
- **Mute** only switches the relays off. It is not sent to the B&O Master.
- **Off** switches the relays off and is sent to the B&O Master.
- All other buttons in the table switch the relays on and are sent to the amplifier.
- Buttons that are not in the button table are forwarded unchanged and leave the relays as they are.

## Components

### B&O IR Eye

The IR Eye receives the signal from the Beo4 and passes it on as pulses on the white wire.

![IR Eye with its five wires: white is DATA to D3, green is +5 V, brown is GND, yellow and blue/grey are not used](images/beo-ir-eye-timer-mute.svg)

| Wire | Signal | Arduino |
|---|---|---|
| White | DATA | D3 |
| Green | +5 V | 5V |
| Brown | GND | GND |
| Yellow | Not used in this build | – |
| Blue/grey | Not used in this build | – |

## Wiring

![Circuit diagram for the supply, MCL cable, IR Eye, two speaker relays and Arduino Nano](images/wiring-two-relays.svg)

The part numbers match the [circuit board](#circuit-board). The optional ESP32 is not shown.

| Arduino | Connects to |
|---|---|
| D2 | MCL signal wire through a 10 kΩ resistor (receive) |
| D3 | IR Eye DATA (white) |
| D4 | Left relay K1, through transistor Q2 (high = on) |
| D6 | Right relay K2, through transistor Q5 (high = on) |
| D8 | Base of a 2N2222A through 1 kΩ (transmit) |
| 5V | 5 V from an L7805CV, which also powers the IR Eye (green) and the relays |
| GND | Common ground: L7805CV, MCL data ground, IR Eye (brown), transistor emitters |


### Components explaination
- **2N2222A** transistors: Q1 pulls the MCL wire low when the Arduino transmits. It also needs 10 kΩ from base to ground. Its collector goes to the MCL signal wire, on the MCL side of the 10 kΩ resistor to D2. Q2 and Q5 switch one relay each.
- **L7805CV** voltage regulator (U1): makes 5 V from the roughly 7 V supply. In the wiring diagram, pink is IN, violet is GND and orange is OUT. C1 and C2 keep it stable.
- **IRF9540N** MOSFET (Q4): protects the circuit if plus and minus of the supply are swapped.
- **Songle SRD-05VDC-SL-C** relays (K1, K2): one for each speaker channel. D1 and D3 protect the transistors when the relays switch off. If you build without the circuit board, you can use ready-made 5 V relay modules that switch on when IN is high: connect D4 and D6 to IN and leave out Q2, Q5, D1, D3 and their resistors.

The MCL wire measured 4.8 V at idle on the system.

**Disconnect the 5V pin before you plug in USB**
(on the circuit board, remove jumper JP1).

## Circuit board

<img src="images/pcb-rev10-top.png" width="360" alt="Top side of the circuit board, revision 10">

A two-layer, 45 × 93.4 mm board for the circuit above, with both relays on the board and an optional place for an ESP32. Fabrication files: [pcb/Beo4_MCL_rev10_gerber.zip](pcb/Beo4_MCL_rev10_gerber.zip).

> **Untested:** revision 10 has not been built or tested yet. The picture is a rendering.

The board has four 3.2 mm holes for M3 screws, one in each corner, centred 3 mm from the edges. Use screws with heads of at most 5.5 mm.

### Bill of materials

All parts are through-hole. Quantities are for one board. Several parts come from the same kits, so check for repeated links before ordering.

The Amazon.se links were found by search on 27 December 2026. Price, stock and exact contents have not been checked. In particular, check the leg order of the 2N2222A, and that the resistor kit contains 1, 10, 22 and 33 kΩ.

| Designator | Qty | Part | Notes | Amazon.se |
|---|:---:|---|---|---|
| A1 | 1 | Arduino Nano, ATmega328P, 5 V | Classic Nano. 3.3 V models do not fit this design | [AZDelivery Nano V3](https://www.amazon.se/dp/B01LWSJBTD) |
| A1 (socket) | 2 | Female header, 1 × 15, 2.54 mm | Recommended, so the Nano can be removed | [Pin header kit](https://www.amazon.se/dp/B0CSJBJZQK) |
| K1, K2 | 2 | Relay, Songle SRD-05VDC-SL-C | Bare relays, not ready-made modules. K1 is left, K2 is right | [Relay, set of 2](https://www.amazon.se/dp/B0745BKY36) |
| U1 | 1 | Voltage regulator L7805CV, TO-220 | Metal tab faces the relays | [L7805CV, pack of 20](https://www.amazon.se/dp/B0831M5RSJ) |
| Q4 | 1 | P-channel MOSFET IRF9540N, TO-220 | Reverse-polarity protection. Metal tab faces R3 and R9. IRF4905 also fits | [IRF9540N, pack of 10](https://www.amazon.se/dp/B086YW4TPD) |
| Q1, Q2, Q5 | 3 | NPN transistor 2N2222A, TO-92 | Leg order must be E-B-C, see [Assembly](#assembly) | [2N2222A, pack of 100](https://www.amazon.se/dp/B07PLJ3PFK) |
| D1, D3 | 2 | Diode 1N4007 | Band matches the line on the board (square pad) | [Diode kit](https://www.amazon.se/dp/B07R9K7K99) |
| C1 | 1 | Ceramic capacitor 0.33 µF, 25 V or higher | Marked 334. No polarity | [Ceramic capacitor kit](https://www.amazon.se/dp/B087785H1J) |
| C2 | 1 | Ceramic capacitor 0.1 µF, 25 V or higher | Marked 104. No polarity | [Ceramic capacitor kit](https://www.amazon.se/dp/B087785H1J) |
| R1, R2, R5, R11 | 4 | Resistor 10 kΩ, 1/4 W | | [Resistor kit](https://www.amazon.se/dp/B07L851T3V) |
| R3, R4, R10 | 3 | Resistor 1 kΩ, 1/4 W | | [Resistor kit](https://www.amazon.se/dp/B07L851T3V) |
| J3, J7 | 2 | Screw terminal, 3-pole, 5 mm pitch | Speakers. 5.08 mm also fits | [Screw terminal kit, 5 mm](https://www.amazon.se/dp/B087RN8FDZ) |
| J1, J2 | 2 | Screw terminal, 3-pole, 2.54 mm pitch | J1 is supply and MCL, J2 is the IR Eye. Takes wires up to about 0.8 mm² | [Screw terminal kit, 2.54 mm](https://www.amazon.se/dp/B0CKYZZHT9) |
| JP1 | 1 | Pin header, 1 × 2, 2.54 mm, with jumper cap | Must be fitted in normal use | [Pin header kit](https://www.amazon.se/dp/B0CSJBJZQK) |
| J5, J6 | 2 | Pin header, 1 × 15, 2.54 mm | Optional, only for expansion | [Pin header kit](https://www.amazon.se/dp/B0CSJBJZQK) |

You also need a B&O IR Eye and a Beo4 remote.

### Board connections

| Terminal | Connects to |
|---|---|
| LEFT: NO, COM, NC (J3) | Left speaker. Break the positive wire: in on COM, out on NO |
| RIGHT: NO, COM, NC (J7) | Right speaker, wired the same way |
| +7V, MCL, GND (J1) | +7V: about 7 V DC from the B&O system. MCL: white/black wire of the MCL cable. GND: shared by the supply's minus and the black wire of the MCL cable, both in the same terminal |
| IR, 5V, GND (J2) | IR Eye. IR: white, 5V: green, GND: brown |

The negative speaker wires bypass the board and must not be connected to GND.

D4 high switches on K1 (left) and D6 high switches on K2 (right). When a relay is off, or the board has no power, COM is connected to NC, so Mute and Off cut a speaker wired to NO. The two channels are separate from each other and from the board's ground. Together the relays draw about 145 mA from 5 V.

### Ordering

The board was prepared for PCBWay. Upload the Gerber zip under *Quick-order PCB*, check these values and leave the rest as they are:

| Field | Value |
|---|---|
| Board type | Single pieces |
| Size | 45 × 93.4 mm |
| Layers | 2 |
| Material | FR-4 |
| Thickness | 1.6 mm |
| Min track/spacing | 6/6 mil |
| Min hole size | 0.3 mm |
| Solder mask / Silkscreen | Green / White |
| Surface finish | HASL with lead (the cheapest, contains lead) |
| Finished copper | 1 oz Cu |

### Assembly

1. Check Q1, Q2, Q5 and, if used, Q3 before soldering. The board is drawn for the leg order E-B-C, with the marking towards you and the legs down. The P2N2222A variant is reversed (C-B-E) and must be turned half a turn.
2. Solder the resistors, D1 and D3 first, then C1, C2, Q1, Q2, Q5, Q4, U1, JP1, the terminals, the Nano headers and finally the relays. The metal tabs of Q4 and U1 must not share a heat sink.
3. Before fitting the Nano, connect the supply and check for 5 V between 5V and GND on the IR terminal.
4. Disconnect the supply and fit the Nano with its USB connector at the edge marked USB.

### USB and jumper JP1

**Remove JP1 before connecting the Nano to a computer.** This separates the computer's 5 V from the board's 5 V. Put it back once the USB cable is unplugged.

### Expansion

- Every Nano pin has its own extra hole just outside the Nano, labelled with the pin name.
- D2, D3, D4, D6 and D8 are already in use, and D5 is used if the ESP32 is fitted.
- A0 is connected to D2 (MCL) and A1 to D3 (IR Eye) for voltage measurement. Use A0 and A1 as inputs only.
- TX1 and RX0 are used by USB, and D13 is also connected to the Nano's LED.

### Optional: ESP32 with WiFi

The board has a place for a Seeed XIAO ESP32C3. **There is no software for it yet:** the sketch does not listen on D5, and the ESP32 needs a program of its own. Leave all of these parts out if you do not use it. The rest of the board is not affected.

| Designator | Qty | Part | Notes | Amazon.se |
|---|:---:|---|---|---|
| A2 | 1 | Seeed XIAO ESP32C3 | USB connector faces the right edge of the board. Connect the supplied antenna | [XIAO ESP32C3](https://www.amazon.se/dp/B0B94JZ2YF) |
| A2 (socket) | 2 | Female header, 1 × 7, 2.54 mm | Recommended, so the module can be removed | [Pin header kit](https://www.amazon.se/dp/B0CSJBJZQK) |
| Q3 | 1 | NPN transistor 2N2222A, TO-92 | Same leg order as Q1, Q2 and Q5 | [2N2222A, pack of 100](https://www.amazon.se/dp/B07PLJ3PFK) |
| D2 | 1 | Schottky diode 1N5817 | Band matches the line on the board (square pad) | [Diode kit](https://www.amazon.se/dp/B07R9K7K99) |
| C3 | 1 | Electrolytic capacitor 470 µF, 16 V | 8 mm diameter, 3.5 mm lead spacing. Long leg to + | [470 µF, pack of 10](https://www.amazon.se/dp/B07X1LKQ62) |
| R6 | 1 | Resistor 1 kΩ, 1/4 W | | [Resistor kit](https://www.amazon.se/dp/B07L851T3V) |
| R7 | 1 | Resistor 10 kΩ, 1/4 W | | [Resistor kit](https://www.amazon.se/dp/B07L851T3V) |
| R8 | 1 | Resistor 22 kΩ, 1/4 W | | [Resistor kit](https://www.amazon.se/dp/B07L851T3V) |
| R9 | 1 | Resistor 33 kΩ, 1/4 W | | [Resistor kit](https://www.amazon.se/dp/B07L851T3V) |

The ESP32 sends from D10 to the Nano's D5 through Q3, and reads the Nano's serial output from TX1 on its D7 (115200 baud). Use the Nano's D5 as an input only.

The ESP32 draws more current from the 7 V supply, especially in short bursts when WiFi transmits. Check that 5 V stays stable and that U1 does not get too hot.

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
{0x001, 0x81, "NAME", SEND, RELAY_UNCHANGED, RELAY_UNCHANGED},
```

Paste it into the table, end the row before it with a comma, and replace `NAME` with a name of at most 10 characters.

| Setting | Values |
|---|---|
| Send to MCL | `SEND` (send), `DONT_SEND` (do not send) |
| Left relay, then right relay | `RELAY_ON` (on), `RELAY_OFF` (off), `RELAY_UNCHANGED` (unchanged) |

The two relay settings are independent. Give them different values to control the relays separately.

Use `ANY_ADDRESS` as the address if the button should match in every mode.
