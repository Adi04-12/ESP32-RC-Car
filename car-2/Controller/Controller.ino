#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

constexpr uint8_t steeringPin = 34;  // Joystick VRx
constexpr uint8_t throttlePin = 35;  // Joystick VRy
constexpr uint8_t radioChannel = 1;

// Destination: the ESP32 physically installed on the car.
const uint8_t carMac[6] = {0x8C, 0x94, 0xDF, 0x90, 0x60, 0x34};

constexpr bool invertThrottle = true;
constexpr bool invertSteering = false;
constexpr int adcDeadZone = 160;
constexpr int movementThreshold = 65;
constexpr int releaseThreshold = 35;
constexpr int axisLimit = 255;
constexpr uint16_t packetId = 0x5243;

struct DriveCommand {
  uint16_t id;
  int16_t throttle;
  int16_t steering;
};

static_assert(sizeof(DriveCommand) == 6, "Unexpected packet size");

constexpr DriveCommand stopCommand{packetId, 0, 0};

bool ready = false;
int throttleCenter = 0;
int steeringCenter = 0;

int readAxis(uint8_t pin) {
  constexpr int samples = 8;
  int sum = 0;

  for (int sample = 0; sample < samples; ++sample) {
    sum += analogRead(pin);
  }

  return sum / samples;
}

int axisCommand(int reading, int center, bool inverted) {
  const int delta = reading - center;

  if (abs(delta) <= adcDeadZone) {
    return 0;
  }

  const int travel = delta > 0 ? 4095 - center : center;
  const int magnitude = (abs(delta) - adcDeadZone) * axisLimit /
                        (travel - adcDeadZone);
  const int value = delta > 0 ? magnitude : -magnitude;

  return inverted ? -value : value;
}

void setup() {
  Serial.begin(115200);
  Serial.println("REMOTE ESP32 - ESP-NOW controller");

  analogReadResolution(12);
  analogSetPinAttenuation(throttlePin, ADC_11db);
  analogSetPinAttenuation(steeringPin, ADC_11db);

  Serial.println("Leave the joystick centered.");
  delay(700);

  throttleCenter = readAxis(throttlePin);
  steeringCenter = readAxis(steeringPin);

  Serial.printf("Joystick centers: VRy=%d VRx=%d\n",
                throttleCenter, steeringCenter);

  if (throttleCenter < 500 || throttleCenter > 3600 ||
      steeringCenter < 500 || steeringCenter > 3600) {
    Serial.println("Joystick calibration failed. Check wiring and reset.");
    return;
  }

  if (!WiFi.mode(WIFI_STA) ||
      esp_wifi_set_channel(radioChannel, WIFI_SECOND_CHAN_NONE) != ESP_OK ||
      esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW setup failed.");
    return;
  }

  esp_now_peer_info_t car{};
  memcpy(car.peer_addr, carMac, sizeof(carMac));
  car.channel = radioChannel;
  car.ifidx = WIFI_IF_STA;

  if (esp_now_add_peer(&car) != ESP_OK) {
    Serial.println("Could not add the car as an ESP-NOW peer.");
    return;
  }

  ready = true;
  Serial.println("Controller transmitting.");
}

void loop() {
  if (!ready) {
    delay(40);
    return;
  }

  static DriveCommand command = stopCommand;
  static DriveCommand lastPrinted = stopCommand;
  static bool waitForCenter = false;

  const int rawThrottle = readAxis(throttlePin);
  const int rawSteering = readAxis(steeringPin);

  const int throttle = axisCommand(
      rawThrottle, throttleCenter, invertThrottle);
  const int steering = axisCommand(
      rawSteering, steeringCenter, invertSteering);

  const bool stickCentered = abs(throttle) < movementThreshold &&
                             abs(steering) < movementThreshold;
  const bool driving = command.throttle != 0 || command.steering != 0;

  if (stickCentered) {
    command = stopCommand;
    waitForCenter = false;
  } else if (driving) {
    // Hold the selected direction while its joystick axis is pressed.
    const int heldAmount =
        (command.throttle * throttle + command.steering * steering) /
        axisLimit;

    if (heldAmount < releaseThreshold) {
      command = stopCommand;
      waitForCenter = true;
    }
  } else if (!waitForCenter) {
    if (abs(throttle) >= abs(steering)) {
      command.throttle = throttle > 0 ? axisLimit : -axisLimit;
    } else {
      command.steering = steering > 0 ? axisLimit : -axisLimit;
    }
  }

  if (command.throttle != lastPrinted.throttle ||
      command.steering != lastPrinted.steering) {
    Serial.printf("T=%d S=%d | VRy=%d VRx=%d\n",
                  command.throttle, command.steering,
                  rawThrottle, rawSteering);
    lastPrinted = command;
  }

  esp_now_send(carMac, reinterpret_cast<const uint8_t *>(&command),
               sizeof(command));
  delay(40);
}
