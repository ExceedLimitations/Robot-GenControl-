#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <math.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

const int SERVO_MIN_US = 600;
const int SERVO_MAX_US = 2400;

// Transition speed for Mode 1 Standing (adjustable live with 'snap <ms>')
int snapSpeedMs = 300;

// Speed and hold duration for Mode 2 Dab pose (adjustable live with 'dabspeed <ms>')
int dabSpeedMs = 280;
const unsigned long DAB_HOLD_MS = 2000; // 2 seconds

// =========================================================================
// JOINT MAPPING REFERENCE
// =========================================================================
// Index:  0     1     2     3     4     5     6     7   |  8     9    10    11    12    13    14    15
// Joint: RFoot RAnk RKnee RHipP RHipR RShP  RShR  RElb  | LFoot LAnk LKnee LHipP LHipR LShP  LShR  LElb

// =========================================================================
// MODE 1: CALIBRATED STANDING POSITION
// =========================================================================
const int standingAngles[16] = {
           75, 120, 85, 65, 75, 0, 60, 75, 75, 30, 70, 75, 95, 180, 90, 90
};

// =========================================================================
// MODE 2: DAB POSE (Right arm extended high-right, Left arm folded across face/chest)
// =========================================================================
const int dabPose[16] = {
           75, 112, 85, 65, 70,  160, 75, 100,  75, 38, 70, 75, 95,  45, 145, 180
};

float currentAngles[16];
bool isEnergized = false;
bool isDabbing = false;
unsigned long dabStartTime = 0;

void writeServoRaw(uint8_t ch, float angle) {
  int clamped = constrain((int)round(angle), 0, 180);
  int pulseUs = map(clamped, 0, 180, SERVO_MIN_US, SERVO_MAX_US);
  pwm.writeMicroseconds(ch, pulseUs);
  currentAngles[ch] = clamped;
}

// Turn off PWM signal to all 16 servos
void turnOffAll() {
  isDabbing = false;
  for (int i = 0; i < 16; i++) {
    pwm.setPWM(i, 0, 0);
  }
  isEnergized = false;
  Serial.println("Motors OFF (all servos relaxed).");
}

// Smoothly move ALL 16 servos at the same time with gentle ease-in-out
bool moveToPose(const int target[16], int durationMs) {
  if (!isEnergized) {
    for (int i = 0; i < 16; i++) {
      writeServoRaw(i, target[i]);
      delay(60);
    }
    isEnergized = true;
    return true;
  }

  float startAngles[16];
  int targetClamped[16];
  for (int i = 0; i < 16; i++) {
    startAngles[i] = currentAngles[i];
    targetClamped[i] = constrain(target[i], 0, 180);
  }

  const int stepDelayMs = 20;
  int numSteps = max(1, durationMs / stepDelayMs);

  for (int s = 1; s <= numSteps; s++) {
    if (isDabbing && Serial.available() > 0) {
      return false;
    }

    float p = (float)s / (float)numSteps;
    float eased = 0.5f * (1.0f - cosf(p * PI));

    for (int i = 0; i < 16; i++) {
      writeServoRaw(i, startAngles[i] + (targetClamped[i] - startAngles[i]) * eased);
    }
    delay(stepDelayMs);
  }
  return true;
}

// Mode 1: Calibrated Standing Position
void mode1_Stand() {
  isDabbing = false;
  Serial.println("Mode 1: Moving to STANDING position...");
  moveToPose(standingAngles, snapSpeedMs);
  Serial.println("Mode 1 active: Holding standing position.");
}

// Mode 2: Stand firmly, hit Dab pose, hold 2 seconds, then return to Stand
void mode2_StartDab() {
  mode1_Stand();
  delay(300);

  isDabbing = true;
  Serial.print("Mode 2: Dabbing at ");
  Serial.print(dabSpeedMs);
  Serial.println(" ms...");

  if (!moveToPose(dabPose, dabSpeedMs)) {
    isDabbing = false;
    return;
  }

  dabStartTime = millis();
  Serial.println("Mode 2 active: Holding Dab pose...");
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  pwm.begin();
  pwm.setOscillatorFrequency(27000000);
  pwm.setPWMFreq(50);
  delay(10);

  turnOffAll(); // Start safe with motors off

  Serial.println("\n=== 16-DOF Stand & Dab Controller ===");
  Serial.println("  1 or stand    : Mode 1 (Standing Position)");
  Serial.println("  2 or dab      : Mode 2 (Counterbalanced Stand & Dab Pose)");
  Serial.println("  snap <ms>     : Set Stand transition speed (default 300, range 100-1500)");
  Serial.println("  dabspeed <ms> : Set Dab transition speed (default 280, range 120-1000)");
  Serial.println("  0 or off      : Turn OFF all motors");
}

void loop() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() == 0) return;

    if (cmd == "1" || cmd.equalsIgnoreCase("stand")) {
      mode1_Stand();
    } else if (cmd == "2" || cmd.equalsIgnoreCase("dab")) {
      mode2_StartDab();
    } else if (cmd.startsWith("snap ") || cmd.startsWith("SNAP ")) {
      snapSpeedMs = constrain(cmd.substring(5).toInt(), 100, 1500);
      Serial.print("Stand transition speed set to ");
      Serial.print(snapSpeedMs);
      Serial.println(" ms.");
    } else if (cmd.startsWith("dabspeed ") || cmd.startsWith("DABSPEED ")) {
      dabSpeedMs = constrain(cmd.substring(9).toInt(), 120, 1000);
      Serial.print("Dab speed set to ");
      Serial.print(dabSpeedMs);
      Serial.println(" ms.");
    } else if (cmd == "0" || cmd.equalsIgnoreCase("off")) {
      turnOffAll();
    } else {
      Serial.println("Unknown command. Type '1' ('stand'), '2' ('dab'), 'snap <ms>', 'dabspeed <ms>', or '0' ('off').");
    }
  }

  // Dab routine (holds pose for 2 seconds, then smoothly returns to Stand)
  if (isDabbing) {
    if (millis() - dabStartTime >= DAB_HOLD_MS) {
      Serial.println("Dab complete -> returning to STANDING position.");
      mode1_Stand();
    }
  }
}