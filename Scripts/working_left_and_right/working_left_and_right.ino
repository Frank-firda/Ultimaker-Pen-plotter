const int xSwitchPin = 2;
const int ySwitchPin = 3;
const int zSwitchPin = 4;
const int enablePin = 5;

const int xDir = 6;
const int xStep = 7;

const int yDir = 8;
const int yStep = 9;

const int zDir = 10;
const int zStep = 11;

// Slower step interval to start testing
int stepDelay = 1000;  // microseconds

void setup() {
    pinMode(enablePin, OUTPUT);

    pinMode(xStep, OUTPUT);
    pinMode(xDir, OUTPUT);
    pinMode(xSwitchPin, INPUT_PULLUP);

    pinMode(yStep, OUTPUT);
    pinMode(yDir, OUTPUT);
    pinMode(ySwitchPin, INPUT_PULLUP);

    pinMode(zStep, OUTPUT);
    pinMode(zDir, OUTPUT);
    pinMode(zSwitchPin, INPUT_PULLUP);

    digitalWrite(enablePin, LOW);

    digitalWrite(xStep, LOW);
    digitalWrite(yStep, LOW);
    digitalWrite(zStep, LOW);

    Serial.begin(9600);
}

void loop() {
    // LEFT - 0.5 second
    moveX(LOW, 500);

    // RIGHT - 0.5 second
    moveX(HIGH, 500);

    // FRONT - 0.5 second
    moveY(LOW, 500);

    // BACK - 0.5 second
    moveY(HIGH, 500);
}

void moveX(bool direction, unsigned long duration) {
    digitalWrite(xDir, direction);
    unsigned long start = millis();

    while (millis() - start < duration) {
        if (digitalRead(xSwitchPin) == HIGH) {
            digitalWrite(xStep, HIGH);
            delayMicroseconds(5);
            digitalWrite(xStep, LOW);
            delayMicroseconds(stepDelay);
        }
    }
}

void moveY(bool direction, unsigned long duration) {
    digitalWrite(yDir, direction);
    unsigned long start = millis();

    while (millis() - start < duration) {
        if (digitalRead(ySwitchPin) == HIGH) {
            digitalWrite(yStep, HIGH);
            delayMicroseconds(5);
            digitalWrite(yStep, LOW);
            delayMicroseconds(stepDelay);
        }
    }
}