#include "HardwareSerial.h"
#include <Arduino.h>

#include <Encoder.h>
#include <BTS7960.h>

// copied from examples
const uint8_t EN = 8;
const uint8_t L_PWM = 9;
const uint8_t R_PWM = 10;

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
// end copied

// put function declarations here:
int myFunction(int, int);
int i;

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.println("coucou");
}

void loop() {

  // put your main code here, to run repeatedly:
  Serial.print("dans loop : ");
  Serial.println(i);
  delay(500);
  i++;
}

// put function definitions here:
int myFunction(int x, int y) { return x + y; }
