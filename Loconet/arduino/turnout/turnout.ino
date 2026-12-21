// Include EEPROM
#include <EEPROM.h>
// Include Loconet interface
#include <LocoNet2.h>
#include <LocoNetStreamUnoR4.h>
#include <ln_opc.h>
#include <LocoNetSVCV.h>


// constant
#define LNCV_ARTICLE     1301
#define BUTTON_THRESHOLD 1000

// PIN assign
// Turnout #1 input and output
#define T1_BUTTON_PIN 7
#define T1_LED_PIN 8
// Turnout #2 input and output
#define T2_BUTTON_PIN 6
#define T2_LED_PIN 9
// Turnout #3 input and output
#define T3_BUTTON_PIN 5
#define T3_LED_PIN 10
// Turnout #4 input and output
#define T4_BUTTON_PIN 4
#define T4_LED_PIN 11


#define EEPROM_ID_SIGN 0x004F4354UL

/*
LOCONET OPC_SW_REQ 
DIR=1 for Closed, GREEN, LOW  -> RED LED should be put between 5V -> LED_PIN (1, 2)
DIR=0 for Thrown, RED, HIGH   -> RED LED should be put between LED_PIN -> GND (3, 4)
*/
const uint8_t lnDirectionToSignal[] = { HIGH, LOW };
const uint8_t signalToLnDirection[] = { 1, 0 };

// Turnout structure
struct Turnout {
  uint8_t buttonPin;
  uint8_t ledPin;
  int buttonState;
  int turnState;
  unsigned long timestamp;
};

// Default and starting values of the turnouts
Turnout turnouts[4] = {
  { T1_BUTTON_PIN, T1_LED_PIN, HIGH, LOW, 0 },
  { T2_BUTTON_PIN, T2_LED_PIN, HIGH, LOW, 0 },
  { T3_BUTTON_PIN, T3_LED_PIN, HIGH, LOW, 0 },
  { T4_BUTTON_PIN, T4_LED_PIN, HIGH, LOW, 0 },
};

struct ARTICLE_INFO {
  uint16_t  address;
  uint8_t   enable;
  uint8_t   writeled;
};

struct DEVICE_INFO {
  uint32_t tag;
  uint32_t version;
  uint32_t deviceId;
  ARTICLE_INFO turnout[4];
};

DEVICE_INFO deviceInfo;

LocoNetBus locoBus;
LocoNetDispatcher locoParser(&locoBus);
LocoNetCV locoCV(locoParser);
LocoNetStreamUnoR4 locoDevice(&Serial1, &locoBus);

/*
LNCV work:
First receive a discovery with a single ArticleNumber/DeviceClass
-> should answer 4 times (one per turnout) with a small delay between each answer (do not bind the discovery callback)
-> when prog is on, it selects an LNCV #0 addr (prog is on, if LNCV #0 addr match one of the turnout)
-> all successive write or read apply only on the selected turnout
-> stop to write/read after the prog is off
*/

int programmedTurnout = -1;

int addressToIndexHelper(int address){
  for (int tidx=0; tidx<4; tidx++) {
    if (address == deviceInfo.turnout[tidx].address)
      return tidx;
  }
  return -1;
}


void setup() {
  // put your setup code here, to run once:
  deviceInfo.deviceId = 1;
  // read eeprom for JMRI info
  if (EEPROM.length()) {
    // read data
    EEPROM.get(0, deviceInfo);
    if (deviceInfo.tag != EEPROM_ID_SIGN) {
      deviceInfo.tag = EEPROM_ID_SIGN;
      deviceInfo.deviceId = 1;
      deviceInfo.turnout[0].address = 1;
      deviceInfo.turnout[1].address = 2;
      deviceInfo.turnout[2].address = 3;
      deviceInfo.turnout[3].address = 4;
      deviceInfo.turnout[0].enable  = 0;
      deviceInfo.turnout[1].enable  = 0;
      deviceInfo.turnout[2].enable  = 0;
      deviceInfo.turnout[3].enable  = 0;
      deviceInfo.turnout[0].writeled = 0;
      deviceInfo.turnout[1].writeled = 0;
      deviceInfo.turnout[2].writeled = 0;
      deviceInfo.turnout[3].writeled = 0;
      EEPROM.put(0, deviceInfo);
    }     
  }

  // init serial
  Serial.begin(115200);
  uint8_t maxWaitLoops = 255;
  while(!Serial && maxWaitLoops--)
    delay(20);

  Serial.println("Init CMD Loconet Uno R4 device");
  locoDevice.start();

  // init the callbacks for the parser
  locoParser.onPacket(CALLBACK_FOR_ALL_OPCODES, [] (const lnMsg *rxPacket)
    {
        char tmp[100];
        formatMsg(*rxPacket, tmp, sizeof (tmp));
        Serial.print("onPacket: ");
        Serial.println(tmp);
    });
  locoParser.onSwitchState([] (uint16_t address, bool output, bool direction)
    {
        Serial.print("Switch state ");
        Serial.print(address, DEC);
        Serial.print(": ");
        Serial.print(direction ? "Closed" : "Thrown");
        Serial.print(" - ");
        Serial.println(output ? "On" : "Off");

        int turnoutIdx = addressToIndexHelper(address);
        if (turnoutIdx >= 0) {
          int newState = lnDirectionToSignal[direction]; // (direction == 1) ? LOW : HIGH;
          turnouts[turnoutIdx].turnState = newState;
          digitalWrite(turnouts[turnoutIdx].ledPin, turnouts[turnoutIdx].turnState);
        }
    });
  locoParser.onSwitchReport([] (uint16_t address, bool output, bool direction)
    {
        Serial.print("Switch report ");
        Serial.print(address, DEC);
        Serial.print(": ");
        Serial.print(direction ? "Closed" : "Thrown");
        Serial.print(" - ");
        Serial.println(output ? "On" : "Off");

        int turnoutIdx = addressToIndexHelper(address);
        if (turnoutIdx >= 0) {
          int newState = lnDirectionToSignal[direction]; // (direction == 1) ? LOW : HIGH;
          turnouts[turnoutIdx].turnState = newState;
          digitalWrite(turnouts[turnoutIdx].ledPin, turnouts[turnoutIdx].turnState);
        }
    });


  // init the callbacks for LNCV
  locoCV.onProgrammingStart([] (uint16_t& artNr, uint16_t& modAddr)
    {
      Serial.print("Programming Start: ");
      Serial.println(modAddr, DEC);

      programmedTurnout = -1; // erase an old unfinish request
      if (0 == (artNr - LNCV_ARTICLE)) {
        programmedTurnout = addressToIndexHelper(modAddr);
      }
      return (programmedTurnout >= 0 ? 0 : -1);
    });
  locoCV.onProgrammingStop([] (uint16_t artNr, uint16_t modAddr)
    {
      Serial.print("Programming Stop: ");
      Serial.println(modAddr, DEC);
      if (0 == (artNr - LNCV_ARTICLE) && programmedTurnout >= 0) {
        programmedTurnout = -1;
        return 0;
      }
      return -1;
    });
  locoCV.onCVRead([] (uint16_t artNr, uint16_t cv, uint16_t& value)
    {
      Serial.print("CV read: ");
      Serial.println(cv, DEC);
      if (0 == (artNr - LNCV_ARTICLE) && programmedTurnout >= 0) {
        if (cv == 0) {
          value = deviceInfo.turnout[programmedTurnout].address;
          return 0;
        }
        if (cv == 1) {
          value = deviceInfo.turnout[programmedTurnout].enable;
          return 0;
        }
        if (cv == 2) {
          value = deviceInfo.turnout[programmedTurnout].writeled;
          return 0;
        }
      }
      return -1;
    });
  locoCV.onCVWrite([] (uint16_t artNr, uint16_t cv, uint16_t value)
    {
      Serial.print("CV write: ");
      Serial.print(cv, DEC);
      Serial.print(": ");
      Serial.println(value, DEC);
      if (0 == (artNr - LNCV_ARTICLE) && programmedTurnout >= 0) {
        if (cv == 2) {
          deviceInfo.turnout[programmedTurnout].writeled = value;
          // write the deviceInfo on the EEPROM
          EEPROM.put(0, deviceInfo);
          return 0;
        }
        if (cv == 1) {
          deviceInfo.turnout[programmedTurnout].enable = value;
          // write the deviceInfo on the EEPROM
          EEPROM.put(0, deviceInfo);
          return 0;
        }
        if (cv == 0) {
          deviceInfo.turnout[programmedTurnout].address = value;
          // write the deviceInfo on the EEPROM
          EEPROM.put(0, deviceInfo);
          return 0;
        }
        return -1;
      }
      return -1;
    });

  // init the pin for each turnout
  for (int turnoutIdx=0; turnoutIdx<4; turnoutIdx++) {
    pinMode(turnouts[turnoutIdx].buttonPin, INPUT_PULLUP);
    digitalWrite(turnouts[turnoutIdx].buttonPin, HIGH); // Write the button is HIGH when released, make test the LOW in the loop() for pressed
    pinMode(turnouts[turnoutIdx].ledPin, OUTPUT);
  }

  Serial.println("Init done");
}

void loop() {
  unsigned long now = millis();
  locoDevice.process();

  // for each turnout, read the button
  for (int turnoutIdx=0; turnoutIdx<4; turnoutIdx++) {

    if (turnouts[turnoutIdx].timestamp + BUTTON_THRESHOLD < now) {
      turnouts[turnoutIdx].buttonState = digitalRead(turnouts[turnoutIdx].buttonPin);
      if (turnouts[turnoutIdx].buttonState == LOW) {
        // change the state of the turnout
        turnouts[turnoutIdx].timestamp = now;
        Serial.print(turnoutIdx, DEC);
        Serial.print(": Address: ");
        Serial.print(deviceInfo.turnout[turnoutIdx].address, DEC);
        Serial.print(" toggling to ");
        turnouts[turnoutIdx].turnState = (turnouts[turnoutIdx].turnState == LOW) ? HIGH : LOW;
        Serial.println((turnouts[turnoutIdx].turnState == LOW) ? "Closed" : "Thrown");
        if (deviceInfo.turnout[turnoutIdx].writeled)
          digitalWrite(turnouts[turnoutIdx].ledPin, turnouts[turnoutIdx].turnState);
        if (deviceInfo.turnout[turnoutIdx].enable) {
          requestSwitch(&locoBus, deviceInfo.turnout[turnoutIdx].address, 1, signalToLnDirection[turnouts[turnoutIdx].turnState]);
          delay(6);
          requestSwitch(&locoBus, deviceInfo.turnout[turnoutIdx].address, 0, signalToLnDirection[turnouts[turnoutIdx].turnState]);
        }
      }
    }
  }
}

