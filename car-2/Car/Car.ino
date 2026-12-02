#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

constexpr uint8_t radioChannel = 1;
constexpr uint16_t packetId = 0x5243;
constexpr int maxPwm = 255;
constexpr unsigned long signalTimeoutMs = 250;

struct Motor {
  uint8_t enablePin;
  uint8_t input1;
  uint8_t input2;
  bool inverted;
};

// Remove the L298N's ENA and ENB jumpers for PWM control.
constexpr Motor rightMotor{25, 26, 27, false};  // ENA, IN1, IN2: OUT1/OUT2
constexpr Motor leftMotor{33, 21, 22, false};   // ENB, IN3, IN4: OUT3/OUT4

struct DriveCommand {
  uint16_t id;
  int16_t throttle;
  int16_t steering;
};

static_assert(sizeof(DriveCommand) == 6, "Unexpected packet size");

struct ReceivedCommand {
  DriveCommand drive;
  uint8_t sender[6];
  unsigned long receivedAt;
};

QueueHandle_t commandQueue = nullptr;
uint8_t carMac[6] = {};
uint8_t controllerMac[6] = {};
bool controllerBound = false;
bool armed = false;
unsigned long lastCommandAt = 0;

bool setupMotor(const Motor &motor);
void setDirection(const Motor &motor, int speed);
void handleCommand(const ReceivedCommand &received);

bool setupMotor(const Motor &motor) {
  pinMode(motor.enablePin, OUTPUT);
  digitalWrite(motor.enablePin, LOW);

  pinMode(motor.input1, OUTPUT);
  pinMode(motor.input2, OUTPUT);
  digitalWrite(motor.input1, LOW);
  digitalWrite(motor.input2, LOW);

  return ledcAttach(motor.enablePin, 1500, 8) &&
         ledcWrite(motor.enablePin, 0);
}

void setDirection(const Motor &motor, int speed) {
  digitalWrite(motor.input1, speed > 0 ? HIGH : LOW);
  digitalWrite(motor.input2, speed < 0 ? HIGH : LOW);
}

void driveCar(int throttle, int steering) {
  static int previousRight = 0;
  static int previousLeft = 0;

  const int mixedRight = throttle - steering;
  const int mixedLeft = throttle + steering;
  const int scale = max(maxPwm, max(abs(mixedRight), abs(mixedLeft)));

  const int rightSpeed = mixedRight * maxPwm / scale *
                         (rightMotor.inverted ? -1 : 1);
  const int leftSpeed = mixedLeft * maxPwm / scale *
                        (leftMotor.inverted ? -1 : 1);

  if (rightSpeed == previousRight && leftSpeed == previousLeft) {
    return;
  }

  // Cut PWM before changing the L298N direction pins.
  ledcWrite(rightMotor.enablePin, 0);
  ledcWrite(leftMotor.enablePin, 0);
  delay(3);

  setDirection(rightMotor, rightSpeed);
  setDirection(leftMotor, leftSpeed);
  ledcWrite(rightMotor.enablePin, abs(rightSpeed));
  ledcWrite(leftMotor.enablePin, abs(leftSpeed));

  previousRight = rightSpeed;
  previousLeft = leftSpeed;

  Serial.printf("T=%d S=%d | OUT1/2 right=%+d OUT3/4 left=%+d\n",
                throttle, steering, rightSpeed, leftSpeed);
}

void receiveCommand(const esp_now_recv_info_t *info,
                    const uint8_t *data, int length) {
  if (length != static_cast<int>(sizeof(DriveCommand)) ||
      memcmp(info->des_addr, carMac, sizeof(carMac)) != 0) {
    return;
  }

  ReceivedCommand received{};
  memcpy(&received.drive, data, sizeof(received.drive));

  if (received.drive.id != packetId ||
      abs(received.drive.throttle) > maxPwm ||
      abs(received.drive.steering) > maxPwm) {
    return;
  }

  memcpy(received.sender, info->src_addr, sizeof(received.sender));
  received.receivedAt = millis();
  xQueueOverwrite(commandQueue, &received);
}

void setup() {
  Serial.begin(115200);
  Serial.println("CAR ESP32 - ESP-NOW receiver");

  const bool rightReady = setupMotor(rightMotor);
  const bool leftReady = setupMotor(leftMotor);
  if (!rightReady || !leftReady) {
    Serial.println("Motor PWM setup failed.");
    return;
  }

  if (!WiFi.mode(WIFI_STA) ||
      esp_wifi_get_mac(WIFI_IF_STA, carMac) != ESP_OK ||
      esp_wifi_set_channel(radioChannel, WIFI_SECOND_CHAN_NONE) != ESP_OK ||
      esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW setup failed.");
    return;
  }

  Serial.printf("Car MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
                carMac[0], carMac[1], carMac[2],
                carMac[3], carMac[4], carMac[5]);

  commandQueue = xQueueCreate(1, sizeof(ReceivedCommand));
  if (commandQueue == nullptr) {
    Serial.println("Could not create command queue.");
    return;
  }

  if (esp_now_register_recv_cb(receiveCommand) != ESP_OK) {
    vQueueDelete(commandQueue);
    commandQueue = nullptr;
    Serial.println("Could not register ESP-NOW receiver.");
    return;
  }

  Serial.println("Waiting for the remote with the joystick centered.");
}

void handleCommand(const ReceivedCommand &received) {
  if (millis() - received.receivedAt >= signalTimeoutMs) {
    return;
  }

  if (controllerBound &&
      memcmp(received.sender, controllerMac, sizeof(controllerMac)) != 0) {
    return;
  }

  if (!armed) {
    if (received.drive.throttle != 0 || received.drive.steering != 0) {
      return;
    }

    memcpy(controllerMac, received.sender, sizeof(controllerMac));
    controllerBound = true;
    armed = true;
    Serial.println("Controller ready.");
  }

  lastCommandAt = received.receivedAt;
  driveCar(received.drive.throttle, received.drive.steering);
}

void loop() {
  if (armed && millis() - lastCommandAt >= signalTimeoutMs) {
    driveCar(0, 0);
    armed = false;
    Serial.println("Signal lost. Center the joystick to resume.");
  }

  ReceivedCommand received;
  if (commandQueue != nullptr &&
      xQueueReceive(commandQueue, &received, 0) == pdTRUE) {
    handleCommand(received);
  }

  delay(5);
}
