#include "LnUnoR4Wrapper.h"

#define ACTIVITY_TIME 50

LnUnoR4Wrapper::LnUnoR4Wrapper(UART * serialPort, uint8_t rxPin, uint8_t txPin)
    : _locoBus(),
      _locoParser(&_locoBus),
      _locoCV(_locoParser),
      _locoDevice(serialPort, &_locoBus),
      _rxPin(rxPin),
      _txPin(txPin)
{
    _locoDevice.onRxActivity(
        std::bind(&LnUnoR4Wrapper::handleRxActivity, this));

    _locoDevice.onTxActivity(
        std::bind(&LnUnoR4Wrapper::handleTxActivity, this));
}

void LnUnoR4Wrapper::begin()
{
    pinMode(_rxPin, OUTPUT);
    pinMode(_txPin, OUTPUT);

    _rxState = LOW;
    _txState = LOW;

    digitalWrite(_rxPin, _rxState);
    digitalWrite(_txPin, _txState);

    _locoDevice.start();
}

void LnUnoR4Wrapper::process(uint32_t now)
{
    _locoDevice.process();

    // manage RX/TX activities
    if (_rxState == HIGH && (uint32_t)(now - _lastRxActivity) >= ACTIVITY_TIME)
    {
        digitalWrite(_rxPin, _rxState = LOW);
    }
    if (_txState == HIGH && (uint32_t)(now - _lastTxActivity) >= ACTIVITY_TIME)
    {
        digitalWrite(_txPin, _txState = LOW);
    }
}

// LocoNetDispatch callbacks
void LnUnoR4Wrapper::onPacket (uint8_t opCode, std::function<void (const LnMsg *) > callback)
{
    _locoParser.onPacket(opCode, callback);
}
void LnUnoR4Wrapper::onSwitchRequest (std::function<void (uint16_t, bool, bool) > callback)
{
    _locoParser.onSwitchRequest(callback);
}
void LnUnoR4Wrapper::onSwitchReport (std::function<void (uint16_t, bool, bool) > callback)
{
    _locoParser.onSwitchReport(callback);
}
void LnUnoR4Wrapper::onSwitchState (std::function<void (uint16_t, bool, bool) > callback)
{
    _locoParser.onSwitchState(callback);
}

// LNCV callbacks
void LnUnoR4Wrapper::onProgrammingStart(std::function<int8_t(uint16_t&, uint16_t&)> callback)
{
    _locoCV.onProgrammingStart(callback);
}
void LnUnoR4Wrapper::onProgrammingStop(std::function<int8_t(uint16_t, uint16_t)> callback)
{
    _locoCV.onProgrammingStop(callback);
}
void LnUnoR4Wrapper::onCVRead(std::function<int8_t(uint16_t, uint16_t, uint16_t&)> callback)
{
    _locoCV.onCVRead(callback);
}
void LnUnoR4Wrapper::onCVWrite(std::function<int8_t(uint16_t, uint16_t, uint16_t)> callback)
{
    _locoCV.onCVWrite(callback);
}

// broadcast loconet message wrapper
void LnUnoR4Wrapper::broadcast(const LnMsg &msg)
{
    _locoBus.broadcast(msg);
}

// RequestSwitch wrapper
LN_STATUS LnUnoR4Wrapper::requestSwitch(uint16_t address, uint8_t output, uint8_t direction)
{
    return ::requestSwitch(&_locoBus, address, output, direction);
}

// RX/TX Activity callbacks
void LnUnoR4Wrapper::handleRxActivity()
{
    digitalWrite(_rxPin, _rxState=HIGH);
    _lastRxActivity = millis();
}
void LnUnoR4Wrapper::handleTxActivity()
{
    digitalWrite(_txPin, _txState=HIGH);
    _lastTxActivity = millis();
}