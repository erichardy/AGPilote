#include "HardwareSerial.h"
#include <Arduino.h>

// For ESP32 WROOM32 : PIN_SDA = 21 ; PIN_SCL = 22
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#define WIRE Wire
/* */
Adafruit_SSD1306 display = Adafruit_SSD1306(128, 32, &WIRE);

#include <Encoder.h>
#define PIN_CLK 2 // encoder A (INT0)
#define PIN_DT 3  // encoder B (INT1)
#define PIN_SW 4  // push button
// --- Encoder (state-table decoding, robust against contact bounce) ---
volatile int16_t position = 0;
volatile uint8_t lastState = 0;
volatile int8_t accumulator = 0;

// Lookup table: index = (previous state << 2) | new state
static const int8_t TRANSITION_TABLE[16] = {0,  -1, 1, 0, 1, 0, 0,  -1,
                                            -1, 0,  0, 1, 0, 1, -1, 0};

void readEncoder() {
  uint8_t newState = (digitalRead(PIN_CLK) << 1) | digitalRead(PIN_DT);
  accumulator += TRANSITION_TABLE[(lastState << 2) | newState];
  lastState = newState;
  // One mechanical detent = 4 transitions (standard KY-040 encoder)
  if (accumulator >= 4) {
    position++;
    accumulator = 0;
  } else if (accumulator <= -4) {
    position--;
    accumulator = 0;
  }
}

// --- Button with debounce ---
bool buttonPressed = false;
unsigned long lastChangeTime = 0;
int clickCount = 0;

// BTS7960: pins 9 and 10 share Timer1, so they get the same PWM frequency.
#define PIN_R_EN 7  // right half-bridge enable
#define PIN_L_EN 8  // left half-bridge enable
#define PIN_RPWM 9  // PWM forward
#define PIN_LPWM 10 // PWM reverse

// --- Motor settings ---
const int8_t SPEED_STEP = 5;    // % per encoder detent
const int8_t SPEED_LIMIT = 100; // max speed in %

// Apply a speed in percent (-100..100) to the BTS7960
void setMotorSpeed(int8_t speedPercent) {
  uint8_t pwm = map(abs(speedPercent), 0, 100, 0, 255);
  if (speedPercent > 0) {
    analogWrite(PIN_LPWM, 0);
    analogWrite(PIN_RPWM, pwm);
  } else if (speedPercent < 0) {
    analogWrite(PIN_RPWM, 0);
    analogWrite(PIN_LPWM, pwm);
  } else {
    analogWrite(PIN_RPWM, 0);
    analogWrite(PIN_LPWM, 0);
  }
}

void drawScreen(int8_t speedPercent) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(F("BTS7960 motor"));

  display.setTextSize(2);
  display.setCursor(0, 15);
  display.print(speedPercent);
  display.print(F("%"));

  display.setTextSize(1);
  display.setCursor(50, 15);
  if (speedPercent > 0)
    display.print(F("Forward"));
  else if (speedPercent < 0)
    display.print(F("Reverse"));
  else
    display.print(F("Stopped"));
  display.display();
}

/*
#include <BTS7960.h>
BTS7960 motorController(EN, L_PWM, R_PWM);

void motor() {
  motorController.Enable();

  for (int speed = 0; speed < 255; speed += 10) {
    motorController.TurnLeft(speed);
    delay(100);
  }
  motorController.Stop();
  for (int speed = 255; speed > 0; speed -= 10) {
    motorController.TurnLeft(speed);
    delay(100);
  }
  motorController.Stop();
  motorController.Disable();
  delay(5000);
}
*/

int i;

void setup() {
  //
  Serial.begin(115200);
  delay(500);
  Serial.println("UNO : Encoder still READY !!!");
  delay(1000);
  //
  /* */
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C); // Address 0x3C for 128x32
  display.display();
  delay(100);
  // display.setRotation(2); // vertical flip
  display.setTextSize(2);

  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.clearDisplay();
  display.display();
  /* */
  pinMode(PIN_CLK, INPUT_PULLUP);
  pinMode(PIN_DT, INPUT_PULLUP);
  pinMode(PIN_SW, INPUT_PULLUP);

  lastState = (digitalRead(PIN_CLK) << 1) | digitalRead(PIN_DT);
  attachInterrupt(digitalPinToInterrupt(PIN_CLK), readEncoder, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_DT), readEncoder, CHANGE);

  // Motor driver: start with everything off, then enable the half-bridges
  pinMode(PIN_RPWM, OUTPUT);
  pinMode(PIN_LPWM, OUTPUT);
  pinMode(PIN_R_EN, OUTPUT);
  pinMode(PIN_L_EN, OUTPUT);
  analogWrite(PIN_RPWM, 0);
  analogWrite(PIN_LPWM, 0);
  digitalWrite(PIN_R_EN, HIGH);
  digitalWrite(PIN_L_EN, HIGH);

  // Timer1 prescaler /8 -> about 3.9 kHz PWM on pins 9 and 10 (quieter than 490
  // Hz, well within the BTS7960 limit of 25 kHz). Comment out to keep the
  // default.
  TCCR1B = (TCCR1B & 0xF8) | 0x02;
}

void loop() {

  // Button
  bool reading = (digitalRead(PIN_SW) == LOW);
  if (reading != buttonPressed && millis() - lastChangeTime > 30) {
    lastChangeTime = millis();
    buttonPressed = reading;
    if (buttonPressed) {
      noInterrupts();
      position = 0;
      interrupts();
    }
  }

  // Atomic copy of the value shared with the interrupt handler
  int16_t currentPosition;
  noInterrupts();
  int16_t maxDetents = SPEED_LIMIT / SPEED_STEP;
  position = constrain(position, -maxDetents, maxDetents);
  currentPosition = position;
  interrupts();

  int8_t speedPercent = currentPosition * SPEED_STEP;

  setMotorSpeed(speedPercent);
  drawScreen(speedPercent);

  /*
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(F("Rotary encoder"));
  display.setTextSize(2);
  display.setCursor(0, 15);
  display.print(currentPosition);
  display.setTextSize(1);
  display.setCursor(50, 15);
  display.print(F("Clicks: "));
  display.print(clickCount);
  display.display();
  */
  delay(20);
}
