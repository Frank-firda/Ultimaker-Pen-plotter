// Z-Axis pin definitions
const int zSwitchPin = 4;
const int enablePin = 5;

const int zDir = 10;
const int zStep = 11;

int stepDelay = 1000;

// Step counter
long posZ = 0;

// Continuous run state
bool isMoving = false;
bool activeDir = HIGH;

void setup() {
  Serial.begin(9600);

  pinMode(zSwitchPin, INPUT_PULLUP);

  pinMode(enablePin, OUTPUT);
  digitalWrite(enablePin, LOW); // Enable stepper driver

  pinMode(zDir, OUTPUT);
  pinMode(zStep, OUTPUT);

  printMenu();
}

void loop() {
  // 1. Check for Serial commands
  if (Serial.available() > 0) {
    char cmd = Serial.read();

    // Ignore newline/carriage return characters
    if (cmd == '\n' || cmd == '\r') return;

    // If motor is ALREADY moving, ANY key stops it immediately
    if (isMoving) {
      isMoving = false;
      Serial.println("\n--- STOPPED ---");
      printPosition();
      return;
    }

    // Otherwise, start moving based on key pressed
    switch (cmd) {
      case 'r': case 'R': startMove(HIGH); break;
      case 'f': case 'F': startMove(LOW);  break;
      case '0':
        posZ = 0;
        Serial.println("\n--- COUNTER RESET TO 0 ---");
        printPosition();
        break;
    }
  }

  // 2. Step the Z motor continuously
  if (isMoving) {
    if (digitalRead(zSwitchPin) == LOW && activeDir == HIGH) {
      isMoving = false;
      Serial.println("\n! Z LIMIT SWITCH HIT !");
      printPosition();
    } else {
      digitalWrite(zStep, HIGH);
      delayMicroseconds(5);
      digitalWrite(zStep, LOW);
      delayMicroseconds(stepDelay);

      posZ += (activeDir == HIGH) ? 1 : -1;
      if (abs(posZ) % 25 == 0) printPosition(); // Updates every 25 steps
    }
  }
}

void startMove(bool dir) {
  isMoving = true;
  activeDir = dir;
  digitalWrite(zDir, dir);
  Serial.println("Moving Z... (Send ANY key + Enter to STOP)");
}

void printPosition() {
  Serial.print("Steps -> Z: ");
  Serial.println(posZ);
}

void printMenu() {
  Serial.println("=== Z-AXIS STEP COUNTER ===");
  Serial.println("  R + Enter : Move Z (HIGH)");
  Serial.println("  F + Enter : Move Z (LOW)");
  Serial.println("  ANY key + Enter : STOP");
  Serial.println("  0 + Enter : Reset counter to 0");
  Serial.println("===========================");
}
