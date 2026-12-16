// Include EEPROM
#include <EEPROM.h>
// Include Loconet interface
#include <LocoNet2.h>
#include <LocoNetStreamUnoR4.h>
#include <ln_opc.h>
#include <LocoNetSVCV.h>


// constant
#define LNCV_ARTICLE     1302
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

struct ARTICLE_INFO {
  uint16_t  address;
  uint8_t   enable : 4;
  uint8_t   fault  : 4;
  uint8_t   pulse;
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
      deviceInfo.deviceId = 1;
      deviceInfo.turnout[0].address = 1;
      deviceInfo.turnout[1].address = 2;
      deviceInfo.turnout[2].address = 3;
      deviceInfo.turnout[3].address = 4;
      deviceInfo.turnout[0].enable  = 0;
      deviceInfo.turnout[1].enable  = 0;
      deviceInfo.turnout[2].enable  = 0;
      deviceInfo.turnout[3].enable  = 0;
      deviceInfo.turnout[0].fault   = 0;
      deviceInfo.turnout[1].fault   = 0;
      deviceInfo.turnout[2].fault   = 0;
      deviceInfo.turnout[3].fault   = 0;
      deviceInfo.turnout[0].pulse   = 20;
      deviceInfo.turnout[1].pulse   = 20;
      deviceInfo.turnout[2].pulse   = 20;
      deviceInfo.turnout[3].pulse   = 20;
    } 
  }

  // init serial
  Serial.begin(115200);
  uint8_t maxWaitLoops = 255;
  while(!Serial && maxWaitLoops--)
    delay(20);

  Serial.println("Init PLT Loconet Uno R4 device");
  //locoDevice.setAddress(deviceInfo.deviceId);
  locoDevice.start();

  // init the callbacks for the parser
  locoParser.onPacket(CALLBACK_FOR_ALL_OPCODES, [] (const lnMsg *rxPacket)
    {
        char tmp[100];
        formatMsg(*rxPacket, tmp, sizeof (tmp));
        Serial.print("onPacket: ");
        Serial.println(tmp);
    });
  locoParser.onSwitchRequest([] (uint16_t address, bool output, bool direction)
   {
       Serial.print("Switch Request: ");
       Serial.print(address, DEC);
       Serial.print(':');
       Serial.print(direction ? "Closed" : "Thrown");
       Serial.print(" - ");
       Serial.println(output ? "On" : "Off");
   });

  // init the callbacks for LNCV
  locoCV.onProgrammingStart([] (uint16_t& artNr, uint16_t& modAddr)
    {
      Serial.print("Programming Start: ");
      Serial.print(artNr, DEC);
      Serial.print(':');
      Serial.println(modAddr, DEC);
      return (artNr - LNCV_ARTICLE);
    });
  locoCV.onProgrammingStop([] (uint16_t artNr, uint16_t modAddr)
    {
      Serial.print("Programming Stop: ");
      Serial.print(artNr, DEC);
      Serial.print(':');
      Serial.println(modAddr, DEC);
      return (artNr - LNCV_ARTICLE);
    });
  locoCV.onCVRead([] (uint16_t artNr, uint16_t cv, uint16_t& value)
    {
      Serial.print("CV read: ");
      Serial.print(artNr, DEC);
      Serial.print(':');
      Serial.print(cv, DEC);
      Serial.print(':');
      Serial.println(value, DEC);
      return (artNr - LNCV_ARTICLE);
    });
  locoCV.onCVWrite([] (uint16_t artNr, uint16_t cv, uint16_t value)
    {
      Serial.print("CV write: ");
      Serial.print(artNr, DEC);
      Serial.print(':');
      Serial.print(cv, DEC);
      Serial.print(':');
      Serial.println(value, DEC);
      return (artNr - LNCV_ARTICLE);
    });

  // init the pin for each turnout
  // for (int turnoutIdx=0; turnoutIdx<4; turnoutIdx++) {
  //   pinMode(turnouts[turnoutIdx].buttonPin, INPUT_PULLUP);
  //   digitalWrite(turnouts[turnoutIdx].buttonPin, HIGH); // Write the button is HIGH when released, make test the LOW in the loop() for pressed
  //   pinMode(turnouts[turnoutIdx].ledPin, OUTPUT);
  // }

  Serial.println("Init done");
}

void loop() {
  unsigned long now = millis();
  locoDevice.process();

}

