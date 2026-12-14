#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

// Safe pulse limits for MG996R / MG995 (avoids 180-deg clone glitches)
const int SERVO_MIN_US = 600;
const int SERVO_MAX_US = 2400;

// Transition speed in milliseconds
const int TRANSITION_MS = 1000;

// Fixed calibrated standing position
const int standingAngles[16] = {
  75, 120, 85, 65, 75, 0, 60, 75, 75, 30, 70, 75, 95, 180, 90, 90
};

// Working angles
int homeAngles[16] = {
  75, 120, 85, 65, 75, 0, 60, 75,   // Left  (CH 0 - 7)
  75,  30, 70, 75, 95, 180, 90, 90  // Right (CH 8 - 15)
};

struct Keyframe {
  int offsets[16];   // Degree offsets relative to standingAngles
  int moveMs;        // Transition duration (ms)
  int holdMs;        // Pause duration at target pose (ms)
};

// 2-step Squat with Arms Raised Cycle
const int SQUAT_FRAMES = 2;
const Keyframe squatSequence[SQUAT_FRAMES] = {
  // Frame 1: Target pose {75, 120, 150, 65, 145, 110, 20, 75, 75, 40, 10, 75, 25, 80, 125, 90}
  {{  0,  0,  65,  0,  70, 110, -40,  0,   0, 10, -60,  0, -70, -100, 35,  0 }, 1000, 300},
  // Frame 2: Return smoothly to standingAngles
  {{  0,  0,   0,  0,   0,   0,   0,  0,   0,  0,   0,  0,   0,    0,  0,  0 }, 1000, 300}
};

int activeChannel = -1;
bool isEnergized = false;

void writeServoRaw(uint8_t ch, float angle) {
  int clamped = constrain((int)round(angle), 0, 180);
  int pulseUs = map(clamped, 0, 180, SERVO_MIN_US, SERVO_MAX_US);
  pwm.writeMicroseconds(ch, pulseUs);
}

void relaxChannel(uint8_t ch) {
  pwm.setPWM(ch, 0, 0);
}

void relaxAll() {
  for (int i = 0; i < 16; i++) {
    relaxChannel(i);
  }
  activeChannel = -1;
  isEnergized = false;
  Serial.println("All servos RELAXED (PWM off).");
}

bool checkEmergencyAbort() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.equalsIgnoreCase("offall")) {
      relaxAll();
      return true;
    }
    if (cmd.equalsIgnoreCase("stop")) {
      Serial.println("Motion stopped by user.");
      return true;
    }
  }
  return false;
}

void moveServoSmooth(uint8_t ch, int targetAngle) {
  targetAngle = constrain(targetAngle, 0, 180);

  if (!isEnergized) {
    writeServoRaw(ch, targetAngle);
    homeAngles[ch] = targetAngle;
  } else {
    int startAngle = homeAngles[ch];
    int diff = abs(targetAngle - startAngle);
    if (diff > 0) {
      int durationMs = constrain(diff * 15, 60, 800);
      const int stepDelayMs = 20;
      int numSteps = max(1, durationMs / stepDelayMs);

      for (int s = 1; s <= numSteps; s++) {
        float p = (float)s / (float)numSteps;
        float eased = 0.5f * (1.0f - cos(p * PI));
        writeServoRaw(ch, startAngle + (targetAngle - startAngle) * eased);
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

bool smoothMoveAll(const int target[16], int durationMs) {
  if (!isEnergized) {
    for (int i = 0; i < 16; i++) {
      writeServoRaw(i, target[i]);
      homeAngles[i] = constrain(target[i], 0, 180);
      delay(60);
    }
    isEnergized = true;
    return true;
  }

  float startAngles[16];
  int targetClamped[16];
  for (int i = 0; i < 16; i++) {
    startAngles[i] = homeAngles[i];
    targetClamped[i] = constrain(target[i], 0, 180);
  }

  const int stepDelayMs = 20;
  int numSteps = max(1, durationMs / stepDelayMs);

  for (int s = 1; s <= numSteps; s++) {
    if (checkEmergencyAbort()) return false;

    float p = (float)s / (float)numSteps;
    float eased = 0.5f * (1.0f - cos(p * PI));

    for (int i = 0; i < 16; i++) {
      writeServoRaw(i, startAngles[i] + (targetClamped[i] - startAngles[i]) * eased);
    }
    delay(stepDelayMs);
  }

  for (int i = 0; i < 16; i++) {
    homeAngles[i] = targetClamped[i];
  }
  return true;
}

void playSequence(const Keyframe seq[], int frameCount, bool repeat) {
  Serial.println(repeat ? "Looping squat sequence (send 'stop' or 'offall' to halt)..."
                        : "Running single squat (send 'stop' or 'offall' to halt)...");
  do {
    for (int f = 0; f < frameCount; f++) {
      int frameTarget[16];
      for (int ch = 0; ch < 16; ch++) {
        frameTarget[ch] = constrain(standingAngles[ch] + seq[f].offsets[ch], 0, 180);
      }

      if (!smoothMoveAll(frameTarget, seq[f].moveMs)) return;

      int elapsed = 0;
      while (elapsed < seq[f].holdMs) {
        if (checkEmergencyAbort()) return;
        delay(20);
        elapsed += 20;
      }
    }
  } while (repeat);

  Serial.println("Squat complete.");
}

void resetAllToHome() {
  Serial.println("Smoothly resetting all servos to calibrated STANDING position...");
  if (smoothMoveAll(standingAngles, TRANSITION_MS)) {
    Serial.println("Standing position reset complete.");
  }
}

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
  if (smoothMoveAll(parsed, TRANSITION_MS)) {
    Serial.println("Loaded pose active! Select any channel ('s <0-15>') to keep adjusting.");
  }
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
  Wire.begin(21, 22);

  pwm.begin();
  pwm.setOscillatorFrequency(27000000);
  pwm.setPWMFreq(50);
  delay(10);

  relaxAll();

  Serial.println("\n=== 17-DOF Servo Calibration & Squat Loop ===");
  Serial.println("Commands:");
  Serial.println("  reset          : Move all 16 servos to STANDING position");
  Serial.println("  squat1         : Do 1 squat and return to standing");
  Serial.println("  squat          : Loop squat continuously ('stop' or 'offall' to halt)");
  Serial.println("  stop           : Pause motion in current position");
  Serial.println("  offall         : Relax ALL channels (emergency stop)");
  Serial.println("  s <0-15>       : Select & energize a channel");
  Serial.println("  <0-180> / + / -: Adjust active channel");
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
    } else if (input.equalsIgnoreCase("squat1")) {
      playSequence(squatSequence, SQUAT_FRAMES, false);
    } else if (input.equalsIgnoreCase("squat") || input.equalsIgnoreCase("loop")) {
      playSequence(squatSequence, SQUAT_FRAMES, true);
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