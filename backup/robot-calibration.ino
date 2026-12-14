#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

// Safe pulse limits for MG996R / MG995 (avoids 180-deg clone glitches)
const int SERVO_MIN_US = 600;
const int SERVO_MAX_US = 2400;

// Transition speed in milliseconds (increase to 1500 or 2000 for even slower moves)
const int TRANSITION_MS = 1000;

// Fixed calibrated standing position (used by 'reset')
const int standingAngles[16] = {
 75, 120, 85, 65, 75, 0, 60, 75, 75, 30, 70, 75, 95, 180, 90, 90
};

// Working angles (starts at standingAngles, updated as you calibrate or load)
int homeAngles[16] = {
  75, 120, 85, 58, 75,   0, 60, 75,   // Left  (CH 0 - 7)
  75,  30, 70, 85, 95, 180, 90, 90    // Right (CH 8 - 15)
};

int activeChannel = -1; // No channel active on boot
bool isEnergized = false;

void writeServoRaw(uint8_t ch, float angle) {
  int clamped = constrain((int)round(angle), 0, 180);
  int pulseUs = map(clamped, 0, 180, SERVO_MIN_US, SERVO_MAX_US);
  pwm.writeMicroseconds(ch, pulseUs);
}

// Smoothly move a single channel (prevents sudden jerks on big angle jumps)
void moveServoSmooth(uint8_t ch, int targetAngle) {
  targetAngle = constrain(targetAngle, 0, 180);

  if (!isEnergized) {
    writeServoRaw(ch, targetAngle);
    homeAngles[ch] = targetAngle;
  } else {
    int startAngle = homeAngles[ch];
    int diff = abs(targetAngle - startAngle);
    if (diff > 0) {
      // Scale duration by angle difference (~15 ms per degree, capped at 800 ms)
      int durationMs = constrain(diff * 15, 60, 800);
      const int stepDelayMs = 20;
      int numSteps = max(1, durationMs / stepDelayMs);

      for (int s = 1; s <= numSteps; s++) {
        float p = (float)s / (float)numSteps;
        writeServoRaw(ch, startAngle + (targetAngle - startAngle) * p);
        delay(stepDelayMs);
      }
    } else {
      writeServoRaw(ch, targetAngle);
    }
    homeAngles[ch] = targetAngle;
  }

  Serial.print("CH ");
  Serial.print(ch);
  Serial.print(" -> ");
  Serial.print(targetAngle);
  Serial.println(" deg");
}

// Smoothly move ALL 16 servos at the same time
void smoothMoveAll(const int target[16], int durationMs) {
  if (!isEnergized) {
    // First wake-up from OFF: stagger slightly to avoid a power brownout
    for (int i = 0; i < 16; i++) {
      writeServoRaw(i, target[i]);
      homeAngles[i] = constrain(target[i], 0, 180);
      delay(60);
    }
    isEnergized = true;
    return;
  }

  float startAngles[16];
  int targetClamped[16];
  for (int i = 0; i < 16; i++) {
    startAngles[i] = homeAngles[i];
    targetClamped[i] = constrain(target[i], 0, 180);
  }

  const int stepDelayMs = 20; // 50 Hz update rate
  int numSteps = max(1, durationMs / stepDelayMs);

  for (int s = 1; s <= numSteps; s++) {
    float p = (float)s / (float)numSteps;
    for (int i = 0; i < 16; i++) {
      writeServoRaw(i, startAngles[i] + (targetClamped[i] - startAngles[i]) * p);
    }
    delay(stepDelayMs);
  }

  for (int i = 0; i < 16; i++) {
    homeAngles[i] = targetClamped[i];
  }
}

void relaxChannel(uint8_t ch) {
  pwm.setPWM(ch, 0, 0); // Stops PWM signal so servo goes limp
}

void relaxAll() {
  for (int i = 0; i < 16; i++) {
    relaxChannel(i);
  }
  activeChannel = -1;
  isEnergized = false;
  Serial.println("All servos RELAXED (PWM off).");
}

void resetAllToHome() {
  Serial.println("Smoothly resetting all servos to calibrated STANDING position...");
  smoothMoveAll(standingAngles, TRANSITION_MS);
  Serial.println("Standing position reset complete.");
}

// Parse and smoothly apply 16 angles from Serial input
void loadAnglesFromText(String data) {
  int braceIdx = data.indexOf('{');
  if (braceIdx != -1) {
    data = data.substring(braceIdx + 1);
  }

  int parsed[16];
  int count = 0;
  int i = 0;
  int len = data.length();

  while (i < len && count < 16) {
    while (i < len && !isDigit(data.charAt(i))) {
      i++;
    }
    if (i >= len) break;

    int val = 0;
    while (i < len && isDigit(data.charAt(i))) {
      val = val * 10 + (data.charAt(i) - '0');
      i++;
    }
    parsed[count++] = constrain(val, 0, 180);
  }

  if (count != 16) {
    Serial.print("Load failed: expected 16 angles, got ");
    Serial.println(count);
    return;
  }

  Serial.println("Smoothly transitioning all 16 servos to loaded pose...");
  smoothMoveAll(parsed, TRANSITION_MS);
  Serial.println("Loaded pose active! Select any channel ('s <0-15>') to keep adjusting.");
}

void printHomeArray() {
  Serial.println("\n--- Copy this into your main code ---");
  Serial.print("int homeAngles[16] = {");
  for (int i = 0; i < 16; i++) {
    Serial.print(homeAngles[i]);
    if (i < 15) Serial.print(", ");
  }
  Serial.println("};");
  Serial.println("-------------------------------------\n");
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22); // SDA = D21, SCL = D22

  pwm.begin();
  pwm.setOscillatorFrequency(27000000);
  pwm.setPWMFreq(50);
  delay(10);

  // Keep all servos off at startup for safety
  relaxAll();

  Serial.println("\n=== 17-DOF Servo Calibration & Soft Reset ===");
  Serial.println("Commands:");
  Serial.println("  s <0-15>       : Select & energize a channel (e.g., 's 0')");
  Serial.println("  <0-180>        : Smoothly move active channel to angle (e.g., '85')");
  Serial.println("  + / -          : Nudge active channel by +2 or -2 degrees");
  Serial.println("  load <16 vals> : Smoothly load a saved pose (all 16 servos at once)");
  Serial.println("  off            : Relax active channel");
  Serial.println("  offall         : Relax ALL channels (emergency stop)");
  Serial.println("  reset          : Smoothly move all 16 channels to STANDING position");
  Serial.println("  p              : Print current homeAngles array");
}

void loop() {
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    if (input.length() == 0) return;

    if (input.equalsIgnoreCase("offall")) {
      relaxAll();
    } else if (input.equalsIgnoreCase("off")) {
      if (activeChannel >= 0) {
        relaxChannel(activeChannel);
        Serial.print("CH ");
        Serial.print(activeChannel);
        Serial.println(" relaxed.");
      }
    } else if (input.equalsIgnoreCase("p")) {
      printHomeArray();
    } else if (input.equalsIgnoreCase("reset")) {
      resetAllToHome();
    } else if (input.startsWith("load ") || input.startsWith("LOAD ")) {
      loadAnglesFromText(input.substring(5));
    } else if (input.startsWith("s ") || input.startsWith("S ")) {
      int ch = input.substring(2).toInt();
      if (ch >= 0 && ch <= 15) {
        activeChannel = ch;
        Serial.print("Selected CH ");
        Serial.println(activeChannel);
        moveServoSmooth(activeChannel, homeAngles[activeChannel]);
      } else {
        Serial.println("Invalid channel. Use 0 to 15.");
      }
    } else if (input == "+") {
      if (activeChannel >= 0) moveServoSmooth(activeChannel, homeAngles[activeChannel] + 2);
    } else if (input == "-") {
      if (activeChannel >= 0) moveServoSmooth(activeChannel, homeAngles[activeChannel] - 2);
    } else if (isDigit(input.charAt(0))) {
      if (activeChannel >= 0) {
        moveServoSmooth(activeChannel, input.toInt());
      } else {
        Serial.println("Select a channel first (e.g., 's 0').");
      }
    }
  }
}