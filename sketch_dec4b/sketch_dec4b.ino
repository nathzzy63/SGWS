
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_TCS34725.h>
#include <ESP32Servo.h>
#include "HX711.h"

// =====================================
// DUSTY ESP32-S3 PIN CONFIGURATION
// =====================================

// Ultrasonic
#define TRIG_PIN 4
#define ECHO_PIN 5

// I2C
#define SDA_PIN 6
#define SCL_PIN 7

// MQ-2
#define MQ2_PIN 15

// SG90 Servos
#define SERVO_1_PIN 16
#define SERVO_2_PIN 17
#define SERVO_3_PIN 18

// HX711
#define HX711_DT 10
#define HX711_SCK 11

// =====================================
// OBJECTS
// =====================================

Adafruit_SSD1306 display(128, 64, &Wire, -1);

Adafruit_TCS34725 colorSensor(
  TCS34725_INTEGRATIONTIME_50MS,
  TCS34725_GAIN_4X
);

HX711 scale;

Servo servo1;
Servo servo2;
Servo servo3;

// =====================================
// VARIABLES
// =====================================

// Replace 1.0 with your calibrated factor later.
float calibrationFactor = 1.0;

float weight = 0;
float distance = 0;
int gasValue = 0;

bool oledReady = false;
bool colorReady = false;
bool scaleReady = false;

// =====================================
// ULTRASONIC SENSOR
// =====================================

float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(
    ECHO_PIN, HIGH, 30000
  );

  if (duration == 0) {
    return -1;
  }

  return duration * 0.0343 / 2.0;
}

// =====================================
// COLOR SENSOR
// =====================================

String readColor() {
  if (!colorReady) {
    return "Unavailable";
  }

  uint16_t r, g, b, c;

  colorSensor.getRawData(&r, &g, &b, &c);

  if (c < 30) {
    return "Unknown";
  }

  if (r > g && r > b) {
    return "Red";
  }

  if (g > r && g > b) {
    return "Green";
  }

  if (b > r && b > g) {
    return "Blue";
  }

  return "Unknown";
}

// =====================================
// LOAD CELL / HX711
// =====================================

float readWeight() {
  if (!scaleReady) {
    return -1;
  }

  if (!scale.is_ready()) {
    return -1;
  }

  return scale.get_units(5);
}

// =====================================
// OLED DISPLAY
// =====================================

void updateDisplay(
  float currentWeight,
  float currentDistance,
  int currentGas,
  String currentColor
) {
  if (!oledReady) return; 

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println("DUSTY SMART BIN");

  display.drawLine(0, 11, 128, 11, SSD1306_WHITE);

  display.setCursor(0, 16);
  display.print("Weight: ");

  if (currentWeight < 0) {
    display.println("No signal");
  } else {
    display.print(currentWeight, 2);
    display.println(" units");
  }

  display.setCursor(0, 28);
  display.print("Distance: ");

  if (currentDistance < 0) {
    display.println("No echo");
  } else {
    display.print(currentDistance, 1);
    display.println(" cm");
  }

  display.setCursor(0, 40);
  display.print("Gas: ");
  display.println(currentGas);

  display.setCursor(0, 52);
  display.print("Color: ");
  display.println(currentColor);

  display.display();
}

// =====================================
// SETUP
// =====================================

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println("DUSTY SYSTEM INITIALIZATION");
  Serial.println("================================");

  // Ultrasonic
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // MQ-2
  pinMode(MQ2_PIN, INPUT);

  // I2C
  Wire.begin(SDA_PIN, SCL_PIN);

  // OLED
  oledReady = display.begin(
    SSD1306_SWITCHCAPVCC, 0x3C
  );

  if (oledReady) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("DUSTY STARTING...");
    display.display();
    Serial.println("OLED: READY");
  } else {
    Serial.println("OLED: NOT FOUND");
  }

  // Color Sensor
  colorReady = colorSensor.begin();

  Serial.println(
    colorReady ? "TCS34725: READY" :
                 "TCS34725: NOT FOUND"
  );

  // HX711
  scale.begin(HX711_DT, HX711_SCK);

  delay(500);

  scaleReady = scale.is_ready();

  if (scaleReady) {
    scale.set_scale(calibrationFactor);
    scale.tare();

    Serial.println("HX711: READY");
    Serial.println("Load cell tared.");
  } else {
    Serial.println("HX711: NOT DETECTED");
  }

  // Servos
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  servo1.setPeriodHertz(50);
  servo2.setPeriodHertz(50);
  servo3.setPeriodHertz(50);

  servo1.attach(SERVO_1_PIN, 500, 2400);
  servo2.attach(SERVO_2_PIN, 500, 2400);
  servo3.attach(SERVO_3_PIN, 500, 2400);

  // Initial servo positions
  servo1.write(90);
  servo2.write(90);
  servo3.write(90);

  Serial.println("SERVOS: INITIALIZED");

  Serial.println("DUSTY INITIALIZATION COMPLETE");
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  // Read sensors
  distance = readDistance();

  gasValue = analogRead(MQ2_PIN);

  String detectedColor = readColor();

  weight = readWeight();

  // Serial Monitor
  Serial.println();
  Serial.println("========== DUSTY DATA ==========");

  Serial.print("Weight: ");
  if (weight < 0) {
    Serial.println("HX711 NOT READY");
  } else {
    Serial.print(weight, 2);
    Serial.println(" calibrated units");
  }

  Serial.print("Distance: ");
  if (distance < 0) {
    Serial.println("NO ECHO");
  } else {
    Serial.print(distance);
    Serial.println(" cm");
  }

  Serial.print("MQ-2: ");
  Serial.println(gasValue);

  Serial.print("Color: ");
  Serial.println(detectedColor);

  Serial.println("================================");

  // OLED
  updateDisplay(
    weight,
    distance,
    gasValue,
    detectedColor
  );

  delay(500);
}
