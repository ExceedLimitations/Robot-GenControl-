#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <math.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

const int SERVO_MIN_US = 600;
const int SERVO_MAX_US = 2400;

// Crisp, controlled transition speed for Modes 1, 2, 3 (adjustable live with 'snap <ms>')
int snapSpeedMs = 300;

// Speed and duration for the Mode 4 walking loop
int walkSpeedMs = 400;
int stepPauseMs = 50;
const unsigned long WALK_DURATION_MS = 5000; // 5 seconds

// Speed and count for Mode 5 clapping (adjustable live with 'clapspeed <ms>')
int clapSpeedMs = 200;
const int CLAP_COUNT = 5;

// Speed and count for Mode 6 waving
int waveSpeedMs = 220;
const int WAVE_COUNT = 4;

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
// MODE 2: WALK STEP 1
// =========================================================================
const int walkStep1[16] = {
           75, 95, 95, 65, 120, 0, 60, 75, 75, 20, 70, 75, 100, 180, 90, 90
};

// =========================================================================
// MODE 3: WALK STEP 2
// =========================================================================
const int walkStep2[16] = {
           75, 135, 90, 71, 70, 0, 60, 75, 75, 50, 55, 80, 65, 180, 90, 90
};

// =========================================================================
// MODE 5: CLAP POSES (Absolute maximum inward convergence: [5]=122, [6]=5, [7]=0 | [13]=58, [14]=145, [15]=180)
// =========================================================================
const int clapCenter[16] = {
           75, 112, 85, 65, 75,  122, 5, 0,    75, 38, 70, 75, 95,  58, 145, 180
};

const int clapOpen[16] = {
           75, 112, 85, 65, 75,  122, 35, 65,  75, 38, 70, 75, 95,  58, 115, 115
};

// =========================================================================
// MODE 6: WAVE POSES (Counterbalanced ankles [1]=112, [9]=38 + upright arm [5]=155)
// =========================================================================
const int waveLeftSwing[16] = {
           75, 112, 85, 65, 75,  155, 25, 45,  75, 38, 70, 75, 95,  180, 90, 90
};

const int waveRightSwing[16] = {
           75, 112, 85, 65, 75,  155, 25, 115, 75, 38, 70, 75, 95,  180, 90, 90
};

float currentAngles[16];
bool isEnergized = false;
bool isWalking = false;
bool isClapping = false;
bool isWaving = false;
int walkPhase = 0; // 0 = Step 1, 1 = Step 2
int clapStep = 0;  // 0 = Open, 1 = Center (Clap)
int waveStep = 0;  // 0 = Left Swing, 1 = Right Swing
int clapsCompleted = 0;
int wavesCompleted = 0;
unsigned long walkStartTime = 0;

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
    writeServoRaw(ch, clapCenter[ch]);
  }
}

// Turn off PWM signal to all 16 servos
void turnOffAll() {
  isWalking = false;
  isClapping = false;
  isWaving = false;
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
    if ((isWalking || isClapping || isWaving) && Serial.available() > 0) {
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
    if ((isClapping || isWaving) && Serial.available() > 0) {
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

// Mode 1: Calibrated Standing Position
void mode1_Stand() {
  isWalking = false;
  isClapping = false;
  isWaving = false;
  Serial.println("Mode 1: Moving to STANDING position...");
  moveToPose(standingAngles, snapSpeedMs);
  Serial.println("Mode 1 active: Holding standing position.");
}

// Mode 2: Walk Step 1
void mode2_WalkStep1() {
  isWalking = false;
  isClapping = false;
  isWaving = false;
  Serial.println("Mode 2: Moving to WALK STEP 1...");
  moveToPose(walkStep1, snapSpeedMs);
  Serial.println("Mode 2 active: Holding Walk Step 1.");
}

// Mode 3: Walk Step 2
void mode3_WalkStep2() {
  isWalking = false;
  isClapping = false;
  isWaving = false;
  Serial.println("Mode 3: Moving to WALK STEP 2...");
  moveToPose(walkStep2, snapSpeedMs);
  Serial.println("Mode 3 active: Holding Walk Step 2.");
}

// Mode 4: Walk for 5 seconds, then return to Standing
void mode4_StartWalkLoop() {
  isClapping = false;
  isWaving = false;
  if (!isEnergized) {
    mode1_Stand();
    delay(300);
  }
  isWalking = true;
  walkPhase = 0;
  walkStartTime = millis();
  Serial.print("Mode 4: Walking for 5 seconds at ");
  Serial.print(walkSpeedMs);
  Serial.println(" ms/step...");
}

// Mode 5: Stand firmly first, counterbalance ankles, bring arms maximally close, and clap
void mode5_StartClap() {
  isWalking = false;
  isWaving = false;

  mode1_Stand();
  delay(400);

  Serial.println("Mode 5: Counterbalancing ankles and bringing arms maximally close...");
  if (!moveArmsWhileStanding(clapCenter, 450)) return;
  delay(250);

  isClapping = true;
  clapStep = 0;
  clapsCompleted = 0;
  Serial.print("Mode 5: Clapping ");
  Serial.print(CLAP_COUNT);
  Serial.print(" times at ");
  Serial.print(clapSpeedMs);
  Serial.println(" ms/motion...");
}

// Mode 6: Stand firmly, counterbalance ankles, raise right arm (5, 6, 7), wave 4 times, then return to Stand
void mode6_StartWave() {
  isWalking = false;
  isClapping = false;

  mode1_Stand();
  delay(400);

  Serial.println("Mode 6: Counterbalancing ankles and raising arm to wave...");
  if (!moveArmsWhileStanding(waveLeftSwing, 450)) return;

  isWaving = true;
  waveStep = 1;
  wavesCompleted = 0;
  Serial.print("Mode 6: Waving ");
  Serial.print(WAVE_COUNT);
  Serial.println(" times...");
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  pwm.begin();
  pwm.setOscillatorFrequency(27000000);
  pwm.setPWMFreq(50);
  delay(10);

  turnOffAll(); // Start safe with motors off

  Serial.println("\n=== 16-DOF Mode Controller ===");
  Serial.println("  1              : Mode 1 (Standing Position)");
  Serial.println("  2              : Mode 2 (Walk Step 1)");
  Serial.println("  3              : Mode 3 (Walk Step 2)");
  Serial.println("  4 or walk      : Mode 4 (Walk for 5s, then Stand)");
  Serial.println("  5 or clap      : Mode 5 (Counterbalanced Stand & Clap 5 times)");
  Serial.println("  6 or wave      : Mode 6 (Counterbalanced Stand & Wave 4 times)");
  Serial.println("  snap <ms>      : Set Mode 1/2/3 speed (default 300, range 100-1500)");
  Serial.println("  speed <ms>     : Set Mode 4 walk speed (default 400, range 150-2000)");
  Serial.println("  clapspeed <ms> : Set Mode 5 clap speed (default 200, range 100-1000)");
  Serial.println("  0 or off       : Turn OFF all motors");
}

void loop() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() == 0) return;

    if (cmd == "1") {
      mode1_Stand();
    } else if (cmd == "2") {
      mode2_WalkStep1();
    } else if (cmd == "3") {
      mode3_WalkStep2();
    } else if (cmd == "4" || cmd.equalsIgnoreCase("walk")) {
      mode4_StartWalkLoop();
    } else if (cmd == "5" || cmd.equalsIgnoreCase("clap")) {
      mode5_StartClap();
    } else if (cmd == "6" || cmd.equalsIgnoreCase("wave")) {
      mode6_StartWave();
    } else if (cmd.startsWith("snap ") || cmd.startsWith("SNAP ")) {
      snapSpeedMs = constrain(cmd.substring(5).toInt(), 100, 1500);
      Serial.print("Mode 1/2/3 snap speed set to ");
      Serial.print(snapSpeedMs);
      Serial.println(" ms.");
    } else if (cmd.startsWith("speed ") || cmd.startsWith("SPEED ")) {
      walkSpeedMs = constrain(cmd.substring(6).toInt(), 150, 2000);
      Serial.print("Walk speed set to ");
      Serial.print(walkSpeedMs);
      Serial.println(" ms/step.");
    } else if (cmd.startsWith("clapspeed ") || cmd.startsWith("CLAPSPEED ")) {
      clapSpeedMs = constrain(cmd.substring(10).toInt(), 100, 1000);
      Serial.print("Clap speed set to ");
      Serial.print(clapSpeedMs);
      Serial.println(" ms/motion.");
    } else if (cmd == "0" || cmd.equalsIgnoreCase("off")) {
      turnOffAll();
    } else {
      Serial.println("Unknown command. Type '1'-'6', 'walk', 'clap', 'wave', 'snap <ms>', 'speed <ms>', 'clapspeed <ms>', or '0'/'off'.");
    }
  }

  // Timed walking routine (5 seconds, then smoothly return to Stand)
  if (isWalking) {
    if (millis() - walkStartTime >= WALK_DURATION_MS) {
      Serial.println("5 seconds complete -> returning to STANDING position.");
      mode1_Stand();
    } else {
      if (walkPhase == 0) {
        Serial.println("  -> Walk Step 1");
        if (moveToPose(walkStep1, walkSpeedMs)) {
          delay(stepPauseMs);
          walkPhase = 1;
        }
      } else {
        Serial.println("  -> Walk Step 2");
        if (moveToPose(walkStep2, walkSpeedMs)) {
          delay(stepPauseMs);
          walkPhase = 0;
        }
      }
    }
  }

  // Clapping routine (legs remain locked in counterbalanced stance; arms clap 5 times)
  if (isClapping) {
    if (clapsCompleted >= CLAP_COUNT) {
      Serial.println("Clapping complete -> returning to STANDING position.");
      mode1_Stand();
    } else {
      if (clapStep == 0) {
        if (moveArmsWhileStanding(clapOpen, clapSpeedMs)) {
          clapStep = 1;
        }
      } else {
        if (moveArmsWhileStanding(clapCenter, clapSpeedMs)) {
          delay(60);
          clapsCompleted++;
          Serial.print("  -> Clap ");
          Serial.println(clapsCompleted);
          clapStep = 0;
        }
      }
    }
  }

  // Waving routine (legs remain locked in counterbalanced stance; right arm waves 4 times)
  if (isWaving) {
    if (wavesCompleted >= WAVE_COUNT) {
      Serial.println("Waving complete -> returning to STANDING position.");
      mode1_Stand();
    } else {
      if (waveStep == 0) {
        if (moveArmsWhileStanding(waveLeftSwing, waveSpeedMs)) {
          waveStep = 1;
        }
      } else {
        if (moveArmsWhileStanding(waveRightSwing, waveSpeedMs)) {
          wavesCompleted++;
          Serial.print("  -> Wave ");
          Serial.println(wavesCompleted);
          waveStep = 0;
        }
      }
    }
  }
}