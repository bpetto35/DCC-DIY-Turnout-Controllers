// leader Loconet implementation
/**
 * Use a LocoNetStreamUnoR4 to read and write loconet messages on the UART serial
 * Use the Serial to read and write loconet messages over the USB
 * 
 * The "onPacket" callback allow to send over the USB the message received by the LocoNetBus
 * 
 * The loop will run the process and callback for the LocoNetBus and, if any data present
 * on the Serial, broadcast them over the LocoNetBus
 */
#include "LnUnoR4Wrapper.h"

#define JMRI_LNET_BAUD 57600

LocoNetMessageBuffer lnSerialSend;

LnUnoR4Wrapper locoWrapper(&Serial1, A0, A1);

void setup() {
    Serial.begin(JMRI_LNET_BAUD);
    locoWrapper.begin();
    locoWrapper.onPacket(CALLBACK_FOR_ALL_OPCODES, [] (const lnMsg *rxPacket)
    {
        uint8_t msgLen = rxPacket->length();
        for (uint8_t x = 0; x < msgLen; x++)
            Serial.write(rxPacket->data[x]);
    });
}

void loop() {
    uint32_t now = millis();
    locoWrapper.process(now);

    while (Serial.available()) {
        uint8_t newByte = Serial.read() & 0xFF; 
        LnMsg * rxPacket = lnSerialSend.addByte (newByte);
        if (rxPacket != nullptr) {
            locoWrapper.broadcast(*rxPacket);
            break;
        }
    }
}
