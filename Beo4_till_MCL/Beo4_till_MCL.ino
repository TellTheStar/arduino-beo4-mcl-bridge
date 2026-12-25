/*
 * Beo4 -> IR Eye -> Arduino Nano -> MCL -> förstärkare
 *
 * En knapp på fjärrkontrollen tas emot av IR-ögat, slås upp i tabellen
 * KNAPPAR och skickas vidare på MCL-ledaren och/eller styr reläet.
 * Knappar som inte finns i tabellen skickas vidare oförändrade.
 *
 * Koppling:
 *   D2  vit sladd till R1 10 kohm, sedan MCL signalledare (vit/svart) (läser)
 *   D3  IR Eye DATA (vit)
 *   D4  Relä IN
 *   D8  1 kohm till basen på 2N2222A (sänder). 10 kohm bas till GND,
 *       kollektor till MCL signalledare (vit/svart) före R1, emitter till GND
 *   5V  från L7805CV OUT, som också matar IR Eye (grön) och relä VCC.
 *       Inte VIN, den behöver 7-12 V. Koppla loss 5V-pinnen innan USB ansluts
 *   GND gemensam punkt: L7805CV GND, B&O-uttagets jord,
 *       MCL datajord (svart), IR Eye (brun), relä GND, emitter
 *
 * Serial Monitor: 115200 baud.
 */

const byte MCL_PIN = 2;
const byte IR_PIN = 3;
const byte RELAY_PIN = 4;
const byte SAND_PIN = 8;          // HIGH drar ner MCL-ledaren via transistorn


// --------------------------------------------------
// KNAPPTABELL - lägg till fler rader här
//
// En knapp behöver bara stå här om den ska ha ett namn, styra reläet eller
// inte skickas vidare. Alla andra knappar skickas till MCL ändå.
//
// adress, kommando: skrivs ut när en okänd knapp trycks in.
//                   ALLA = knappen gäller oavsett adress (TV-läge, radioläge...)
// mcl:              SKICKA eller SKICKA_INTE till förstärkaren
// relä:             RELA_PA, RELA_AV eller RELA_ORORD
// --------------------------------------------------

const unsigned int ALLA = 0xFFFF;
enum { SKICKA_INTE, SKICKA };
enum { RELA_ORORD, RELA_PA, RELA_AV };

struct Knapp {
  unsigned int adress;
  byte kommando;
  char namn[11];                  // högst 10 tecken
  byte mcl;
  byte rela;
};

const Knapp KNAPPAR[] PROGMEM = {
  {ALLA,  0x0D, "Mute",       SKICKA_INTE, RELA_AV},   // bara reläet
  {ALLA,  0x0C, "Off",        SKICKA,      RELA_AV},
  {ALLA,  0x35, "GO",         SKICKA,      RELA_PA},
  {ALLA,  0x60, "VOL+",       SKICKA,      RELA_PA},
  {ALLA,  0x64, "VOL-",       SKICKA,      RELA_PA},

  {0x001, 0x80, "TV",         SKICKA,      RELA_PA},
  {0x001, 0x81, "RADIO",      SKICKA,      RELA_PA},
  {0x001, 0x85, "VTape",      SKICKA,      RELA_PA},
  {0x001, 0x8A, "Satelite",   SKICKA,      RELA_PA},
  {0x001, 0x91, "ATape",      SKICKA,      RELA_PA},
  {0x001, 0x92, "CD",         SKICKA,      RELA_PA},
  {0x001, 0x93, "Phono",      SKICKA,      RELA_PA},
  {0x001, 0x94, "S-ATape",    SKICKA,      RELA_PA},
  {0x000, 0x88, "Text",       SKICKA,      RELA_PA},

  {0x000, 0x80, "L-TV",       SKICKA,      RELA_PA},
  {0x100, 0x80, "L-TV",       SKICKA,      RELA_PA},
  {0x101, 0x81, "L-Radio",    SKICKA,      RELA_PA},
  {0x005, 0x85, "L-VTape",    SKICKA,      RELA_PA},
  {0x000, 0x8A, "L-Satelite", SKICKA,      RELA_PA},
  {0x101, 0x91, "L-ATape",    SKICKA,      RELA_PA},
  {0x101, 0x92, "L-CD",       SKICKA,      RELA_PA},
  {0x101, 0x93, "L-Phono",    SKICKA,      RELA_PA},
  {0x101, 0x94, "L-S-ATape",  SKICKA,      RELA_PA}
};

const byte ANTAL_KNAPPAR = sizeof(KNAPPAR) / sizeof(KNAPPAR[0]);


// --------------------------------------------------
// MOTTAGARE - samma för IR-ögat och MCL
//
// Tiden mellan två pulser, i steg om 3,125 ms:
//   1 = biten blir 0, 2 = samma bit som förut, 3 = biten blir 1
//   4 = slut på telegrammet, 5 = start på telegrammet
// --------------------------------------------------

const unsigned int STEG_US = 3125;
const unsigned int MIN_PERIOD_US = 2300;    // kortare än så är störningar
const byte KO = 64;                         // måste vara en tvåpotens

struct Mottagare {
  volatile unsigned int ko[KO];
  volatile byte in = 0;
  volatile byte ut = 0;
  volatile unsigned long senastePuls = 0;

  bool iTelegram = false;
  byte bit = 1;
  byte antal = 0;                           // antal bitar i telegrammet
  uint64_t data = 0;

  // Anropas av avbrottet vid varje puls
  void puls() {
    unsigned long nu = micros();
    unsigned long tid = nu - senastePuls;
    if (tid < MIN_PERIOD_US) return;
    senastePuls = nu;
    byte nasta = (in + 1) & (KO - 1);
    if (nasta == ut) return;
    ko[in] = tid > 65535UL ? 65535U : (unsigned int)tid;
    in = nasta;
  }

  // true när ett helt telegram ligger i data och antal
  bool las() {
    while (ut != in) {
      unsigned int tid = ko[ut];
      ut = (ut + 1) & (KO - 1);
      if (tolka(((unsigned long)tid + STEG_US / 2) / STEG_US)) return true;
    }
    return false;
  }

  bool tolka(byte steg) {
    if (steg == 5) {
      iTelegram = true;
      bit = 1;
      antal = 0;
      data = 0;
      return false;
    }
    if (!iTelegram) return false;
    if (steg == 4) {
      iTelegram = false;
      return true;
    }
    if (steg == 1 && bit == 1) bit = 0;
    else if (steg == 3 && bit == 0) bit = 1;
    else if (steg != 2) iTelegram = false;  // trasigt telegram

    data = (data << 1) | bit;
    if (++antal > 64) iTelegram = false;
    return false;
  }

  unsigned long tystSedan() {
    noInterrupts();
    unsigned long t = micros() - senastePuls;
    interrupts();
    return t;
  }
};

Mottagare ir;
Mottagare mcl;

void irPuls() { ir.puls(); }
void mclPuls() { mcl.puls(); }


// --------------------------------------------------
// SÄNDARE
// --------------------------------------------------

const byte KNAPP_BITAR = 17;                // adress (9) + kommando (8)
const unsigned int PULS_US = 1562;
const unsigned long LEDIG_US = 50000UL;     // så tyst ska MCL vara före sändning
const unsigned long MAX_VANTAN_MS = 1500;   // äldre knapptryck kastas
const byte MAX_VANTANDE = 4;

unsigned long vantande[MAX_VANTANDE];
byte antalVantande = 0;
unsigned long vantatSedan = 0;
unsigned long nastaPuls = 0;

unsigned long egetTelegram = 0;             // det vi senast sände
bool vantarPaEko = false;

void vantaTill(unsigned long t) {
  while ((long)(micros() - t) < 0) {
  }
}

// En kort puls, och sedan nästa puls efter angivet antal steg
void sandPuls(byte steg) {
  vantaTill(nastaPuls);
  digitalWrite(SAND_PIN, HIGH);
  vantaTill(nastaPuls + PULS_US);
  digitalWrite(SAND_PIN, LOW);
  nastaPuls += (unsigned long)steg * STEG_US;
}

void sand(unsigned long telegram) {
  byte forra = 1;
  nastaPuls = micros() + 100;
  sandPuls(1);
  sandPuls(1);
  sandPuls(5);
  for (int8_t i = KNAPP_BITAR - 1; i >= 0; i--) {
    byte b = (telegram >> i) & 1;
    sandPuls(b == forra ? 2 : (b ? 3 : 1));
    forra = b;
  }
  sandPuls(4);
  sandPuls(1);
}

void laggIKo(unsigned long telegram) {
  // Hålls VOL+ inne ska kommandona inte samlas på hög
  if (antalVantande > 0 && vantande[antalVantande - 1] == telegram) return;
  if (antalVantande >= MAX_VANTANDE) return;
  if (antalVantande == 0) vantatSedan = millis();
  vantande[antalVantande++] = telegram;
}

void taBortForsta() {
  antalVantande--;
  for (byte i = 0; i < antalVantande; i++) vantande[i] = vantande[i + 1];
  vantatSedan = millis();
}

void skotSandning() {
  if (vantarPaEko && mcl.tystSedan() > LEDIG_US) {
    vantarPaEko = false;
    Serial.println(F("MCL: sandningen kunde inte lasas tillbaka"));
  }
  if (antalVantande == 0) return;

  if (digitalRead(MCL_PIN) == HIGH && mcl.tystSedan() > LEDIG_US) {
    egetTelegram = vantande[0];
    taBortForsta();
    sand(egetTelegram);
    vantarPaEko = true;
  } else if (millis() - vantatSedan > MAX_VANTAN_MS) {
    antalVantande = 0;
    Serial.println(F("MCL: ledaren ar upptagen eller lag, inget sant"));
  }
}


// --------------------------------------------------
// KNAPPAR OCH UTSKRIFT
// --------------------------------------------------

bool hittaKnapp(unsigned long telegram, Knapp &k) {
  for (byte i = 0; i < ANTAL_KNAPPAR; i++) {
    memcpy_P(&k, &KNAPPAR[i], sizeof(Knapp));
    if (k.kommando == (byte)telegram &&
        (k.adress == ALLA || k.adress == (unsigned int)(telegram >> 8))) {
      return true;
    }
  }
  return false;
}

void skrivHex(unsigned int v, byte siffror) {
  Serial.print(F("0x"));
  while (siffror-- > 0) Serial.print((v >> (4 * siffror)) & 0xF, HEX);
}

void knappTryckt(unsigned long telegram) {
  Knapp k;
  if (!hittaKnapp(telegram, k)) {
    laggIKo(telegram);
    Serial.print(F("IR: okand knapp, skickas till MCL. Rad till KNAPPAR: {"));
    skrivHex(telegram >> 8, 3);
    Serial.print(F(", "));
    skrivHex(telegram & 0xFF, 2);
    Serial.println(F(", \"NAMN\", SKICKA, RELA_ORORD},"));
    return;
  }

  Serial.print(F("IR: "));
  Serial.print(k.namn);

  if (k.rela != RELA_ORORD) {
    digitalWrite(RELAY_PIN, k.rela == RELA_PA ? HIGH : LOW);
    Serial.print(k.rela == RELA_PA ? F(", rela pa") : F(", rela av"));
  }
  if (k.mcl == SKICKA) {
    laggIKo(telegram);
    Serial.print(F(", skickas till MCL"));
  }
  Serial.println();
}

void mclTelegram() {
  if (mcl.antal == KNAPP_BITAR) {
    unsigned long telegram = mcl.data;
    if (vantarPaEko && telegram == egetTelegram) {
      vantarPaEko = false;
      Serial.println(F("MCL: sant"));
      return;
    }
    // Har ett annat IR-öga redan skickat samma knapp ska den inte skickas igen
    if (antalVantande > 0 && vantande[0] == telegram) taBortForsta();

    Knapp k;
    Serial.print(F("MCL: annan enhet skickade "));
    if (hittaKnapp(telegram, k)) {
      Serial.println(k.namn);
    } else {
      skrivHex(telegram >> 8, 3);
      Serial.print(' ');
      skrivHex(telegram & 0xFF, 2);
      Serial.println();
    }
    return;
  }

  if (mcl.antal == 40) {                    // status från förstärkaren
    byte b[5];
    for (byte i = 0; i < 5; i++) b[i] = mcl.data >> (32 - 8 * i);
    Serial.print(F("MCL: status"));
    for (byte i = 0; i < 5; i++) {
      Serial.print(' ');
      skrivHex(b[i], 2);
    }
    if (b[2] == 0x48 && b[3] == (byte)(0x40 + 2 * b[4])) {
      Serial.print(F(", volym "));
      Serial.print(b[4]);
    }
    Serial.println();
  }
}


// --------------------------------------------------

void setup() {
  digitalWrite(SAND_PIN, LOW);
  pinMode(SAND_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(MCL_PIN, INPUT);
  pinMode(IR_PIN, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(MCL_PIN), mclPuls, FALLING);
  attachInterrupt(digitalPinToInterrupt(IR_PIN), irPuls, FALLING);

  Serial.begin(115200);
  Serial.println(F("Beo4 till MCL startad."));
  Serial.print(F("MCL-ledaren i vila: "));
  Serial.println(digitalRead(MCL_PIN) ? F("HOG (ratt)") : F("LAG (fel)"));
}

void loop() {
  if (ir.las() && ir.antal == KNAPP_BITAR) knappTryckt(ir.data);
  if (mcl.las()) mclTelegram();
  skotSandning();
}
