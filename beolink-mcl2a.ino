/*
  Bang & Olufsen Beo4 - BeoLink MCL2A (Master Control Link) - Data Bus Decoder

  Description: 
  This Arduino sketch decodes data from a Bang & Olufsen Beo4 remote received through a BeoLink MCL2A IR Eye, identifies which button was pressed by comparing the received pulse pattern to a predefined lookup table, and controls a relay accordingly. Recognized commands are printed to the Serial Monitor, while unknown commands are displayed so they can easily be added to the decoder's button database. The relay is switched ON for most commands and OFF when the Mute or Off buttons are received.

  Connections: 
    B&O IR Eye -> Arduino:
      DATA (white) -> D3
      +5V (green) -> +5V
      GND (brown) -> GND

  Relay -> Arduino
    Relay IN signal -> D4
    +5V -> +5V
    GND -> GND

  Arduino Serial Monitor:
    115200 baud
*/

const byte DATA_PIN = 3;
const byte RELAY_PIN = 4;


// --------------------------------------------------
// Key table
// --------------------------------------------------

const char* keys[] =
{
  "GO",
  "TV",
  "L-TV",
  "RADIO",
  "CD",
  "VOL+",
  "VOL-",
  "Phono",
  "VTape",
  "Satelite",
  "Text",
  "L-Radio",
  "L-TV",
  "L-CD",
  "L-ATape",
  "L-S-ATape",
  "ATape",
  "S-ATape",
  "L-VTape",
  "L-Phono",
  "L-Satelite",
  "Mute",
  "Off"
};


const char* codes[] =
{
  // GO
  "1111191113131313131313151113151311151115171",

  // TV
  "1111191113131313131313151311131313131313171",

  //L-TV
  "1111191113131313131511151311131313151115171",

  //L-Phono
  "1111191311131313131313151311131511131513171",

  //L-Satelite
  "1111191113131313131313131511131315111511171",

  //Mute
  "1111191113131313131313151113131315131115171",

  //Off
  "1111191113131313131313151113131315131113171"
};


const byte NUMBER_OF_KEYS = sizeof(keys) / sizeof(keys[0]);


// --------------------------------------------------
// Interrupt buffer
// --------------------------------------------------

volatile uint16_t pulse[100];
volatile byte pulseCount = 0;
volatile unsigned long lastEdge = 0;


// --------------------------------------------------
// Interrupt
// --------------------------------------------------

void dataISR()
{
  unsigned long now = micros();

  if (pulseCount < 100)
  {
    pulse[pulseCount++] = now - lastEdge;
  }

  lastEdge = now;
}


// --------------------------------------------------
// Puls -> symbol
// --------------------------------------------------

char classifyPulse(uint16_t t)
{
  if (t < 2500)
    return '1';

  if (t < 6000)
    return '3';

  if (t < 9000)
    return '5';

  if (t < 12500)
    return '7';

  if (t < 16000)
    return '9';

  return '-';
}


// --------------------------------------------------
// Compare button with table
// --------------------------------------------------

int findKey(char *message)
{
  for (byte i = 0; i < NUMBER_OF_KEYS; i++)
  {
    if (strcmp(message, codes[i]) == 0)
      return i;
  }

  return -1;
}


// --------------------------------------------------
// Setup
// --------------------------------------------------

void setup()
{
  Serial.begin(115200);

  pinMode(DATA_PIN, INPUT_PULLUP);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  

  lastEdge = micros();

  attachInterrupt(
    digitalPinToInterrupt(DATA_PIN),
    dataISR,
    CHANGE
  );


  Serial.println();
  Serial.println("==============================");
  Serial.println(" B&O Beo4 Decoder");
  Serial.println("==============================");
}


// --------------------------------------------------
// Loop
// --------------------------------------------------

void loop()
{
  noInterrupts();

  byte count = pulseCount;
  unsigned long last = lastEdge;

  interrupts();


  // Telegram klart
  if (count > 5 && (micros() - last) > 25000)
  {

    noInterrupts();

    byte n = pulseCount;
    pulseCount = 0;

    interrupts();



    char message[80];

    byte index = 0;


    // Hoppa över första pulsen
    for (byte i = 1; i < n; i++)
    {
      if (index < sizeof(message)-1)
      {
        message[index++] = classifyPulse(pulse[i]);
      }
    }

    message[index] = '\0';



    Serial.print("Kod: ");
    Serial.println(message);



    int key = findKey(message);


    if (key >= 0){
      Serial.print("Knapp: ");
      Serial.println(keys[key]);

      if(keys[key] == "Off" || keys[key] == "Mute"){
        Serial.println("Relay off");
        digitalWrite(RELAY_PIN, LOW);

      }else{
        Serial.println("Relay on");
        digitalWrite(RELAY_PIN, HIGH);

      }

    }else
    {
      Serial.println("Knapp: Okänd");
      Serial.println();

      Serial.print("Lägg till i keys[]: ");
      Serial.println("\"NY_KNAPP\",");
      Serial.print("Lägg till i codes[]: ");
      Serial.print("\"");
      Serial.print(message);
      Serial.println("\",");
    }


    Serial.println("------------------------------");
  }
}
