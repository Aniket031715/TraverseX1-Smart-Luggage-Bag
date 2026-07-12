// --- Motor Driver Pins ---
const int IN1 = 2; const int IN2 = 3;   
const int IN3 = 4; const int IN4 = 5;   
const int ENA = 6; const int ENB = 11;  

// --- Sonar Pins ---
const int trigPin = 9;
const int echoFront = 10;
const int echoLeft = 12;
const int echoRight = 13;

// --- Physics Constants ---
const int MAX_PWM = 255;          
const int MIN_SPEED_FLOOR = 102; // 40% of 255
const int STOP_THRESHOLD = 15;   // Trigger stop at 15cm
const int EXIT_THRESHOLD = 25;   // All-clear to move again
const int SWEEP_TIME = 750;      
const int REVERSE_DURATION = 2000; 

// --- State Machine ---
enum State { DRIVE, STOPPED, REVERSING, SWEEPING };
State currentState = DRIVE;

// --- Tracking Variables ---
unsigned long lastChangeTime = 0;
int prevDF, prevDL, prevDR;
unsigned long stateStartTime = 0;

void setup() {
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);
  pinMode(trigPin, OUTPUT);
  pinMode(echoFront, INPUT); pinMode(echoLeft, INPUT); pinMode(echoRight, INPUT);
  Serial.begin(9600);
}

void loop() {
  int dF = getDistance(echoFront); delay(5);
  int dL = getDistance(echoLeft);  delay(5);
  int dR = getDistance(echoRight); delay(5);

  // --- 1. STUCK DETECTION ---
  if (abs(dF - prevDF) > 3 || abs(dL - prevDL) > 3 || abs(dR - prevDR) > 3) {
    lastChangeTime = millis();
    prevDF = dF; prevDL = dL; prevDR = dR;
  }
  bool isStuck = (millis() - lastChangeTime > 3000);

  // --- 2. MULTI-SENSOR STOP LOGIC (15cm) ---
  int blockedCount = 0;
  if (dF <= STOP_THRESHOLD) blockedCount++;
  if (dL <= STOP_THRESHOLD) blockedCount++;
  if (dR <= STOP_THRESHOLD) blockedCount++;

  // --- 3. STATE MACHINE ---
  switch (currentState) {
    case DRIVE:
      if (isStuck) {
        startSweep();
      } else if (blockedCount >= 2) {
        stopImmediate();
        currentState = STOPPED;
        stateStartTime = millis();
      } else {
        handleDrive(dF, dL, dR);
      }
      break;

    case STOPPED:
      stopImmediate();
      if (dF > EXIT_THRESHOLD && dL > EXIT_THRESHOLD && dR > EXIT_THRESHOLD) {
        currentState = DRIVE;
      } 
      else if (isStuck && (millis() - stateStartTime > 3000)) {
        currentState = REVERSING;
        stateStartTime = millis();
      }
      break;

    case REVERSING:
      if (millis() - stateStartTime < REVERSE_DURATION) {
        setMotorRight(-200); 
        setMotorLeft(-200);
      } else {
        stopImmediate();
        currentState = DRIVE;
      }
      break;

    case SWEEPING:
      break;
  }
}

// ================= NAVIGATION (40% FLOOR + FRONT-TO-RIGHT EVASION) =================

void handleDrive(int dF, int dL, int dR) {
  int baseSpeed = MAX_PWM;
  int targetL = baseSpeed;
  int targetR = baseSpeed;

  // 1. Calculate Front Speed Mapping (60cm to 15cm)
  int sF;
  if (dF > 60) sF = MAX_PWM;
  else if (dF > 20) sF = map(dF, 20, 60, MIN_SPEED_FLOOR, MAX_PWM);
  else sF = MIN_SPEED_FLOOR; // Lock at 40% between 20cm and 15cm

  // 2. Determine Closest Threat
  int minDist = dF;
  char closest = 'F';
  if (dL < minDist) { minDist = dL; closest = 'L'; }
  if (dR < minDist) { minDist = dR; closest = 'R'; }

  // 3. Turning Logic
  if (closest == 'F') {
    targetL = sF; 
    targetR = sF;
    
    // NEW: If front is blocked (40-15cm), use Left-Sonar Logic to turn RIGHT
    if (dF <= 40) {
      int reduction = baseSpeed - sF;
      targetR = baseSpeed - (reduction * 2); // Force turn Right
    } 
    // Otherwise, subtle bias
    else if (dL < dR) targetR -= (baseSpeed - dL); 
    else targetL -= (baseSpeed - dR);
  } 
  else if (closest == 'L') {
    // Turn Right aggressively
    int mappedL = (dL > 40) ? baseSpeed : map(constrain(dL, 20, 40), 20, 40, 0, baseSpeed);
    int reduction = baseSpeed - mappedL;
    targetR = baseSpeed - (reduction * 2); 
  } 
  else if (closest == 'R') {
    // Turn Left aggressively
    int mappedR = (dR > 40) ? baseSpeed : map(constrain(dR, 20, 40), 20, 40, 0, baseSpeed);
    int reduction = baseSpeed - mappedR;
    targetL = baseSpeed - (reduction * 2);
  }

  setMotorLeft(constrain(targetL, -MAX_PWM, MAX_PWM));
  setMotorRight(constrain(targetR, -MAX_PWM, MAX_PWM));
}

// ================= HELPERS =================

void startSweep() {
  currentState = SWEEPING;
  stopImmediate();
  delay(200);
  setMotorLeft(-MAX_PWM);
  setMotorRight(MAX_PWM);
  delay(SWEEP_TIME);
  stopImmediate();
  lastChangeTime = millis();
  currentState = DRIVE;
}

void setMotorRight(int speed) {
  if (speed >= 0) {
    digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH); 
    analogWrite(ENA, speed);
  } else {
    digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); 
    analogWrite(ENA, abs(speed));
  }
}

void setMotorLeft(int speed) {
  if (speed >= 0) {
    digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH); 
    analogWrite(ENB, speed);
  } else {
    digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); 
    analogWrite(ENB, abs(speed));
  }
}

long getDistance(int echoPin) {
  digitalWrite(trigPin, LOW); delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 20000); 
  long distance = duration * 0.034 / 2;
  return (distance <= 0) ? 999 : distance;
}

void stopImmediate() {
  analogWrite(ENA, 0); analogWrite(ENB, 0);
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}