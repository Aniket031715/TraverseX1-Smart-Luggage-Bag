#include <SoftwareSerial.h>
// Communication with ESP32
SoftwareSerial espSerial(7, 8); // RX, TX
// Motor A (Right)
const int IN1 = 2; 
const int IN2 = 3;   
const int ENA = 6; 
// Motor B (Left)
const int IN3 = 4; 
const int IN4 = 5;   
const int ENB = 11;  
// --- CALIBRATION ---
const int FULL_SPEED = 255; 
const float LEFT_MOTOR_RATIO = 1.0; // Adjust this (e.g., 0.95) if the bag veers to one side
const int baseTurnTime = 600;       // Time in ms for a 90-degree turn at 100% speed
// -------------------
void setup() {
  // Start communication
  espSerial.begin(9600);
  
  // Set all pins to output
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT); pinMode(ENA, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT); pinMode(ENB, OUTPUT);
  
  // Initialize motors off
  stopMotors();
}
void loop() {
  if (espSerial.available()) {
    char cmd = espSerial.read();
    switch (cmd) {
      // --- Continuous Movement ---
      case 'F': 
        moveForward(); 
        break;
      case 'B': 
        moveBackward(); 
        break;
      case 'S': 
        stopMotors(); 
        break;
      // --- 90 Degree Turns ---
      case 'L': 
        pivot('L', baseTurnTime); 
        break;
      case 'R': 
        pivot('R', baseTurnTime); 
        break;
      // --- 45 Degree Front Diagonals ---
      case 'G': // Forward-Left 45
        pivot('L', baseTurnTime / 2); 
        break;
      case 'H': // Forward-Right 45
        pivot('R', baseTurnTime / 2); 
        break;
      // --- 45 Degree Back Diagonals ---
      case 'I': // Backward-Left 45
        pivot('L', baseTurnTime / 2); 
        break;
      case 'J': // Backward-Right 45
        pivot('R', baseTurnTime / 2); 
        break;
    }
  }
}
// Function to drive straight forward
void moveForward() {
  analogWrite(ENA, FULL_SPEED);
  analogWrite(ENB, (int)(FULL_SPEED * LEFT_MOTOR_RATIO));
  
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH); // Right Forward
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH); // Left Forward
}
// Function to drive straight backward
void moveBackward() {
  analogWrite(ENA, FULL_SPEED);
  analogWrite(ENB, (int)(FULL_SPEED * LEFT_MOTOR_RATIO));
  
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);  // Right Back
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);  // Left Back
}
// Function to perform in-place rotation (Pivot)
void pivot(char direction, int duration) {
  analogWrite(ENA, FULL_SPEED);
  analogWrite(ENB, (int)(FULL_SPEED * LEFT_MOTOR_RATIO));
  if (direction == 'L') {
    // Spin Left (Counter-Clockwise)
    digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH); // Right moves forward
    digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);  // Left moves backward
  } else {
    // Spin Right (Clockwise)
    digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);  // Right moves backward
    digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH); // Left moves forward
  }
  delay(duration);
  stopMotors();
}
// Function to kill power to all motors
void stopMotors() {
  analogWrite(ENA, 0); 
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}
