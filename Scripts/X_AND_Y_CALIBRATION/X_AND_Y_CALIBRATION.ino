// Your exact X and Y pin definitions
const int xSwitchPin = 2;
const int ySwitchPin = 3;
const int enablePin = 5;

const int xDir = 6;
const int xStep = 7;

const int yDir = 8;
const int yStep = 9;

int stepDelay = 1000;

// Step counters
long posX = 0;
long posY = 0;

// Continuous run state: 0 = stopped, 1 = X, 2 = Y
int activeAxis = 0;
bool activeDir = HIGH;

void setup() {
  Serial.begin(9600);

  pinMode(xSwitchPin, INPUT_PULLUP);
  pinMode(ySwitchPin, INPUT_PULLUP);

  pinMode(enablePin, OUTPUT);
  digitalWrite(enablePin, LOW); // Enable motors

  pinMode(xDir, OUTPUT);
  pinMode(xStep, OUTPUT);
  pinMode(yDir, OUTPUT);
  pinMode(yStep, OUTPUT);

  printMenu();
}

void loop() {
  // 1. Check for Serial commands
  if (Serial.available() > 0) {
    char cmd = Serial.read();

    // Ignore newline/carriage return characters
    if (cmd == '\n' || cmd == '\r') return;

    // If a motor is ALREADY moving, ANY key stops it immediately
    if (activeAxis != 0) {
      activeAxis = 0;
      Serial.println("\n--- STOPPED ---");
      printPosition();
      return;
    }

    // Otherwise, start continuous movement based on key pressed
    switch (cmd) {
      case 'w': case 'W': startMove(1, HIGH); break;
      case 's': case 'S': startMove(1, LOW);  break;
      case 'd': case 'D': startMove(2, HIGH); break;
      case 'a': case 'A': startMove(2, LOW);  break;
      case '0':
        posX = 0; posY = 0;
        Serial.println("\n--- COUNTERS RESET TO 0 ---");
        printPosition();
        break;
    }
  }

  // 2. Step the active motor continuously
  if (activeAxis == 1) {
    if (digitalRead(xSwitchPin) == LOW && activeDir == LOW) {
      stopAtLimit("X");
    } else {
      stepMotor(xStep);
      posX += (activeDir == HIGH) ? 1 : -1;
      if (abs(posX) % 50 == 0) printPosition();
    }
  } 
  else if (activeAxis == 2) {
    if (digitalRead(ySwitchPin) == LOW && activeDir == LOW) {
      stopAtLimit("Y");
    } else {
      stepMotor(yStep);
      posY += (activeDir == HIGH) ? 1 : -1;
      if (abs(posY) % 50 == 0) printPosition();
    }
  }
}

void startMove(int axis, bool dir) {
  activeAxis = axis;
  activeDir = dir;
  if (axis == 1) digitalWrite(xDir, dir);
  if (axis == 2) digitalWrite(yDir, dir);
  Serial.println("Moving... (Send ANY key + Enter to STOP)");
}

void stopAtLimit(String axisName) {
  activeAxis = 0;
  Serial.print("\n! ");
  Serial.print(axisName);
  Serial.println(" LIMIT SWITCH HIT !");
  printPosition();
}

void stepMotor(int stepPin) {
  digitalWrite(stepPin, HIGH);
  delayMicroseconds(5);
  digitalWrite(stepPin, LOW);
  delayMicroseconds(stepDelay);
}

void printPosition() {
  Serial.print("Steps -> X: ");
  Serial.print(posX);
  Serial.print(" | Y: ");
  Serial.println(posY);
}

void printMenu() {
  Serial.println("=== 2-AXIS CONTINUOUS STEP COUNTER ===");
  Serial.println("Send a letter + Enter to START moving:");
  Serial.println("  W / S : X-axis (HIGH / LOW)");
  Serial.println("  D / A : Y-axis (HIGH / LOW)");
  Serial.println("Send ANY key + Enter while moving to STOP.");
  Serial.println("Send 0 + Enter while stopped to RESET counters.");
  Serial.println("======================================");
}
