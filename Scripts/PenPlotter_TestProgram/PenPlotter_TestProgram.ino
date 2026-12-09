/*
  ARDUINO PEN PLOTTER - TEST PROGRAM
  ----------------------------------
  Implements test cases TC-01 through TC-07.

  IMPORTANT BEFORE FIRST RUN:
  1. Verify X_HOME_DIR and Y_HOME_DIR below. They are initial assumptions,
     because the supplied working sketch only confirmed the Z homing direction.
  2. Verify Z_LOWER_DIRECTION. The supplied sketch confirms that Z DIR=HIGH
     moves TOWARD the Z endstop, but does not tell us whether that raises or
     lowers the bed.
  3. Test homing one axis at a time with your hand near the power switch.
  4. The measured maximum step counts are software limits, not a replacement
     for physical endstops.
  5. The pen has no automatic lift. TC-06 draws a continuous square.
     TC-07 pauses so you can manually lift/lower the pen between strokes.

  AXIS MAPPING FROM THE USER'S WORKING PROJECT:
    X motor (pins 6/7) = towards you HIGH, away LOW
    Y motor (pins 8/9) = right HIGH, left LOW
    Z motor (pins 10/11) = direction configurable below

  For plotting:
    Logical plotter X (left/right) uses the Y motor.
    Logical plotter Y (away/towards) uses the X motor.

  Step timing copied from the supplied working sketch:
    STEP HIGH = 5 microseconds
    Delay after STEP LOW = 1000 microseconds
*/

#include <Arduino.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// ============================================================
// 1. PIN CONFIGURATION
// ============================================================

const uint8_t xSwitchPin = 2;
const uint8_t ySwitchPin = 3;
const uint8_t zSwitchPin = 4;
const uint8_t enablePin  = 5;

const uint8_t xDir  = 6;
const uint8_t xStep = 7;

const uint8_t yDir  = 8;
const uint8_t yStep = 9;

const uint8_t zDir  = 10;
const uint8_t zStep = 11;

// ============================================================
// 2. MOTOR / TRAVEL CONFIGURATION
// ============================================================

// Measured maximum usable travel.
const long X_MAX_STEPS = 8956L;
const long Y_MAX_STEPS = 9103L;
const long Z_MAX_STEPS = 42226L;

// Measured travel in millimetres.
const float X_MAX_MM = 227.0f;
const float Y_MAX_MM = 224.0f;
const float Z_MAX_MM = 198.0f;

// Calculated calibration.
const float X_STEPS_PER_MM = (float)X_MAX_STEPS / X_MAX_MM;
const float Y_STEPS_PER_MM = (float)Y_MAX_STEPS / Y_MAX_MM;
const float Z_STEPS_PER_MM = (float)Z_MAX_STEPS / Z_MAX_MM;

// Timing copied from the working Z-axis sketch.
const unsigned int STEP_PULSE_HIGH_US = 5;
const unsigned int STEP_DELAY_US = 1000;

// TMC2209 ENABLE is active LOW in the supplied working sketch.
const uint8_t DRIVER_ENABLE_LEVEL  = LOW;
const uint8_t DRIVER_DISABLE_LEVEL = HIGH;

// Endstops use INPUT_PULLUP: LOW = pressed, HIGH = not pressed.
const uint8_t ENDSTOP_PRESSED = LOW;

// ============================================================
// 3. DIRECTION CONFIGURATION - CHECK BEFORE HOMING
// ============================================================

// Confirmed from the supplied sketch:
// Z DIR=HIGH is the direction that moves toward the Z endstop.
const bool Z_HOME_DIR = HIGH;

// X/Y homing directions were NOT established by the supplied sketch.
// Initial assumption: LOW moves toward the X and Y home switches.
// Change either value to HIGH if that axis moves away from its switch.
const bool X_HOME_DIR = LOW;
const bool Y_HOME_DIR = LOW;

// The bed-lowering direction was not established.
// Initial assumption: LOW lowers the bed, opposite to Z_HOME_DIR.
// Change LOW to HIGH if LOW does not lower the bed.
// This must remain opposite to Z_HOME_DIR for the safe TC-03 routine.
const bool Z_LOWER_DIRECTION = LOW;

// The physical direction mapping supplied by the user:
// X DIR HIGH = towards you; X DIR LOW = away from you.
// Y DIR HIGH = right;       Y DIR LOW = left.
//
// For drawing, the positive plotting directions are set AWAY from home.
// If the home directions above are correct, this gives the expected
// left/right and away/towards plotting directions.
const bool PLOT_X_POSITIVE_DIR = !Y_HOME_DIR; // Horizontal uses Y motor.
const bool PLOT_Y_POSITIVE_DIR = !X_HOME_DIR; // Vertical uses X motor.

// ============================================================
// 4. DRAWING CONFIGURATION
// ============================================================

const float SQUARE_SIZE_MM = 50.0f;    // 5 x 5 cm square (50 mm per side).
const float DRAWING_MARGIN_MM = 50.0f; // 5 cm from home; far corner then 10 cm on each axis.
const float FONT_CELL_MM = 2.0f;      // 5x7 font cell size.
const float FONT_CHAR_SPACING_MM = 2.0f;
const char DEFAULT_NAME[] = "TEST";   // Enter a different name for TC-07.

// TC-01 / TC-02 / TC-03 duration per direction.
const unsigned long AXIS_TEST_DURATION_MS = 2000UL;

// TC-05 duration away from home per cycle.
const unsigned long HOMING_CYCLE_AWAY_MS = 1000UL;
const uint8_t HOMING_CYCLE_COUNT = 3;

// During homing, if a switch is already pressed, move away until it releases.
// This protects against starting with a switch held down.
const long ENDSTOP_RELEASE_MAX_STEPS = 500L;

// Initial homing search is limited to 90% of measured travel as a precaution.
// If the direction is verified and the switch is legitimately farther away,
// this can be increased up to 1.0f.
const float HOME_SEARCH_TRAVEL_FRACTION = 0.90f;

// ============================================================
// 5. AXIS DATA / POSITION TRACKING
// ============================================================

enum AxisId { AXIS_X = 0, AXIS_Y = 1, AXIS_Z = 2 };

struct AxisConfig {
  const char *name;
  uint8_t stepPin;
  uint8_t dirPin;
  uint8_t switchPin;
  bool homeDir;
  long maxSteps;
  float stepsPerMM;
};

AxisConfig axes[3] = {
  {"X", xStep, xDir, xSwitchPin, X_HOME_DIR, X_MAX_STEPS, X_STEPS_PER_MM},
  {"Y", yStep, yDir, ySwitchPin, Y_HOME_DIR, Y_MAX_STEPS, Y_STEPS_PER_MM},
  {"Z", zStep, zDir, zSwitchPin, Z_HOME_DIR, Z_MAX_STEPS, Z_STEPS_PER_MM}
};

// Position is measured from the home switch:
// 0 = home; maxSteps = opposite end of configured travel.
long positionSteps[3] = {0, 0, 0};
bool axisHomed[3] = {false, false, false};

bool abortRequested = false;

// ============================================================
// 6. LOW-LEVEL HELPERS
// ============================================================

bool switchPressed(AxisId axis) {
  return digitalRead(axes[axis].switchPin) == ENDSTOP_PRESSED;
}

void pulseStep(AxisId axis, bool direction) {
  digitalWrite(axes[axis].dirPin, direction);
  digitalWrite(axes[axis].stepPin, HIGH);
  delayMicroseconds(STEP_PULSE_HIGH_US);
  digitalWrite(axes[axis].stepPin, LOW);
  delayMicroseconds(STEP_DELAY_US);
}

// Read a stop key during long-running operations.
// Any non-newline character aborts the current test.
bool checkForStop() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') {
      abortRequested = true;
      Serial.println(F("\nSTOP requested from Serial Monitor."));
      return true;
    }
  }
  return false;
}

void flushSerialInput() {
  while (Serial.available() > 0) {
    Serial.read();
  }
}

void printPosition(AxisId axis) {
  Serial.print(axes[axis].name);
  Serial.print(F(" position: "));
  Serial.print(positionSteps[axis]);
  Serial.print(F(" / "));
  Serial.println(axes[axis].maxSteps);
}

void enableDrivers() {
  digitalWrite(enablePin, DRIVER_ENABLE_LEVEL);
}

void disableDrivers() {
  digitalWrite(enablePin, DRIVER_DISABLE_LEVEL);
}

// Step one axis while respecting the home switch and software travel limits.
// Returns false if a limit, endstop, or user stop prevents the step.
bool controlledStep(AxisId axis, bool direction) {
  if (!axisHomed[axis]) {
    Serial.print(F("ERROR: "));
    Serial.print(axes[axis].name);
    Serial.println(F(" axis has not been homed."));
    return false;
  }

  if (checkForStop()) return false;

  if (direction == axes[axis].homeDir) {
    if (switchPressed(axis) || positionSteps[axis] <= 0) {
      positionSteps[axis] = 0;
      return false;
    }
    pulseStep(axis, direction);
    positionSteps[axis]--;
  } else {
    if (positionSteps[axis] >= axes[axis].maxSteps) {
      Serial.print(F("Software maximum reached on "));
      Serial.println(axes[axis].name);
      return false;
    }
    pulseStep(axis, direction);
    positionSteps[axis]++;
  }

  return true;
}

bool moveAxisSteps(AxisId axis, bool direction, long steps) {
  for (long i = 0; i < steps; i++) {
    if (!controlledStep(axis, direction)) return false;
  }
  return true;
}

// ============================================================
// 7. HOMING
// ============================================================

bool homeAxis(AxisId axis) {
  Serial.println();
  Serial.print(F("Homing "));
  Serial.print(axes[axis].name);
  Serial.println(F(" axis..."));

  axisHomed[axis] = false;
  abortRequested = false;

  // If the switch is already pressed, move away until it releases.
  if (switchPressed(axis)) {
    Serial.print(F("  "));
    Serial.print(axes[axis].name);
    Serial.println(F(" switch is already pressed; backing away to release it."));

    bool awayDir = !axes[axis].homeDir;
    long releasedSteps = 0;

    while (switchPressed(axis) && releasedSteps < ENDSTOP_RELEASE_MAX_STEPS) {
      if (checkForStop()) return false;
      pulseStep(axis, awayDir);
      releasedSteps++;
    }

    if (switchPressed(axis)) {
      Serial.println(F("ERROR: Endstop did not release. Check switch/wiring."));
      return false;
    }
  }

  // Approach the home switch, with a hard step-count limit.
  digitalWrite(axes[axis].dirPin, axes[axis].homeDir);
  long searchedSteps = 0;
  long searchLimit = (long)(axes[axis].maxSteps * HOME_SEARCH_TRAVEL_FRACTION);

  while (!switchPressed(axis) && searchedSteps < searchLimit) {
    if (checkForStop()) return false;
    pulseStep(axis, axes[axis].homeDir);
    searchedSteps++;
  }

  if (!switchPressed(axis)) {
    Serial.print(F("ERROR: "));
    Serial.print(axes[axis].name);
    Serial.println(F(" endstop was not reached within the homing search limit."));
    Serial.println(F("Check HOME_DIR and endstop wiring. If direction is verified, increase HOME_SEARCH_TRAVEL_FRACTION."));
    return false;
  }

  positionSteps[axis] = 0;
  axisHomed[axis] = true;

  Serial.print(axes[axis].name);
  Serial.println(F(" homed successfully. Position = 0."));
  return true;
}

bool homeAllAxes() {
  Serial.println(F("\n--- HOMING ALL AXES ---"));

  // Sequential homing keeps the test simple and makes faults easier to identify.
  if (!homeAxis(AXIS_X)) return false;
  if (!homeAxis(AXIS_Y)) return false;
  if (!homeAxis(AXIS_Z)) return false;

  Serial.println(F("--- ALL AXES HOMED ---"));
  return true;
}

// Move away from home for a specified duration.
// The configured software maximum remains active.
bool runTimedAxis(AxisId axis, bool direction, unsigned long durationMs,
                  const char *description) {
  Serial.print(F("Moving "));
  Serial.print(axes[axis].name);
  Serial.print(F(": "));
  Serial.println(description);

  unsigned long startTime = millis();

  while (millis() - startTime < durationMs) {
    if (!controlledStep(axis, direction)) {
      if (abortRequested) return false;
      Serial.print(F("Movement stopped by travel/endstop limit on "));
      Serial.println(axes[axis].name);
      return false;
    }
  }

  printPosition(axis);
  return true;
}

// Home an axis after a timed movement. If the endstop is reached early,
// that is a normal successful end to the return movement.
bool returnAxisHome(AxisId axis) {
  Serial.print(F("Returning "));
  Serial.print(axes[axis].name);
  Serial.println(F(" to home..."));

  while (!switchPressed(axis) && positionSteps[axis] > 0) {
    if (checkForStop()) return false;
    if (!controlledStep(axis, axes[axis].homeDir)) {
      if (switchPressed(axis)) break;
      return false;
    }
  }

  if (switchPressed(axis)) {
    positionSteps[axis] = 0;
    Serial.print(axes[axis].name);
    Serial.println(F(" returned to home."));
    return true;
  }

  Serial.print(F("ERROR: "));
  Serial.print(axes[axis].name);
  Serial.println(F(" did not reach its home switch."));
  return false;
}

// ============================================================
// 8. TC-01, TC-02, TC-03: TIMED AXIS TESTS
// ============================================================

bool testTimedBackAndForth(AxisId axis, const char *outwardName,
                           const char *returnName) {
  if (!homeAxis(axis)) return false;

  bool awayDir = !axes[axis].homeDir;

  Serial.print(F("\nOutward direction: "));
  Serial.println(outwardName);

  if (!runTimedAxis(axis, awayDir, AXIS_TEST_DURATION_MS, outwardName)) {
    return false;
  }

  Serial.print(F("Return direction: "));
  Serial.println(returnName);

  // Return toward the home switch. It may stop when the switch is reached.
  if (!returnAxisHome(axis)) return false;

  Serial.println(F("Timed axis test completed."));
  return true;
}

void testTC01_XAxis() {
  Serial.println(F("\n========== TC-01: LEFT / RIGHT =========="));
  Serial.println(F("Uses the Y motor: DIR pin 8, STEP pin 9."));
  Serial.println(F("Expected: right for 2 seconds, then left back to home."));
  bool ok = testTimedBackAndForth(AXIS_Y, "RIGHT", "LEFT");
  reportResult("TC-01", ok);
}

void testTC02_YAxis() {
  Serial.println(F("\n========== TC-02: TOWARDS / AWAY =========="));
  Serial.println(F("Uses the X motor: DIR pin 6, STEP pin 7."));
  Serial.println(F("Expected: towards you for 2 seconds, then away to home."));
  bool ok = testTimedBackAndForth(AXIS_X, "TOWARDS YOU", "AWAY FROM YOU");
  reportResult("TC-02", ok);
}

void testTC03_ZAxis() {
  Serial.println(F("\n========== TC-03: BED UP / DOWN =========="));
  Serial.println(F("The Z bed direction is configurable at the top of the sketch."));

  if (Z_LOWER_DIRECTION == Z_HOME_DIR) {
    Serial.println(F("SAFETY BLOCK: Z_LOWER_DIRECTION equals Z_HOME_DIR."));
    Serial.println(F("Set Z_LOWER_DIRECTION to the direction AWAY from the Z home switch."));
    reportResult("TC-03", false);
    return;
  }

  if (!homeAxis(AXIS_Z)) {
    reportResult("TC-03", false);
    return;
  }

  Serial.println(F("Lowering bed for 2 seconds..."));
  bool ok = runTimedAxis(AXIS_Z, Z_LOWER_DIRECTION,
                         AXIS_TEST_DURATION_MS, "BED LOWER");

  if (ok) {
    Serial.println(F("Moving bed in the opposite direction for up to 2 seconds..."));
    // Return toward home; the endstop stops motion if reached.
    ok = returnAxisHome(AXIS_Z);
  }

  reportResult("TC-03", ok);
}

// ============================================================
// 9. TC-04: HOMING TEST
// ============================================================

void testTC04_Homing() {
  Serial.println(F("\n========== TC-04: HOMING =========="));
  bool ok = homeAllAxes();
  reportResult("TC-04", ok);
}

// ============================================================
// 10. TC-05: THREE HOMING / AWAY / RETURN CYCLES
// ============================================================

void testTC05_HomingCycles() {
  Serial.println(F("\n========== TC-05: HOMING CYCLES =========="));
  bool ok = true;

  for (uint8_t cycle = 1; cycle <= HOMING_CYCLE_COUNT; cycle++) {
    Serial.println();
    Serial.print(F("--- CYCLE "));
    Serial.print(cycle);
    Serial.print(F(" OF "));
    Serial.print(HOMING_CYCLE_COUNT);
    Serial.println(F(" ---"));

    if (!homeAllAxes()) {
      ok = false;
      break;
    }

    // Each axis moves away from its home switch for one second.
    if (!runTimedAxis(AXIS_X, !X_HOME_DIR, HOMING_CYCLE_AWAY_MS, "X away from home")) {
      ok = false; break;
    }
    if (!runTimedAxis(AXIS_Y, !Y_HOME_DIR, HOMING_CYCLE_AWAY_MS, "Y away from home")) {
      ok = false; break;
    }
    if (!runTimedAxis(AXIS_Z, !Z_HOME_DIR, HOMING_CYCLE_AWAY_MS, "Z away from home")) {
      ok = false; break;
    }

    // Return each axis to its home switch.
    if (!returnAxisHome(AXIS_X)) { ok = false; break; }
    if (!returnAxisHome(AXIS_Y)) { ok = false; break; }
    if (!returnAxisHome(AXIS_Z)) { ok = false; break; }

    Serial.print(F("Cycle "));
    Serial.print(cycle);
    Serial.println(F(" completed."));
  }

  reportResult("TC-05", ok);
}

// ============================================================
// 11. PLOTTING HELPERS - LOGICAL X/Y COORDINATES IN MM
// ============================================================

// Logical plot X (left/right) uses the Y motor.
// Logical plot Y (away/towards) uses the X motor.

bool movePlotXTo(float targetMM) {
  long targetSteps = lround(targetMM * Y_STEPS_PER_MM);
  if (targetSteps < 0 || targetSteps > Y_MAX_STEPS) return false;

  long delta = targetSteps - positionSteps[AXIS_Y];
  if (delta == 0) return true;

  bool direction = (delta > 0) ? PLOT_X_POSITIVE_DIR : !PLOT_X_POSITIVE_DIR;
  return moveAxisSteps(AXIS_Y, direction, labs(delta));
}

bool movePlotYTo(float targetMM) {
  long targetSteps = lround(targetMM * X_STEPS_PER_MM);
  if (targetSteps < 0 || targetSteps > X_MAX_STEPS) return false;

  long delta = targetSteps - positionSteps[AXIS_X];
  if (delta == 0) return true;

  bool direction = (delta > 0) ? PLOT_Y_POSITIVE_DIR : !PLOT_Y_POSITIVE_DIR;
  return moveAxisSteps(AXIS_X, direction, labs(delta));
}

bool movePlotTo(float xMM, float yMM) {
  // Move one axis at a time to keep the motion easy to inspect.
  if (!movePlotXTo(xMM)) return false;
  if (!movePlotYTo(yMM)) return false;
  return true;
}

// ============================================================
// 12. TC-06: DRAW A 5 x 5 CM SQUARE
// ============================================================

void testTC06_DrawSquare() {
  Serial.println(F("\n========== TC-06: DRAW 5 x 5 CM SQUARE =========="));
  Serial.println(F("Make sure the bed is already at writing height."));
  Serial.println(F("This test does not move Z and does not lift the pen."));

  bool ok = homeAxis(AXIS_X) && homeAxis(AXIS_Y);
  if (!ok) {
    reportResult("TC-06", false);
    return;
  }

  const float squareExtentMM = DRAWING_MARGIN_MM + SQUARE_SIZE_MM; // 100 mm = 10 cm from home.
  if (squareExtentMM > Y_MAX_MM || squareExtentMM > X_MAX_MM) {
    Serial.println(F("ERROR: Square plus margin exceeds configured XY travel."));
    reportResult("TC-06", false);
    return;
  }

  Serial.println(F("Moving to square start (5 cm from home on X and Y)..."));
  ok = movePlotTo(DRAWING_MARGIN_MM, DRAWING_MARGIN_MM);

  if (ok) {
    Serial.println(F("Drawing 5 x 5 cm square (10 cm from home on each axis at far corner)..."));
    ok = movePlotXTo(squareExtentMM); // +5 cm right -> 10 cm plot X from home
  }
  if (ok) {
    ok = movePlotYTo(squareExtentMM); // +5 cm towards -> 10 cm plot Y from home
  }
  if (ok) {
    ok = movePlotXTo(DRAWING_MARGIN_MM); // back to 5 cm plot X
  }
  if (ok) {
    ok = movePlotYTo(DRAWING_MARGIN_MM); // back to 5 cm plot Y; closes square
  }

  if (ok) {
    Serial.println(F("Square drawing path completed."));
  }

  reportResult("TC-06", ok);
}

// ============================================================
// 13. TC-07: WRITE A NAME - MANUAL PEN LIFT BETWEEN STROKES
// ============================================================

// Simple 5x7 uppercase font. Each row uses the lower 5 bits.
// Bit 4 is the leftmost pixel; bit 0 is the rightmost pixel.
// Supported characters: A-Z and 0-9.

const uint8_t FONT_5X7[36][7] = {
  // A
  {14,17,17,31,17,17,17},
  // B
  {30,17,17,30,17,17,30},
  // C
  {14,17,16,16,16,17,14},
  // D
  {30,17,17,17,17,17,30},
  // E
  {31,16,16,30,16,16,31},
  // F
  {31,16,16,30,16,16,16},
  // G
  {14,17,16,23,17,17,15},
  // H
  {17,17,17,31,17,17,17},
  // I
  {31,4,4,4,4,4,31},
  // J
  {7,2,2,2,18,18,12},
  // K
  {17,18,20,24,20,18,17},
  // L
  {16,16,16,16,16,16,31},
  // M
  {17,27,21,21,17,17,17},
  // N
  {17,25,21,19,17,17,17},
  // O
  {14,17,17,17,17,17,14},
  // P
  {30,17,17,30,16,16,16},
  // Q
  {14,17,17,17,21,18,13},
  // R
  {30,17,17,30,20,18,17},
  // S
  {15,16,16,14,1,1,30},
  // T
  {31,4,4,4,4,4,4},
  // U
  {17,17,17,17,17,17,14},
  // V
  {17,17,17,17,17,10,4},
  // W
  {17,17,17,21,21,21,10},
  // X
  {17,17,10,4,10,17,17},
  // Y
  {17,17,10,4,4,4,4},
  // Z
  {31,1,2,4,8,16,31},

  // 0
  {14,17,19,21,25,17,14},
  // 1
  {4,12,4,4,4,4,14},
  // 2
  {14,17,1,2,4,8,31},
  // 3
  {30,1,1,14,1,1,30},
  // 4
  {2,6,10,18,31,2,2},
  // 5
  {31,16,16,30,1,1,30},
  // 6
  {14,16,16,30,17,17,14},
  // 7
  {31,1,2,4,8,8,8},
  // 8
  {14,17,17,14,17,17,14},
  // 9
  {14,17,17,15,1,1,14}
};

int fontIndex(char c) {
  if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= '0' && c <= '9') return 26 + (c - '0');
  return -1;
}

void waitForEnter(const __FlashStringHelper *message) {
  Serial.println(message);
  Serial.println(F("Press ENTER when ready."));
  flushSerialInput();

  while (true) {
    if (Serial.available() > 0) {
      char c = Serial.read();
      if (c == '\n' || c == '\r') {
        // Consume a possible second newline character.
        delay(10);
        flushSerialInput();
        return;
      }
    }
  }
}

bool drawNameStrokes(const char *name) {
  const float charWidthMM = 5.0f * FONT_CELL_MM;
  const float charAdvanceMM = charWidthMM + FONT_CHAR_SPACING_MM;
  const float textHeightMM = 7.0f * FONT_CELL_MM;
  const float startX = DRAWING_MARGIN_MM;
  const float startY = DRAWING_MARGIN_MM;

  float textWidthMM = (strlen(name) == 0) ? 0 :
                      (strlen(name) * charAdvanceMM - FONT_CHAR_SPACING_MM);

  if (startX + textWidthMM > Y_MAX_MM || startY + textHeightMM > X_MAX_MM) {
    Serial.println(F("ERROR: Name is too large for the configured drawing area."));
    return false;
  }

  for (uint8_t charPos = 0; name[charPos] != '\0'; charPos++) {
    int index = fontIndex(name[charPos]);

    if (name[charPos] == ' ') continue;

    if (index < 0) {
      Serial.print(F("Unsupported character: "));
      Serial.println(name[charPos]);
      Serial.println(F("Use A-Z, 0-9, and spaces."));
      return false;
    }

    float charBaseX = startX + charPos * charAdvanceMM;

    for (uint8_t row = 0; row < 7; row++) {
      uint8_t bits = FONT_5X7[index][row];
      uint8_t col = 0;

      while (col < 5) {
        // Find the next lit pixel.
        while (col < 5 && !(bits & (1 << (4 - col)))) col++;
        if (col >= 5) break;

        uint8_t firstCol = col;

        // Find the end of this contiguous horizontal run.
        while (col < 5 && (bits & (1 << (4 - col)))) col++;
        uint8_t lastCol = col - 1;

        float strokeStartX = charBaseX + firstCol * FONT_CELL_MM;
        float strokeEndX = charBaseX + (lastCol + 1) * FONT_CELL_MM;
        float strokeY = startY + (6 - row) * FONT_CELL_MM;

        // No automatic pen lift exists. Ask the operator to lift it
        // while the plotter travels to the next independent stroke.
        waitForEnter(F("Lift the pen manually; plotter will move to the next stroke."));
        if (!movePlotTo(strokeStartX, strokeY)) return false;

        waitForEnter(F("Lower the pen manually onto the paper."));
        if (!movePlotXTo(strokeEndX)) return false;
      }
    }
  }

  return true;
}

void testTC07_WriteName() {
  Serial.println(F("\n========== TC-07: WRITE A NAME =========="));
  Serial.println(F("The pen is not lifted automatically."));
  Serial.println(F("You must manually lift and lower it when prompted."));
  Serial.println(F("Enter a name using A-Z, 0-9, or spaces."));

  // The menu command's newline has already been consumed before this read.
  char nameBuffer[25];
  uint8_t length = 0;

  while (true) {
    if (Serial.available() > 0) {
      char c = Serial.read();
      if (c == '\n' || c == '\r') break;
      if (length < sizeof(nameBuffer) - 1) {
        nameBuffer[length++] = c;
      }
    }
  }
  nameBuffer[length] = '\0';

  if (length == 0) {
    strncpy(nameBuffer, DEFAULT_NAME, sizeof(nameBuffer) - 1);
    nameBuffer[sizeof(nameBuffer) - 1] = '\0';
  }

  Serial.print(F("Name to write: "));
  Serial.println(nameBuffer);

  bool ok = homeAxis(AXIS_X) && homeAxis(AXIS_Y);
  if (ok) {
    Serial.println(F("Starting operator-assisted lettering."));
    ok = drawNameStrokes(nameBuffer);
  }

  reportResult("TC-07", ok);
}

// ============================================================
// 14. RESULT REPORTING / SERIAL MENU
// ============================================================

void reportResult(const char *testName, bool passed) {
  Serial.println();
  Serial.print(F("========== "));
  Serial.print(testName);
  Serial.print(F(": "));
  Serial.print(passed ? F("PASS") : F("FAIL / ABORTED"));
  Serial.println(F(" =========="));
  printMenu();
}

void printMenu() {
  Serial.println();
  Serial.println(F("========= PEN PLOTTER TEST MENU ========="));
  Serial.println(F("1 - TC-01: X-axis (left / right)"));
  Serial.println(F("2 - TC-02: Y-axis (towards / away)"));
  Serial.println(F("3 - TC-03: Z-axis (bed up / down)"));
  Serial.println(F("4 - TC-04: Homing all axes"));
  Serial.println(F("5 - TC-05: Three homing cycles"));
  Serial.println(F("6 - TC-06: Draw 5 x 5 cm square"));
  Serial.println(F("7 - TC-07: Write a name"));
  Serial.println(F("0 - Show menu"));
  Serial.println(F("During motor movement, send any character to abort."));
  Serial.println(F("========================================="));
  Serial.println(F("Enter test number:"));
}

// ============================================================
// 15. SETUP / MAIN LOOP
// ============================================================

void setup() {
  Serial.begin(9600);

  pinMode(xSwitchPin, INPUT_PULLUP);
  pinMode(ySwitchPin, INPUT_PULLUP);
  pinMode(zSwitchPin, INPUT_PULLUP);

  pinMode(enablePin, OUTPUT);
  digitalWrite(enablePin, DRIVER_DISABLE_LEVEL);

  pinMode(xDir, OUTPUT);
  pinMode(xStep, OUTPUT);
  pinMode(yDir, OUTPUT);
  pinMode(yStep, OUTPUT);
  pinMode(zDir, OUTPUT);
  pinMode(zStep, OUTPUT);

  digitalWrite(xStep, LOW);
  digitalWrite(yStep, LOW);
  digitalWrite(zStep, LOW);

  enableDrivers();

  Serial.println(F("\nARDUINO PEN PLOTTER TEST PROGRAM"));
  Serial.println(F("TMC2209 STEP/DIR control"));
  Serial.println(F("Serial baud rate: 9600"));
  Serial.println(F("Endstops: INPUT_PULLUP, LOW = pressed"));
  Serial.println(F("\nIMPORTANT: Verify X_HOME_DIR, Y_HOME_DIR and Z_LOWER_DIRECTION."));
  Serial.println(F("Test homing carefully before running full test sequences."));
  Serial.println(F("TC-07 requires manual pen lifting between strokes."));

  printMenu();
}

void loop() {
  if (Serial.available() <= 0) return;

  char command = Serial.read();

  if (command == '\n' || command == '\r') return;

  // For command 7, consume the menu line ending before asking for the name.
  if (command == '7') {
    while (Serial.available() > 0 &&
           (Serial.peek() == '\n' || Serial.peek() == '\r')) {
      Serial.read();
    }
  }

  abortRequested = false;
  enableDrivers();

  switch (command) {
    case '1':
      testTC01_XAxis();
      break;

    case '2':
      testTC02_YAxis();
      break;

    case '3':
      testTC03_ZAxis();
      break;

    case '4':
      testTC04_Homing();
      break;

    case '5':
      testTC05_HomingCycles();
      break;

    case '6':
      testTC06_DrawSquare();
      break;

    case '7':
      testTC07_WriteName();
      break;

    case '0':
      printMenu();
      break;

    default:
      Serial.println(F("Unknown command. Enter 0 to show the menu."));
      break;
  }

  // Keep the drivers enabled after a test so the bed/axes do not drift.
  // Change to disableDrivers() here only if your mechanics safely hold position.
  enableDrivers();
}
