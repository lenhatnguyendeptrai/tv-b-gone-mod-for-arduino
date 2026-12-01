
#include "main.h"

// ==================================================
// DEFINITIONS
// ==================================================

#define VIS_LED_BLIP_TIME 1
#define TIME_BETWEEN_CODES 205
#define BLIP_TIME 125

#define DUTY_RESOLUTION 8
#define PWM_FREQUENCY 38000

// ==================================================
// VARIABLES
// ==================================================

int buttonStateNA = LOW;
int buttonStateEU = LOW;

int buttonStateNA_again = LOW;
int buttonStateEU_again = LOW;

int region = NA;
int startOver = FALSE;

int numCodes = 0;
int numPairs = 0;

uint32_t carrierFreq = 0;

uint8_t pairsIndex = 0;

uint32_t OnTime = 0;
uint32_t OffTime = 0;

// ==================================================
// WORLD CODES
// ==================================================

extern "C" struct IrCode * NApowerCodes[];
extern "C" struct IrCode * EUpowerCodes[];

extern uint8_t num_NAcodes;
extern uint8_t num_EUcodes;

// ==================================================
// POWER CODE POINTERS
// ==================================================

struct IrCode * pwrCode_ptr = nullptr;

uint32_t * pairsTab_ptr = nullptr;
uint8_t * sequenceTab_ptr = nullptr;


// ==================================================
// SETUP
// ==================================================

void setup() {

  Serial.begin(9600);
  delay(100);

  pinMode(VISLED, OUTPUT);
  pinMode(IRLED, OUTPUT);

  // External 10K pull-down resistors
  pinMode(BUTTON_NA, INPUT);
  pinMode(BUTTON_EU, INPUT);

  digitalWrite(VISLED, LOW);
  digitalWrite(IRLED, LOW);

  // ESP32 Arduino Core 4.0.0 LEDC

  if (!ledcAttach(IRLED, PWM_FREQUENCY, DUTY_RESOLUTION)) {

    Serial.println("ERROR: Cannot attach LEDC to IR pin!");

    while (true) {
      delay(1000);
    }
  }

  ledcWriteTone(IRLED, 0);

  startOver = FALSE;

  Serial.println();
  Serial.println(".....TV-B-Gone on ESP32-C3.....");
  Serial.println("Arduino ESP32 Core 4.0.0");
  Serial.println();

}


// ==================================================
// MAIN LOOP
// ==================================================

void loop() {

  buttonStateNA = digitalRead(BUTTON_NA);
  buttonStateEU = digitalRead(BUTTON_EU);


Start_transmission:

  if (startOver == TRUE) {

    buttonStateNA = buttonStateNA_again;
    buttonStateEU = buttonStateEU_again;

    startOver = FALSE;

    Serial.println();
    Serial.println("Transmission restarting from beginning");
    Serial.println();

  }


  // ==================================================
  // BUTTON DETECTION
  // HIGH = PRESSED
  // LOW  = NOT PRESSED
  // ==================================================

  if (buttonStateNA == HIGH || buttonStateEU == HIGH) {

    delay(250);


    // --------------------------------------------------
    // NORTH AMERICA
    // --------------------------------------------------

    if (buttonStateNA == HIGH) {

      region = NA;

      numCodes = num_NAcodes;

      blinkLEDnTimes(3);

      Serial.println("NA button pressed");

      Serial.print("# of NA POWER-Codes: ");
      Serial.println(numCodes);

    }


    // --------------------------------------------------
    // EUROPE
    // --------------------------------------------------

    else if (buttonStateEU == HIGH) {

      region = EU;

      numCodes = num_EUcodes;

      blinkLEDnTimes(6);

      Serial.println("EU button pressed");

      Serial.print("# of EU POWER-Codes: ");
      Serial.println(numCodes);

    }


    delay(500);


    // ==================================================
    // TRANSMISSION DATABASE
    // ==================================================

    for (int powerCodeCount = 0;
         powerCodeCount < numCodes;
         powerCodeCount++) {


      // --------------------------------------------------
      // SELECT REGION DATABASE
      // --------------------------------------------------

      if (region == NA) {

        pwrCode_ptr = NApowerCodes[powerCodeCount];

      }

      else {

        pwrCode_ptr = EUpowerCodes[powerCodeCount];

      }


      // --------------------------------------------------
      // CHECK CODE POINTER
      // --------------------------------------------------

      if (pwrCode_ptr == nullptr) {

        Serial.println("ERROR: Invalid POWER-Code pointer");

        continue;

      }


      // --------------------------------------------------
      // LOAD CODE DATA
      // --------------------------------------------------

      numPairs = pwrCode_ptr->num_pairs;

      carrierFreq = pwrCode_ptr->carrier_freq;

      pairsTab_ptr = pwrCode_ptr->pairs;

      sequenceTab_ptr = pwrCode_ptr->sequence;


      // --------------------------------------------------
      // CHECK TABLES
      // --------------------------------------------------

      if (pairsTab_ptr == nullptr ||
          sequenceTab_ptr == nullptr) {

        Serial.println("ERROR: Invalid code tables");

        continue;

      }


      // --------------------------------------------------
      // VISIBLE LED BLINK
      // --------------------------------------------------

      digitalWrite(VISLED, HIGH);

      delay(VIS_LED_BLIP_TIME);

      digitalWrite(VISLED, LOW);


      // --------------------------------------------------
      // DEBUG INFORMATION
      // --------------------------------------------------

      DEBUGP(Serial.println());

      DEBUGP(Serial.print("POWER-Code "));

      DEBUGP(Serial.println(powerCodeCount));

      DEBUGP(Serial.print("numPairs: "));

      DEBUGP(Serial.println(numPairs));

      DEBUGP(Serial.print("carrierFreq: "));

      DEBUGP(Serial.println(carrierFreq));


      Serial.print("Transmitting POWER-Code ");

      Serial.print(powerCodeCount);

      Serial.println("...");


      // ==================================================
      // TRANSMIT PAIRS
      // ==================================================

      for (int i = 0; i < numPairs; i++) {

        pairsIndex = sequenceTab_ptr[i];

        pairsIndex = pairsIndex * 2;

        OnTime = pairsTab_ptr[pairsIndex];

        OffTime = pairsTab_ptr[pairsIndex + 1];

        xmitPair(carrierFreq, OnTime, OffTime);

      }


      Serial.println("Done");


      delay(TIME_BETWEEN_CODES - VIS_LED_BLIP_TIME);


      // ==================================================
      // CHECK BUTTONS DURING TRANSMISSION
      // ==================================================

      buttonStateNA_again = digitalRead(BUTTON_NA);

      buttonStateEU_again = digitalRead(BUTTON_EU);


      if (buttonStateNA_again == HIGH ||
          buttonStateEU_again == HIGH) {

        startOver = TRUE;

        break;

      }

    }


    // ==================================================
    // RESTART TRANSMISSION
    // ==================================================

    if (startOver) {

      goto Start_transmission;

    }


    // ==================================================
    // FINISHED DATABASE
    // ==================================================

    Serial.println();

    Serial.println("Finished transmitting database");


    if (region == NA) {

      blinkLEDnTimes(3);

    }

    else {

      blinkLEDnTimes(6);

    }

    delay(500);

  }


  // ==================================================
  // NO BUTTON PRESSED
  // ==================================================

  else {

    ledcWriteTone(IRLED, 0);

    digitalWrite(VISLED, LOW);

  }

}


// ==================================================
// IR TRANSMISSION
// ESP32 Arduino Core 4.0.0
// ==================================================

void xmitPair(uint32_t carFreq,
              uint32_t onTime,
              uint32_t offTime) {

  if (carFreq == 0) {

    delayMicroseconds(onTime);

    delayMicroseconds(offTime);

    return;

  }


  // Generate carrier frequency

  ledcWriteTone(IRLED, carFreq);


  // Carrier ON

  delayMicroseconds(onTime);


  // Carrier OFF

  ledcWriteTone(IRLED, 0);


  delayMicroseconds(offTime);

}


// ==================================================
// VISIBLE LED
// ==================================================

void blinkLEDnTimes(int numBlinks) {

  for (int i = 0; i < numBlinks; i++) {

    digitalWrite(VISLED, HIGH);

    delay(BLIP_TIME);


    digitalWrite(VISLED, LOW);

    delay(BLIP_TIME);

  }

}
