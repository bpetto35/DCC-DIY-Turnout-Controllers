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

## Files
### LnUnoR4WrapperLib
A custom lib to create Loconet2 objects and manage their lifecycles.
1. Hide all Loconet2 classes
2. Implement the RX/TX activity

### Leader
A sketch read and write Loconet2 messages from/to the Serial1 and the Serial of the UNO R4

### Turnout
A sketch responsible to perform under the Track Control Panel with LEDs and buttons

### Pilot
A sketch responsible to pilot KATO Unitrack turnout

### Tests
Various sketches to validate the board realisation
