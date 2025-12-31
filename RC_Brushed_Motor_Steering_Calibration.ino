//*****************************************************************************
//***********************STEERING SERVO CALIBRATION TOOL**********************
//*****************************************************************************
// This sketch helps you find the correct servoMin and servoMax values for
// your steering servo to ensure the wheels are properly centered and aligned.
//
// INSTRUCTIONS:
// 1. Upload this sketch to your ESP32
// 2. Open Serial Monitor (115200 baud)
// 3. Use the on-screen menu to adjust servo position
// 4. Find the values where wheels are at full left and full right
// 5. Update servoMin and servoMax in Model_Variables.h
//
// CONTROLS:
// - Type numbers to set microsecond value directly (e.g., "1500")
// - '+' = increase by 10µs
// - '-' = decrease by 10µs
// - '>' = increase by 50µs
// - '<' = decrease by 50µs
// - 'c' = set to calculated center
// - 'l' = save current as LEFT endpoint
// - 'r' = save current as RIGHT endpoint
// - 's' = show saved endpoints
// - 't' = test sweep between saved endpoints
// - 'h' = show help menu
//
// Board: MH ET LIVE ESP32MiniKit
// Author: Claude Code - December 2025
//*****************************************************************************

#include <ESP32Servo.h>

//****************Servo Configuration******************************/
Servo steerServo;
int servoPin = 4;              // GPIO4 - same as main project

// Servo pulse width range (microseconds)
// Standard RC servos typically: 1000µs to 2000µs
// But your servo may have different limits
int currentPosition = 1500;    // Start at typical center
int minPulse = 500;            // Absolute minimum to prevent damage
int maxPulse = 2500;           // Absolute maximum to prevent damage

// Saved calibration values
int savedLeft = 1225;          // Default from Model_Variables.h
int savedRight = 2025;         // Default from Model_Variables.h
bool leftSaved = false;
bool rightSaved = false;

//*****************************************************************************
//********************************SETUP****************************************
//*****************************************************************************
void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("╔════════════════════════════════════════════════════════════╗");
  Serial.println("║     STEERING SERVO CALIBRATION TOOL                       ║");
  Serial.println("║     ESP32 RC Car Controller                               ║");
  Serial.println("╚════════════════════════════════════════════════════════════╝");
  Serial.println();

  // Initialize servo
  Serial.println("Initializing servo...");
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  steerServo.setPeriodHertz(50);        // Standard 50 Hz
  steerServo.attach(servoPin, 500, 2500); // Wide range for calibration

  // Move to center position
  steerServo.writeMicroseconds(currentPosition);
  delay(500);

  Serial.println("✓ Servo initialized on GPIO 4");
  Serial.println();

  printHelp();
  printStatus();
}

//*****************************************************************************
//********************************LOOP*****************************************
//*****************************************************************************
void loop() {
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();

    if (input.length() > 0) {
      processCommand(input);
    }
  }
}

//*****************************************************************************
//***************************COMMAND PROCESSING********************************
//*****************************************************************************
void processCommand(String cmd) {
  char firstChar = cmd.charAt(0);

  // Check if it's a number (direct position entry)
  if (isDigit(firstChar)) {
    int newPos = cmd.toInt();
    if (newPos >= minPulse && newPos <= maxPulse) {
      currentPosition = newPos;
      updateServo();
    } else {
      Serial.print("⚠️  Invalid value! Must be between ");
      Serial.print(minPulse);
      Serial.print(" and ");
      Serial.println(maxPulse);
    }
    return;
  }

  // Process single character commands
  switch (firstChar) {
    case '+':
      currentPosition += 10;
      if (currentPosition > maxPulse) currentPosition = maxPulse;
      updateServo();
      break;

    case '-':
      currentPosition -= 10;
      if (currentPosition < minPulse) currentPosition = minPulse;
      updateServo();
      break;

    case '>':
      currentPosition += 50;
      if (currentPosition > maxPulse) currentPosition = maxPulse;
      updateServo();
      break;

    case '<':
      currentPosition -= 50;
      if (currentPosition < minPulse) currentPosition = minPulse;
      updateServo();
      break;

    case 'c':
    case 'C':
      if (leftSaved && rightSaved) {
        currentPosition = (savedLeft + savedRight) / 2;
      } else {
        currentPosition = 1500; // Default center
      }
      updateServo();
      Serial.println("→ Moved to center position");
      break;

    case 'l':
    case 'L':
      savedLeft = currentPosition;
      leftSaved = true;
      Serial.println("✓ LEFT endpoint saved: " + String(savedLeft) + "µs");
      printCalibrationSummary();
      break;

    case 'r':
    case 'R':
      savedRight = currentPosition;
      rightSaved = true;
      Serial.println("✓ RIGHT endpoint saved: " + String(savedRight) + "µs");
      printCalibrationSummary();
      break;

    case 's':
    case 'S':
      printCalibrationSummary();
      break;

    case 't':
    case 'T':
      testSweep();
      break;

    case 'h':
    case 'H':
    case '?':
      printHelp();
      break;

    default:
      Serial.println("⚠️  Unknown command. Type 'h' for help.");
      break;
  }
}

//*****************************************************************************
//*****************************HELPER FUNCTIONS********************************
//*****************************************************************************

void updateServo() {
  steerServo.writeMicroseconds(currentPosition);
  printStatus();
}

void printStatus() {
  Serial.println();
  Serial.println("┌─────────────────────────────────────────────┐");
  Serial.print("│ Current Position: ");
  Serial.print(currentPosition);
  Serial.print(" µs");

  // Visual position indicator
  int barPosition = map(currentPosition, minPulse, maxPulse, 0, 20);
  Serial.print("  ");
  Serial.print("[");
  for (int i = 0; i < 20; i++) {
    if (i == barPosition) {
      Serial.print("█");
    } else if (i == 10) {
      Serial.print("|"); // Center marker
    } else {
      Serial.print("·");
    }
  }
  Serial.println("]");

  Serial.print("│ Range: ");
  Serial.print(minPulse);
  Serial.print("µs (min) ← → ");
  Serial.print(maxPulse);
  Serial.println("µs (max)");
  Serial.println("└─────────────────────────────────────────────┘");
  Serial.print("> ");
}

void printCalibrationSummary() {
  Serial.println();
  Serial.println("╔════════════════════════════════════════════════╗");
  Serial.println("║        CALIBRATION SUMMARY                     ║");
  Serial.println("╠════════════════════════════════════════════════╣");

  if (leftSaved) {
    Serial.print("║ LEFT endpoint:   ");
    Serial.print(savedLeft);
    Serial.println(" µs  ✓                  ║");
  } else {
    Serial.println("║ LEFT endpoint:   Not saved yet              ║");
  }

  if (rightSaved) {
    Serial.print("║ RIGHT endpoint:  ");
    Serial.print(savedRight);
    Serial.println(" µs  ✓                  ║");
  } else {
    Serial.println("║ RIGHT endpoint:  Not saved yet              ║");
  }

  if (leftSaved && rightSaved) {
    int center = (savedLeft + savedRight) / 2;
    int range = abs(savedRight - savedLeft);

    Serial.println("╠════════════════════════════════════════════════╣");
    Serial.print("║ Calculated Center: ");
    Serial.print(center);
    Serial.println(" µs                   ║");
    Serial.print("║ Total Range:       ");
    Serial.print(range);
    Serial.println(" µs                   ║");
    Serial.println("╠════════════════════════════════════════════════╣");
    Serial.println("║ Add these to Model_Variables.h:                ║");
    Serial.println("╠════════════════════════════════════════════════╣");
    Serial.print("║ #define MV_servoMin ");
    Serial.print(savedLeft);
    Serial.println("                     ║");
    Serial.print("║ #define MV_servoMax ");
    Serial.print(savedRight);
    Serial.println("                     ║");
  }

  Serial.println("╚════════════════════════════════════════════════╝");
  Serial.println();
}

void testSweep() {
  if (!leftSaved || !rightSaved) {
    Serial.println("⚠️  Save both LEFT and RIGHT endpoints first!");
    return;
  }

  Serial.println();
  Serial.println("Testing sweep between saved endpoints...");
  Serial.println("Watch your steering to verify full range of motion.");
  Serial.println();

  // Center
  Serial.print("→ Center (");
  int center = (savedLeft + savedRight) / 2;
  Serial.print(center);
  Serial.println("µs)");
  steerServo.writeMicroseconds(center);
  delay(1000);

  // Left
  Serial.print("→ Full LEFT (");
  Serial.print(savedLeft);
  Serial.println("µs)");
  steerServo.writeMicroseconds(savedLeft);
  delay(1000);

  // Center
  Serial.print("→ Center (");
  Serial.print(center);
  Serial.println("µs)");
  steerServo.writeMicroseconds(center);
  delay(1000);

  // Right
  Serial.print("→ Full RIGHT (");
  Serial.print(savedRight);
  Serial.println("µs)");
  steerServo.writeMicroseconds(savedRight);
  delay(1000);

  // Back to center
  Serial.print("→ Center (");
  Serial.print(center);
  Serial.println("µs)");
  steerServo.writeMicroseconds(center);
  delay(500);

  // Return to current position
  currentPosition = center;
  Serial.println();
  Serial.println("✓ Test complete - returned to center");
  printStatus();
}

void printHelp() {
  Serial.println("╔════════════════════════════════════════════════════════════╗");
  Serial.println("║                    COMMAND REFERENCE                       ║");
  Serial.println("╠════════════════════════════════════════════════════════════╣");
  Serial.println("║ POSITION CONTROL:                                          ║");
  Serial.println("║   1500       Set position to 1500µs (type any number)     ║");
  Serial.println("║   +          Increase by 10µs                              ║");
  Serial.println("║   -          Decrease by 10µs                              ║");
  Serial.println("║   >          Increase by 50µs (shift+.)                    ║");
  Serial.println("║   <          Decrease by 50µs (shift+,)                    ║");
  Serial.println("║   c          Go to calculated center                       ║");
  Serial.println("╠════════════════════════════════════════════════════════════╣");
  Serial.println("║ CALIBRATION:                                               ║");
  Serial.println("║   l          Save current position as LEFT endpoint        ║");
  Serial.println("║   r          Save current position as RIGHT endpoint       ║");
  Serial.println("║   s          Show saved calibration values                 ║");
  Serial.println("║   t          Test sweep between saved endpoints            ║");
  Serial.println("╠════════════════════════════════════════════════════════════╣");
  Serial.println("║ OTHER:                                                     ║");
  Serial.println("║   h or ?     Show this help menu                           ║");
  Serial.println("╚════════════════════════════════════════════════════════════╝");
  Serial.println();
  Serial.println("CALIBRATION PROCEDURE:");
  Serial.println("1. Move servo until wheels point FULL LEFT (use +/- or type value)");
  Serial.println("2. Press 'l' to save LEFT endpoint");
  Serial.println("3. Move servo until wheels point FULL RIGHT");
  Serial.println("4. Press 'r' to save RIGHT endpoint");
  Serial.println("5. Press 's' to see calibration summary");
  Serial.println("6. Press 't' to test the full sweep");
  Serial.println("7. Update Model_Variables.h with the displayed values");
  Serial.println();

  Serial.println("⚠️  SAFETY WARNINGS:");
  Serial.println("   • Don't force the servo beyond mechanical limits!");
  Serial.println("   • If you hear grinding, STOP immediately");
  Serial.println("   • Typical range is 1000-2000µs, but varies by servo");
  Serial.println("   • Your current defaults: LEFT=" + String(savedLeft) +
                 "µs, RIGHT=" + String(savedRight) + "µs");
  Serial.println();
}

//*****************************************************************************
//***********************************END***************************************
//*****************************************************************************
