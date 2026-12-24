#pragma once

#include <functional>

#include <ln_opc.h>
#include <LocoNet2.h>
#include <LocoNetStreamUnoR4.h>
#include <LocoNetSVCV.h>

class LnUnoR4Wrapper
{
public:
    LnUnoR4Wrapper(UART * serialPort, uint8_t rxPin, uint8_t txPin);

    void begin();
    void process(uint32_t now);

    // LocoNetDispatcher callbacks
    void onPacket (uint8_t opCode, std::function<void (const LnMsg *) > callback);
    void onSwitchRequest (std::function<void (uint16_t, bool, bool) > callback);
    void onSwitchReport (std::function<void (uint16_t, bool, bool) > callback);
    void onSwitchState (std::function<void (uint16_t, bool, bool) > callback);

    // LocoNetCV callbacks
    void onProgrammingStart(std::function<int8_t(uint16_t&, uint16_t&)> callback);
    void onProgrammingStop(std::function<int8_t(uint16_t, uint16_t)> callback);
    void onCVRead(std::function<int8_t(uint16_t, uint16_t, uint16_t&)> callback);
    void onCVWrite(std::function<int8_t(uint16_t, uint16_t, uint16_t)> callback);

    // Wrapped methods and functions
    void broadcast(const LnMsg &msg);
    LN_STATUS requestSwitch(uint16_t address, uint8_t output, uint8_t direction);

private:
    void handleRxActivity();
    void handleTxActivity();

private:
    LocoNetBus _locoBus;
    LocoNetDispatcher _locoParser;
    LocoNetCV _locoCV;
    LocoNetStreamUnoR4 _locoDevice;
    uint8_t _rxPin;
    uint8_t _txPin;
    uint32_t _lastRxActivity = 0;
    uint32_t _lastTxActivity = 0;
    uint8_t _rxState;
    uint8_t _txState;
};