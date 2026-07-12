#include <SoftwareSerial.h>
SoftwareSerial espSerial(7, 8); // RX, TX
const int IN1 = 2; const int IN2 = 3;   
const int IN3 = 4; const int IN4 = 5;   
const int ENA = 6; const int ENB = 11;  
const int LED_PIN = 13;
// Calibration (UNTOUCHED)
const int R_MAX = 255;
const int L_MAX = 255;
const float MS_PER_DEGREE = 6.66; 
// State Variables
bool forwardActive = false;
bool isTurning = false;
unsigned long turnEndTime = 0;
char currentTurnDir = ' ';
void setup() {
  espSerial.begin(9600);
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  stopMotors();
}
void loop() {
  if (espSerial.available()) {
    String cmd = espSerial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "F_ON") {
      forwardActive = true;
      digitalWrite(LED_PIN, HIGH);
    } 
    else if (cmd == "F_OFF") {
      forwardActive = false;
      digitalWrite(LED_PIN, LOW);
    } 
    // NEW: SWEEP COMMANDS
    else if (cmd == "S180") {
      startTurning('R', 180);
    }
    else if (cmd == "S360") {
      startTurning('R', 360);
    }
    // EXISTING TURN COMMANDS
    else if (cmd.startsWith("L")) {
      startTurning('L', cmd.substring(1).toInt());
    } 
    else if (cmd.startsWith("R")) {
      startTurning('R', cmd.substring(1).toInt());
    }
  }
  updateMotorStates();
}
void startTurning(char dir, int deg) {
  // If it's a sweep, we run slightly slower for better BLE scanning
  int speedR = (deg >= 180) ? 190 : R_MAX;
  int speedL = (deg >= 180) ? 180 : L_MAX;
  
  // Calculate duration, add 20% extra time if speed is reduced for sweeps
  float multiplier = (deg >= 180) ? 1.2 : 1.0;
  int duration = (int)(deg * MS_PER_DEGREE * multiplier);
  
  turnEndTime = millis() + duration;
  currentTurnDir = dir;
  isTurning = true;
  
  analogWrite(ENA, speedR); 
  analogWrite(ENB, speedL);
}
void updateMotorStates() {
  if (isTurning && millis() >= turnEndTime) {
    isTurning = false;
    // After a sweep/turn, reset speeds to MAX for normal forward motion
    analogWrite(ENA, R_MAX); 
    analogWrite(ENB, L_MAX);
  }
  if (isTurning) {
    if (currentTurnDir == 'R') {
      digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH); 
      digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);  
    } else {
      digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);  
      digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH); 
    }
  } 
  else if (forwardActive) {
    analogWrite(ENA, R_MAX); 
    analogWrite(ENB, L_MAX);
    digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
    digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
  } 
  else {
    stopMotors();
  }
}
void stopMotors() {
  analogWrite(ENA, 0); analogWrite(ENB, 0);
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}
