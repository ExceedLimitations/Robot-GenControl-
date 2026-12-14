#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <math.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

const int SERVO_MIN_US = 600;
const int SERVO_MAX_US = 2400;

// Transition speed for Mode 1 Standing (adjustable live with 'snap <ms>')
int snapSpeedMs = 300;

// Base transition speed for Mode 2 FSL routine (adjustable live with 'fslspeed <ms>')
int fslSpeedMs = 350;

// =========================================================================
// JOINT MAPPING REFERENCE
// =========================================================================
// Index:  0     1     2     3     4     5     6     7   |  8     9    10    11    12    13    14    15
// Joint: RFoot RAnk RKnee RHipP RHipR RShP  RShR  RElb  | LFoot LAnk LKnee LHipP LHipR LShP  LShR  LElb
//
// Arm Polarity Reference:
//   Right Arm: [5] RShP (0=down, 122=chest, 155=high) | [6] RShR (5=inward, 60=neutral) | [7] RElb (0=inward fold, 115=outward)
//   Left Arm:  [13] LShP (180=down, 58=chest)         | [14] LShR (145=inward, 90=neutral)| [15] LElb (180=inward fold, 90=neutral)

// =========================================================================
// MODE 1: CALIBRATED STANDING POSITION
// =========================================================================
const int standingAngles[16] = {
           75, 120, 85, 65, 75, 0, 60, 75, 75, 30, 70, 75, 95, 180, 90, 90
};

// Counterbalanced leg stance used while signing (ankles [1]=112, [9]=38)
const int balancedStance[16] = {
           75, 112, 85, 65, 75, 0, 60, 75, 75, 38, 70, 75, 95, 180, 90, 90
};

// =========================================================================
// MODE 2: FSL POSES ("Mabuhay! Ako si BB, Mahal Kita!")
// All poses preserve the counterbalanced leg stance ([1]=112, [9]=38)
// =========================================================================

// 1. HELLO: Right hand at temple -> sweeps forward/outward
const int fslHelloStart[16] = {
           75, 112, 85, 65, 75,  155, 18, 30,  75, 38, 70, 75, 95,  180, 90, 90
};
const int fslHelloEnd[16] = {
           75, 112, 85, 65, 75,  140, 45, 95,  75, 38, 70, 75, 95,  180, 90, 90
};

// 2. MY: Right hand pressed against center chest
const int fslMyChest[16] = {
           75, 112, 85, 65, 75,  105, 8, 10,   75, 38, 70, 75, 95,  180, 90, 90
};

// 3. NAME: Left arm held lower across chest; right hand positioned OVER it and taps downward
const int fslNameOpen[16] = {
           75, 112, 85, 65, 75,  136, 18, 28,  75, 38, 70, 75, 95,   82, 135, 160
};
const int fslNameTap[16] = {
           75, 112, 85, 65, 75,  116, 15, 20,  75, 38, 70, 75, 95,   82, 135, 160
};

// 4. B - B: Right arm held upright in signing space, slight hop/shift right for double letter
const int fslB1[16] = {
           75, 112, 85, 65, 75,  125, 30, 75,  75, 38, 70, 75, 95,  180, 90, 90
};
const int fslBShift[16] = {
           75, 112, 85, 65, 75,  135, 42, 88,  75, 38, 70, 75, 95,  180, 90, 90
};
const int fslB2[16] = {
           75, 112, 85, 65, 75,  125, 50, 95,  75, 38, 70, 75, 95,  180, 90, 90
};

// 5. I - LOVE - YOU: Point to chest -> cross/hug both arms over chest -> extend right arm forward
const int fslI[16] = {
           75, 112, 85, 65, 75,  108, 8, 10,   75, 38, 70, 75, 95,  180, 90, 90
};
const int fslLove[16] = {
           75, 112, 85, 65, 75,  118, 5, 0,    75, 38, 70, 75, 95,   68, 145, 180
};
const int fslYou[16] = {
           75, 112, 85, 65, 75,   95, 38, 85,  75, 38, 70, 75, 95,  180, 90, 90
};

// Keyframe structure for easy timing and sequence editing
struct FslStep {
  const int* pose;
  float speedMult;     // Multiplier applied to aslSpeedMs
  int holdMs;          // Pause after reaching pose
  const char* label;   // Printed to Serial Monitor (nullptr = silent)
};

const FslStep fslSequence[] = {
  // HELLO
  { fslHelloStart, 1.2f, 150, "  -> FSL: MABUHAY!" },
  { fslHelloEnd,   0.9f, 450, nullptr },

  // MY
  { fslMyChest,    1.1f, 450, "  -> FSL: AKING" },

  // NAME (double tap)
  { fslNameOpen,   1.1f, 100, "  -> FSL: PANGALAN AY" },
  { fslNameTap,    0.6f, 100, nullptr },
  { fslNameOpen,   0.6f,  80, nullptr },
  { fslNameTap,    0.6f, 350, nullptr },

  // BB (fingerspelled double-letter bounce)
  { fslB1,         1.1f, 380, "  -> FSL: B" },
  { fslBShift,     0.5f,  40, nullptr },
  { fslB2,         0.6f, 480, "  -> FSL: B (BB)" },

  // I LOVE YOU
  { fslI,          1.0f, 350, "  -> FSL: AKO AY" },
  { fslLove,       1.2f, 650, "  -> FSL: MAHAL" },
  { fslYou,        1.0f, 650, "  -> FSL: KA" }
};
const int FSL_STEP_COUNT = sizeof(fslSequence) / sizeof(fslSequence[0]);

float currentAngles[16];
bool isEnergized = false;
bool isSigning = false;
int fslIndex = 0;

void writeServoRaw(uint8_t ch, float angle) {
  int clamped = constrain((int)round(angle), 0, 180);
  int pulseUs = map(clamped, 0, 180, SERVO_MIN_US, SERVO_MAX_US);
  pwm.writeMicroseconds(ch, pulseUs);
  currentAngles[ch] = clamped;
}

// Holds the counterbalanced standing stance on Right Leg (0-4) and Left Leg (8-12)
void holdBalancedLegs() {
  const int legChannels[10] = {0, 1, 2, 3, 4, 8, 9, 10, 11, 12};
  for (int i = 0; i < 10; i++) {
    int ch = legChannels[i];
    writeServoRaw(ch, balancedStance[ch]);
  }
}

// Turn off PWM signal to all 16 servos
void turnOffAll() {
  isSigning = false;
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
    if (isSigning && Serial.available() > 0) {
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

// Smoothly moves ONLY the arms (5,6,7 and 13,14,15) while locking legs in counterbalanced stance
bool moveArmsWhileStanding(const int target[16], int durationMs) {
  const int armChannels[6] = {5, 6, 7, 13, 14, 15};
  float startArmAngles[6];
  int targetArmClamped[6];

  for (int i = 0; i < 6; i++) {
    int ch = armChannels[i];
    startArmAngles[i] = currentAngles[ch];
    targetArmClamped[i] = constrain(target[ch], 0, 180);
  }

  const int stepDelayMs = 20;
  int numSteps = max(1, durationMs / stepDelayMs);

  for (int s = 1; s <= numSteps; s++) {
    if (isSigning && Serial.available() > 0) {
      return false;
    }

    float p = (float)s / (float)numSteps;
    float eased = 0.5f * (1.0f - cosf(p * PI));

    // Keep all 10 leg servos actively holding the counterbalanced stance
    holdBalancedLegs();

    for (int i = 0; i < 6; i++) {
      int ch = armChannels[i];
      writeServoRaw(ch, startArmAngles[i] + (targetArmClamped[i] - startArmAngles[i]) * eased);
    }
    delay(stepDelayMs);
  }
  return true;
}

// Interruptible hold between FSL signs while keeping legs actively balanced
bool pauseWhileSigning(int durationMs) {
  unsigned long start = millis();
  while (millis() - start < (unsigned long)durationMs) {
    if (Serial.available() > 0) {
      return false;
    }
    holdBalancedLegs();
    delay(20);
  }
  return true;
}

// Mode 1: Calibrated Standing Position
void mode1_Stand() {
  isSigning = false;
  Serial.println("Mode 1: Moving to STANDING position...");
  moveToPose(standingAngles, snapSpeedMs);
  Serial.println("Mode 1 active: Holding standing position.");
}

// Mode 2: Sign "Mabuhay! Ako si BB, Mahal Kita!" in FSL, then return to Stand
void mode2_StartFSL() {
  mode1_Stand();
  delay(400);

  isSigning = true;
  fslIndex = 0;
  Serial.println("Mode 2: Signing FSL -> \"Mabuhay! Ako si BB, Mahal Kita!\"...");
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  pwm.begin();
  pwm.setOscillatorFrequency(27000000);
  pwm.setPWMFreq(50);
  delay(10);

  turnOffAll(); // Start safe with motors off

  Serial.println("\n=== 16-DOF Stand & ASL Controller ===");
  Serial.println("  1 or stand     : Mode 1 (Standing Position)");
  Serial.println("  2 or fsl       : Mode 2 (FSL: Mabuhay! Ako si BB, Mahal Kita!)");
  Serial.println("  snap <ms>      : Set Stand transition speed (default 300, range 100-1500)");
  Serial.println("  fslspeed <ms>  : Set FSL base speed (default 350, range 150-1500)");
  Serial.println("  0 or off       : Turn OFF all motors");
}

void loop() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() == 0) return;

    if (cmd == "1" || cmd.equalsIgnoreCase("stand")) {
      mode1_Stand();
    } else if (cmd == "2" || cmd.equalsIgnoreCase("asl")) {
      mode2_StartFSL();
    } else if (cmd.startsWith("snap ") || cmd.startsWith("SNAP ")) {
      snapSpeedMs = constrain(cmd.substring(5).toInt(), 100, 1500);
      Serial.print("Stand transition speed set to ");
      Serial.print(snapSpeedMs);
      Serial.println(" ms.");
    } else if (cmd.startsWith("fslspeed ") || cmd.startsWith("FSLSPEED ")) {
      fslSpeedMs = constrain(cmd.substring(9).toInt(), 150, 1500);
      Serial.print("FSL base speed set to ");
      Serial.print(fslSpeedMs);
      Serial.println(" ms.");
    } else if (cmd == "0" || cmd.equalsIgnoreCase("off")) {
      turnOffAll();
    } else {
      Serial.println("Unknown command. Type '1' ('stand'), '2' ('fsl'), 'snap <ms>', 'fslspeed <ms>', or '0' ('off').");
    }
  }

  // Mode 2: FSL routine ("Hello, My Name is BB, I Love You")
  if (isSigning) {
    if (fslIndex >= FSL_STEP_COUNT) {
      Serial.println("FSL routine complete -> returning to STANDING position.");
      mode1_Stand();
    } else {
      const FslStep& step = fslSequence[fslIndex];
      if (step.label != nullptr) {
        Serial.println(step.label);
      }

      int moveDuration = max(120, (int)round(fslSpeedMs * step.speedMult));
      if (moveArmsWhileStanding(step.pose, moveDuration)) {
        if (step.holdMs <= 0 || pauseWhileSigning(step.holdMs)) {
          fslIndex++;
        }
      }
    }
  }
}