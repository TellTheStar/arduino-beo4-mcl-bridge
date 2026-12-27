/*
 * Beo4 -> IR Eye -> Arduino Nano -> MCL -> amplifier
 *
 * A button press on the remote is received by the IR Eye, looked up in the
 * BUTTONS table and forwarded on the MCL wire and/or used to switch the relays.
 * Each relay has its own pin, so they can be switched together or separately.
 * Buttons that are not in the table are forwarded unchanged.
 *
 * Wiring:
 *   D2  white wire to R1 10 kohm, then MCL signal wire (white/black) (reads)
 *   D3  IR Eye DATA (white)
 *   D4  Left relay (HIGH = on)
 *   D6  Right relay (HIGH = on)
 *   D8  1 kohm to the base of a 2N2222A (transmits). 10 kohm base to GND,
 *       collector to MCL signal wire (white/black) before R1, emitter to GND
 *   5V  from L7805CV OUT, which also powers the IR Eye (green) and relays.
 *       Not VIN, which needs 7-12 V. Disconnect the 5V pin before plugging in USB
 *   GND common point: L7805CV GND, B&O supply ground,
 *       MCL data ground (black), IR Eye (brown), relay GND, emitter
 *
 * Serial Monitor: 115200 baud.
 */

const byte MCL_PIN = 2;
const byte IR_PIN = 3;
const byte LEFT_RELAY_PIN = 4;
const byte RIGHT_RELAY_PIN = 6;
const byte SEND_PIN = 8;          // HIGH pulls the MCL wire low through the transistor


// --------------------------------------------------
// BUTTON TABLE - add more rows here
//
// A button only needs to be listed if it should have a name, switch a relay
// or not be forwarded. All other buttons are sent to MCL anyway.
//
// address, command: printed when an unknown button is pressed.
//                   ANY_ADDRESS = the button matches whatever the address is
//                   (TV mode, radio mode...)
// mcl:              SEND or DONT_SEND to the amplifier
// leftRelay, rightRelay:
//                   RELAY_ON, RELAY_OFF or RELAY_UNCHANGED, one for each relay.
//                   Use different values to control them separately.
// --------------------------------------------------

const unsigned int ANY_ADDRESS = 0xFFFF;
enum { DONT_SEND, SEND };
enum { RELAY_UNCHANGED, RELAY_ON, RELAY_OFF };

struct Button {
  unsigned int address;
  byte command;
  char name[11];                  // at most 10 characters
  byte mcl;
  byte leftRelay;
  byte rightRelay;
};

const Button BUTTONS[] PROGMEM = {
  {ANY_ADDRESS, 0x0D, "Mute",       DONT_SEND, RELAY_OFF, RELAY_OFF},   // relays only
  {ANY_ADDRESS, 0x0C, "Off",        SEND,      RELAY_OFF, RELAY_OFF},
  {ANY_ADDRESS, 0x35, "GO",         SEND,      RELAY_ON,  RELAY_ON},
  {ANY_ADDRESS, 0x60, "VOL+",       SEND,      RELAY_ON,  RELAY_ON},
  {ANY_ADDRESS, 0x64, "VOL-",       SEND,      RELAY_ON,  RELAY_ON},

  {0x001,       0x80, "TV",         SEND,      RELAY_ON,  RELAY_ON},
  {0x001,       0x81, "RADIO",      SEND,      RELAY_ON,  RELAY_ON},
  {0x001,       0x85, "VTape",      SEND,      RELAY_ON,  RELAY_ON},
  {0x001,       0x8A, "Satelite",   SEND,      RELAY_ON,  RELAY_ON},
  {0x001,       0x91, "ATape",      SEND,      RELAY_ON,  RELAY_ON},
  {0x001,       0x92, "CD",         SEND,      RELAY_ON,  RELAY_ON},
  {0x001,       0x93, "Phono",      SEND,      RELAY_ON,  RELAY_ON},
  {0x001,       0x94, "S-ATape",    SEND,      RELAY_ON,  RELAY_ON},
  {0x000,       0x88, "Text",       SEND,      RELAY_ON,  RELAY_ON},

  {0x000,       0x80, "L-TV",       SEND,      RELAY_ON,  RELAY_ON},
  {0x100,       0x80, "L-TV",       SEND,      RELAY_ON,  RELAY_ON},
  {0x101,       0x81, "L-Radio",    SEND,      RELAY_ON,  RELAY_ON},
  {0x005,       0x85, "L-VTape",    SEND,      RELAY_ON,  RELAY_ON},
  {0x000,       0x8A, "L-Satelite", SEND,      RELAY_ON,  RELAY_ON},
  {0x101,       0x91, "L-ATape",    SEND,      RELAY_ON,  RELAY_ON},
  {0x101,       0x92, "L-CD",       SEND,      RELAY_ON,  RELAY_ON},
  {0x101,       0x93, "L-Phono",    SEND,      RELAY_ON,  RELAY_ON},
  {0x101,       0x94, "L-S-ATape",  SEND,      RELAY_ON,  RELAY_ON}
};

const byte BUTTON_COUNT = sizeof(BUTTONS) / sizeof(BUTTONS[0]);


// --------------------------------------------------
// RECEIVER - the same for the IR Eye and MCL
//
// The time between two pulses, in steps of 3.125 ms:
//   1 = the bit becomes 0, 2 = same bit as before, 3 = the bit becomes 1
//   4 = end of telegram, 5 = start of telegram
// --------------------------------------------------

const unsigned int STEP_US = 3125;
const unsigned int MIN_PERIOD_US = 2300;    // anything shorter is noise
const byte QUEUE_SIZE = 64;                 // must be a power of two

struct Receiver {
  volatile unsigned int queue[QUEUE_SIZE];
  volatile byte in = 0;
  volatile byte out = 0;
  volatile unsigned long lastPulse = 0;

  bool inTelegram = false;
  byte bit = 1;
  byte count = 0;                           // number of bits in the telegram
  uint64_t data = 0;

  // Called by the interrupt on every pulse
  void pulse() {
    unsigned long now = micros();
    unsigned long elapsed = now - lastPulse;
    if (elapsed < MIN_PERIOD_US) return;
    lastPulse = now;
    byte next = (in + 1) & (QUEUE_SIZE - 1);
    if (next == out) return;
    queue[in] = elapsed > 65535UL ? 65535U : (unsigned int)elapsed;
    in = next;
  }

  // true when a complete telegram is available in data and count
  bool read() {
    while (out != in) {
      unsigned int elapsed = queue[out];
      out = (out + 1) & (QUEUE_SIZE - 1);
      if (decode(((unsigned long)elapsed + STEP_US / 2) / STEP_US)) return true;
    }
    return false;
  }

  bool decode(byte steps) {
    if (steps == 5) {
      inTelegram = true;
      bit = 1;
      count = 0;
      data = 0;
      return false;
    }
    if (!inTelegram) return false;
    if (steps == 4) {
      inTelegram = false;
      return true;
    }
    if (steps == 1 && bit == 1) bit = 0;
    else if (steps == 3 && bit == 0) bit = 1;
    else if (steps != 2) inTelegram = false;  // corrupt telegram

    data = (data << 1) | bit;
    if (++count > 64) inTelegram = false;
    return false;
  }

  unsigned long quietFor() {
    noInterrupts();
    unsigned long t = micros() - lastPulse;
    interrupts();
    return t;
  }
};

Receiver ir;
Receiver mcl;

void irPulse() { ir.pulse(); }
void mclPulse() { mcl.pulse(); }


// --------------------------------------------------
// TRANSMITTER
// --------------------------------------------------

const byte BUTTON_BITS = 17;                // address (9) + command (8)
const unsigned int PULSE_US = 1562;
const unsigned long IDLE_US = 50000UL;      // MCL must be quiet this long before sending
const unsigned long MAX_WAIT_MS = 1500;     // older button presses are dropped
const byte MAX_PENDING = 4;

unsigned long pending[MAX_PENDING];
byte pendingCount = 0;
unsigned long waitingSince = 0;
unsigned long nextPulse = 0;

unsigned long ownTelegram = 0;              // the last one we sent
bool waitingForEcho = false;

void waitUntil(unsigned long t) {
  while ((long)(micros() - t) < 0) {
  }
}

// One short pulse, then the next pulse after the given number of steps
void sendPulse(byte steps) {
  waitUntil(nextPulse);
  digitalWrite(SEND_PIN, HIGH);
  waitUntil(nextPulse + PULSE_US);
  digitalWrite(SEND_PIN, LOW);
  nextPulse += (unsigned long)steps * STEP_US;
}

void sendTelegram(unsigned long telegram) {
  byte previous = 1;
  nextPulse = micros() + 100;
  sendPulse(1);
  sendPulse(1);
  sendPulse(5);
  for (int8_t i = BUTTON_BITS - 1; i >= 0; i--) {
    byte b = (telegram >> i) & 1;
    sendPulse(b == previous ? 2 : (b ? 3 : 1));
    previous = b;
  }
  sendPulse(4);
  sendPulse(1);
}

void enqueue(unsigned long telegram) {
  // Commands must not pile up while VOL+ is held down
  if (pendingCount > 0 && pending[pendingCount - 1] == telegram) return;
  if (pendingCount >= MAX_PENDING) return;
  if (pendingCount == 0) waitingSince = millis();
  pending[pendingCount++] = telegram;
}

void removeFirst() {
  pendingCount--;
  for (byte i = 0; i < pendingCount; i++) pending[i] = pending[i + 1];
  waitingSince = millis();
}

void handleSending() {
  if (waitingForEcho && mcl.quietFor() > IDLE_US) {
    waitingForEcho = false;
    Serial.println(F("MCL: the transmission could not be read back"));
  }
  if (pendingCount == 0) return;

  if (digitalRead(MCL_PIN) == HIGH && mcl.quietFor() > IDLE_US) {
    ownTelegram = pending[0];
    removeFirst();
    sendTelegram(ownTelegram);
    waitingForEcho = true;
  } else if (millis() - waitingSince > MAX_WAIT_MS) {
    pendingCount = 0;
    Serial.println(F("MCL: the wire is busy or low, nothing sent"));
  }
}


// --------------------------------------------------
// BUTTONS AND SERIAL OUTPUT
// --------------------------------------------------

bool findButton(unsigned long telegram, Button &b) {
  for (byte i = 0; i < BUTTON_COUNT; i++) {
    memcpy_P(&b, &BUTTONS[i], sizeof(Button));
    if (b.command == (byte)telegram &&
        (b.address == ANY_ADDRESS || b.address == (unsigned int)(telegram >> 8))) {
      return true;
    }
  }
  return false;
}

void printHex(unsigned int v, byte digits) {
  Serial.print(F("0x"));
  while (digits-- > 0) Serial.print((v >> (4 * digits)) & 0xF, HEX);
}

void switchRelay(byte pin, byte state) {
  digitalWrite(pin, state == RELAY_ON ? HIGH : LOW);
  Serial.print(state == RELAY_ON ? F(" on") : F(" off"));
}

void buttonPressed(unsigned long telegram) {
  Button b;
  if (!findButton(telegram, b)) {
    enqueue(telegram);
    Serial.print(F("IR: unknown button, sending to MCL. Row for BUTTONS: {"));
    printHex(telegram >> 8, 3);
    Serial.print(F(", "));
    printHex(telegram & 0xFF, 2);
    Serial.println(F(", \"NAME\", SEND, RELAY_UNCHANGED, RELAY_UNCHANGED},"));
    return;
  }

  Serial.print(F("IR: "));
  Serial.print(b.name);

  if (b.leftRelay != RELAY_UNCHANGED) {
    Serial.print(F(", left relay"));
    switchRelay(LEFT_RELAY_PIN, b.leftRelay);
  }
  if (b.rightRelay != RELAY_UNCHANGED) {
    Serial.print(F(", right relay"));
    switchRelay(RIGHT_RELAY_PIN, b.rightRelay);
  }
  if (b.mcl == SEND) {
    enqueue(telegram);
    Serial.print(F(", sending to MCL"));
  }
  Serial.println();
}

void mclTelegram() {
  if (mcl.count == BUTTON_BITS) {
    unsigned long telegram = mcl.data;
    if (waitingForEcho && telegram == ownTelegram) {
      waitingForEcho = false;
      Serial.println(F("MCL: sent"));
      return;
    }
    // If another IR Eye has already sent the same button, do not send it again
    if (pendingCount > 0 && pending[0] == telegram) removeFirst();

    Button b;
    Serial.print(F("MCL: another device sent "));
    if (findButton(telegram, b)) {
      Serial.println(b.name);
    } else {
      printHex(telegram >> 8, 3);
      Serial.print(' ');
      printHex(telegram & 0xFF, 2);
      Serial.println();
    }
    return;
  }

  if (mcl.count == 40) {                    // status from the amplifier
    byte b[5];
    for (byte i = 0; i < 5; i++) b[i] = mcl.data >> (32 - 8 * i);
    Serial.print(F("MCL: status"));
    for (byte i = 0; i < 5; i++) {
      Serial.print(' ');
      printHex(b[i], 2);
    }
    if (b[2] == 0x48 && b[3] == (byte)(0x40 + 2 * b[4])) {
      Serial.print(F(", volume "));
      Serial.print(b[4]);
    }
    Serial.println();
  }
}


// --------------------------------------------------

void setup() {
  digitalWrite(SEND_PIN, LOW);
  pinMode(SEND_PIN, OUTPUT);
  digitalWrite(LEFT_RELAY_PIN, LOW);        // both relays off at startup
  pinMode(LEFT_RELAY_PIN, OUTPUT);
  digitalWrite(RIGHT_RELAY_PIN, LOW);
  pinMode(RIGHT_RELAY_PIN, OUTPUT);
  pinMode(MCL_PIN, INPUT);
  pinMode(IR_PIN, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(MCL_PIN), mclPulse, FALLING);
  attachInterrupt(digitalPinToInterrupt(IR_PIN), irPulse, FALLING);

  Serial.begin(115200);
  Serial.println(F("Beo4 to MCL started."));
  Serial.print(F("MCL wire at idle: "));
  Serial.println(digitalRead(MCL_PIN) ? F("HIGH (correct)") : F("LOW (wrong)"));
}

void loop() {
  if (ir.read() && ir.count == BUTTON_BITS) buttonPressed(ir.data);
  if (mcl.read()) mclTelegram();
  handleSending();
}
