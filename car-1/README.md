# Car 1

The original build uses a single joystick remote and an L298N receiver. The recovered remote sketch targets car ESP32 MAC `20:9B:A9:60:DD:AC`.

| Board | Arduino sketch |
| --- | --- |
| ESP32 on the chassis | [Car/Car.ino](Car/Car.ino) |
| ESP32 in the handheld remote | [Controller/Controller.ino](Controller/Controller.ino) |

The right motors connect to `OUT1/OUT2` and the left motors connect to `OUT3/OUT4`. On the remote, connect `VRx` to `GPIO34` and `VRy` to `GPIO35`.

See the shared [components](../README.md#components), [pin-by-pin wiring](../README.md#wiring), and [upload and test instructions](../README.md#upload-and-test). Open the car Serial Monitor at 115200 baud and verify the MAC before powering the motors.
