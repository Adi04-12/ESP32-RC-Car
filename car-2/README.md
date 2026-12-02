# Car 2

This chassis uses four 300 RPM brushed DC gear motors, an L298N, and a single joystick remote. The recovered remote sketch targets car ESP32 MAC `8C:94:DF:90:60:34`.

| Board | Arduino sketch |
| --- | --- |
| ESP32 on the chassis | [Car/Car.ino](Car/Car.ino) |
| ESP32 in the handheld remote | [Controller/Controller.ino](Controller/Controller.ino) |

Connect the right front and right rear motors in parallel across `OUT1/OUT2`. Connect the left front and left rear motors in parallel across `OUT3/OUT4`. On the remote, connect `VRx` to `GPIO34` and `VRy` to `GPIO35`.

See the shared [components](../README.md#components), [pin-by-pin wiring](../README.md#wiring), and [upload and test instructions](../README.md#upload-and-test). The car identifies itself as `CAR ESP32 - ESP-NOW receiver` and the remote as `REMOTE ESP32 - ESP-NOW controller` at 115200 baud.
