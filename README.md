# ESP32-RC-Car
Wireless joystick-controlled ESP32 robotic cars using ESP-NOW, featuring real-time motor control and PWM speed regulation.

## Builds

| Build | Car sketch | Remote sketch | Car ESP32 MAC |
| --- | --- | --- | --- |
| [Car 1](car-1/README.md) | [Car.ino](car-1/Car/Car.ino) | [Controller.ino](car-1/Controller/Controller.ino) | `20:9B:A9:60:DD:AC` |
| [Car 2](car-2/README.md) | [Car.ino](car-2/Car/Car.ino) | [Controller.ino](car-2/Controller/Controller.ino) | `8C:94:DF:90:60:34` |

Each handheld remote uses one two-axis joystick. The remote sends directional commands over ESP-NOW on channel 1. The receiver drives right and left motor channels at up to 255 PWM and stops the drive after 250 ms without a valid command.

## Components

| Part | Quantity per build |
| --- | --- |
| Classic ESP32-WROOM DevKit | 2, one remote and one on the car |
| Analog joystick module with `VRx` and `VRy` | 1 |
| L298N dual H-bridge module | 1 |
| Brushed DC gear motors, matching wheels, and chassis | One or two motors per side, according to the chassis |
| Motor battery and power switch | 1 each, sized for the motors and driver |
| Regulated 5 V supply for L298N logic | 1 |
| ESP32 USB cables or USB power supplies and hookup wire | As needed |

Car 2 uses four 300 RPM gear motors. For two motors per side, check the sum of both motors' stall currents against the driver channel's current and thermal limits.

## Wiring

### Remote ESP32 and joystick

| Joystick pin | Remote ESP32 connection |
| --- | --- |
| `VCC` or `+` | `3V3` |
| `GND` | `GND` |
| `VRx` | `GPIO34` for left and right |
| `VRy` | `GPIO35` for forward and reverse |
| `SW` | Leave disconnected |

Power the remote ESP32 by USB. The two ESP32 boards communicate wirelessly.

### Car ESP32 and L298N

Remove the `ENA` and `ENB` jumpers for PWM control. Connect the GPIO wires to the named enable signal pins.

| L298N control pin | Car ESP32 |
| --- | --- |
| `ENA` | `GPIO25` |
| `IN1` | `GPIO26` |
| `IN2` | `GPIO27` |
| `ENB` | `GPIO33` |
| `IN3` | `GPIO21` |
| `IN4` | `GPIO22` |

| L298N output pair | Motor side |
| --- | --- |
| `OUT1` and `OUT2` | Right wheels |
| `OUT3` and `OUT4` | Left wheels |

Wire each motor across its own side's pair. With two motors per side, connect them in parallel across that pair. Verify that each wheel turns in the vehicle's forward direction when commanded forward. Correct an individual wheel's direction by swapping its motor leads with power off.

### Motor and logic power

For the external logic supply shown below, remove the separate **`5V-EN`** regulator jumper. Power the car ESP32 through USB and share ground with the motor driver.

| L298N screw terminal | Connection |
| --- | --- |
| `+12V` or `VS` | Motor battery positive through the switch |
| `GND` | Motor battery negative, car ESP32 `GND`, and regulated 5 V supply negative |
| `+5V` | External regulated 5 V supply positive |

The `+12V` marking identifies the motor supply terminal. Choose the actual battery voltage for the motors and driver. Keep the motor battery voltage off the ESP32 power and signal pins.

## Upload and test

1. Use Arduino IDE with the Espressif **esp32 3.3.x** board package. For a generic ESP32-WROOM DevKit, select **ESP32 Dev Module**. Each sketch is already in a folder with its matching Arduino sketch name.
2. With motor power off, connect the **car** ESP32 by itself and upload the matching build's `Car/Car.ino`. Open its Serial Monitor at **115200 baud** and confirm the `Car MAC` matches the build table.
3. Connect the **remote** ESP32 by itself and upload the same build's `Controller/Controller.ino`. Leave the stick centered while it calibrates. If you replace a car ESP32, copy its printed MAC address into a local copy of that remote sketch before uploading it.
4. With the stick centered, wait for **`Controller ready.`** on the car. Lift the wheels before enabling motor power.
5. Test forward, backward, right, and left, returning to center between commands. Confirm that the motor drive cuts out when the remote loses power.

| Stick command | Right output pair | Left output pair |
| --- | --- | --- |
| Forward | +255 | +255 |
| Backward | -255 | -255 |
| Right | -255 | +255 |
| Left | +255 | -255 |
| Center | 0 | 0 |

The numbers are signed motor commands printed by the receiver. If one wheel turns and a second wheel wired to the same pair stays still, test the stationary motor alone on that output pair.

## References

- [Espressif ESP32-DevKitC pinout](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html)
- [Espressif Arduino-ESP32 installation](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html)
- [STMicroelectronics L298 datasheet](https://www.st.com/resource/en/datasheet/l298.pdf)
- [L298N module jumper and terminal guide](https://lastminuteengineers.com/l298n-dc-stepper-driver-arduino-tutorial/)
