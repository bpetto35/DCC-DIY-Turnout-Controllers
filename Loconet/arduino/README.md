# Arduino and Loconet2 softwares

## Loconet2
All the work is based on a dedicated branch and fork of the mrrwa/Loconet2 at [Loconet2](https://github.com/bpetto35/LocoNet2), branch r4-uno-dev.

## Compil instruction

Clone the Loconet2 library whereever it is suited, easy location is in the Arduino libs folder.

### Turnout
```
arduino-cli compile --libraries "$HOME/Arduino/libraries,Loconet/arduino/LnUnoR4WrapperLib"  --fqbn arduino:renesas_uno:minima Loconet/arduino/turnout
```

### Leader
```
arduino-cli compile --libraries "$HOME/Arduino/libraries,Loconet/arduino/LnUnoR4WrapperLib"  --fqbn arduino:renesas_uno:minima Loconet/arduino/leader
```

## Upload
```
arduino-cli upload --verbose --port $SERIAL_DEV --fqbn arduino:renesas_uno:minima Loconet/arduino/turnout
```