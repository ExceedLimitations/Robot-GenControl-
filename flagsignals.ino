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

// Speed and cycle count for Mode 7 folk dance (hand/arm movements only)
int danceSpeedMs = 550;
const int DANCE_CYCLES = 2;

// =========================================================================
// JOINT MAPPING REFERENCE
// =========================================================================
// Index:  0     1     2     3     4     5     6     7   |  8     9    10    11    12    13    14    15
// Joint: RFoot RAnk RKnee RHipP RHipR RShP  RShR  RElb  | LFoot LAnk LKnee LHipP LHipR LShP  LShR  LElb

// Movement 8: Right arm (5, 6, 7) does A -> D then drops to side;
//             Left arm (13, 14, 15) then does E -> G and returns to side.
const int R_SEM_CH_1 = 5;
const int R_SEM_CH_2 = 6;
const int R_SEM_CH_3 = 7;

const int L_SEM_CH_1 = 13;
const int L_SEM_CH_2 = 14;
const int L_SEM_CH_3 = 15;

struct ArmSemaphorePose {
  const char* label;
  int ch1;
  int ch2;
  int ch3;
  int moveMs;
  int holdMs;
};

// Right arm: A -> B -> C -> D -> Side (matching standingAngles[5..7] = {0, 60, 75})
const int R_SEM_COUNT = 5;
const ArmSemaphorePose rightSemaphoreAD[R_SEM_COUNT] = {
  { "A (Right)",      35, 85, 80, 320, 220 },
  { "B (Right)",      85, 95, 85, 300, 220 },
  { "C (Right)",     130, 85, 85, 300, 220 },
  { "D (Right)",     165, 60, 85, 300, 220 },
  { "Side (Right)",    0, 60, 75, 380, 180 }
};

// Left arm: E -> F -> G -> Side (matching standingAngles[13..15] = {180, 90, 90})
const int L_SEM_COUNT = 4;
const ArmSemaphorePose leftSemaphoreEG[L_SEM_COUNT] = {
  { "E (Left)",      130, 120, 95, 320, 220 },
  { "F (Left)",       85, 135, 95, 300, 220 },
  { "G (Left)",       40, 125, 95, 300, 220 },
  { "Side (Left)",   180,  90, 90, 380, 150 }
};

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
// MODE 5: CLAP POSES
// =========================================================================
const int clapCenter[16] = {
           75, 112, 85, 65, 75,  122, 5, 0,    75, 38, 70, 75, 95,  58, 145, 180
};

const int clapOpen[16] = {
           75, 112, 85, 65, 75,  122, 35, 65,  75, 38, 70, 75, 95,  58, 115, 115
};

// =========================================================================
// MODE 6: WAVE POSES
// =========================================================================
const int waveLeftSwing[16] = {
           75, 112, 85, 65, 75,  155, 25, 45,  75, 38, 70, 75, 95,  180, 90, 90
};

const int waveRightSwing[16] = {
           75, 112, 85, 65, 75,  155, 25, 115, 75, 38, 70, 75, 95,  180, 90, 90
};

// =========================================================================
// MODE 7: FOLK DANCE HAND/ARM POSES (Legs stay locked in standing stance)
// =========================================================================
// Pose 1: Lateral Position Right (both arms gracefully extended to the right side)
const int danceLateralRight[16] = {
           75, 115, 85, 65, 75,  85, 105, 55,  75, 35, 70, 75, 95,  95, 130, 145
};

// Pose 2: Lateral Position Left (both arms gracefully extended to the left side)
const int danceLateralLeft[16] = {
           75, 115, 85, 65, 75,  85, 20, 35,   75, 35, 70, 75, 95,  95, 45, 125
};

// Pose 3: Hayon-Hayon Right (Right forearm bent in front of waist, Left arm behind)
const int danceHayonRight[16] = {
           75, 115, 85, 65, 75,  55, 45, 15,   75, 35, 70, 75, 95,  175, 80, 115
};

// Pose 4: Hayon-Hayon Left (Left forearm bent in front of waist, Right arm behind)
const int danceHayonLeft[16] = {
           75, 115, 85, 65, 75,  5, 70, 65,    75, 35, 70, 75, 95,  125, 105, 165
};

// Pose 5: Salok / Fourth Position Right (Right arm curved overhead, Left arm in front)
const int danceSalokRight[16] = {
           75, 115, 85, 65, 75,  155, 45, 30,  75, 35, 70, 75, 95,  105, 115, 155
};

// Pose 6: Salok / Fourth Position Left (Left arm curved overhead, Right arm in front)
const int danceSalokLeft[16] = {
           75, 115, 85, 65, 75,  75, 35, 25,   75, 35, 70, 75, 95,  25, 105, 150
};

float currentAngles[16];
bool isEnergized = false;
bool isWalking = false;
bool isClapping = false;
bool isWaving = false;
bool isDancing = false;

int walkPhase = 0;
int clapStep = 0;
int waveStep = 0;
int danceStep = 0;

int clapsCompleted = 0;
int wavesCompleted = 0;
int danceCyclesCompleted = 0;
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

// Holds the subtle dance standing stance on Right Leg (0-4) and Left Leg (8-12)
void holdDanceLegs() {
  const int legChannels[10] = {0, 1, 2, 3, 4, 8, 9, 10, 11, 12};
  for (int i = 0; i < 10; i++) {
    int ch = legChannels[i];
    writeServoRaw(ch, danceLateralRight[ch]);
  }
}

// Turn off PWM signal to all 16 servos
void turnOffAll() {
  isWalking = false;
  isClapping = false;
  isWaving = false;
  isDancing = false;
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
    if ((isWalking || isClapping || isWaving || isDancing) && Serial.available() > 0) {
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
bool moveArmsWhileStanding(const int target[16], int durationMs, bool useDanceStance = false) {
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
    if ((isClapping || isWaving || isDancing) && Serial.available() > 0) {
      return false;
    }

    float p = (float)s / (float)numSteps;
    float eased = 0.5f * (1.0f - cosf(p * PI));

    // Keep all 10 leg servos locked in standing balance
    if (useDanceStance) {
      holdDanceLegs();
    } else {
      holdBalancedLegs();
    }

    for (int i = 0; i < 6; i++) {
      int ch = armChannels[i];
      writeServoRaw(ch, startArmAngles[i] + (targetArmClamped[i] - startArmAngles[i]) * eased);
    }
    delay(stepDelayMs);
  }
  return true;
}

// Smoothly moves ONLY one 3-servo arm group (chA, chB, chC); all other channels remain untouched
void moveSingleArmChannels(int chA, int chB, int chC, int targetA, int targetB, int targetC, int durationMs) {
  if (!isEnergized) {
    mode1_Stand();
    delay(300);
  }

  float startA = currentAngles[chA];
  float startB = currentAngles[chB];
  float startC = currentAngles[chC];

  int endA = constrain(targetA, 0, 180);
  int endB = constrain(targetB, 0, 180);
  int endC = constrain(targetC, 0, 180);

  const int stepDelayMs = 20;
  int numSteps = max(1, durationMs / stepDelayMs);

  for (int s = 1; s <= numSteps; s++) {
    float p = (float)s / (float)numSteps;
    float eased = 0.5f * (1.0f - cosf(p * PI));

    writeServoRaw(chA, startA + (endA - startA) * eased);
    writeServoRaw(chB, startB + (endB - startB) * eased);
    writeServoRaw(chC, startC + (endC - startC) * eased);
    delay(stepDelayMs);
  }
}

// Mode 1: Calibrated Standing Position
void mode1_Stand() {
  isWalking = false;
  isClapping = false;
  isWaving = false;
  isDancing = false;
  Serial.println("Mode 1: Moving to STANDING position...");
  moveToPose(standingAngles, snapSpeedMs);
  Serial.println("Mode 1 active: Holding standing position.");
}

// Mode 2: Walk Step 1
void mode2_WalkStep1() {
  isWalking = false;
  isClapping = false;
  isWaving = false;
  isDancing = false;
  Serial.println("Mode 2: Moving to WALK STEP 1...");
  moveToPose(walkStep1, snapSpeedMs);
  Serial.println("Mode 2 active: Holding Walk Step 1.");
}

// Mode 3: Walk Step 2
void mode3_WalkStep2() {
  isWalking = false;
  isClapping = false;
  isWaving = false;
  isDancing = false;
  Serial.println("Mode 3: Moving to WALK STEP 2...");
  moveToPose(walkStep2, snapSpeedMs);
  Serial.println("Mode 3 active: Holding Walk Step 2.");
}

// Mode 4: Walk for 5 seconds, then return to Standing
void mode4_StartWalkLoop() {
  isClapping = false;
  isWaving = false;
  isDancing = false;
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
  isDancing = false;

  mode1_Stand();
  delay(400);

  Serial.println("Mode 5: Counterbalancing ankles and bringing arms maximally close...");
  if (!moveArmsWhileStanding(clapCenter, 450, false)) return;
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
  isDancing = false;

  mode1_Stand();
  delay(400);

  Serial.println("Mode 6: Counterbalancing ankles and raising arm to wave...");
  if (!moveArmsWhileStanding(waveLeftSwing, 450, false)) return;

  isWaving = true;
  waveStep = 1;
  wavesCompleted = 0;
  Serial.print("Mode 6: Waving ");
  Serial.print(WAVE_COUNT);
  Serial.println(" times...");
}

// Mode 7: Folk Dance Hand/Arm Movements Only (Lateral -> Hayon-Hayon -> Salok)
void mode7_StartFolkDance() {
  isWalking = false;
  isClapping = false;
  isWaving = false;

  mode1_Stand();
  delay(400);

  isDancing = true;
  danceStep = 0;
  danceCyclesCompleted = 0;
  Serial.print("Mode 7: Starting Folk Dance hand movements (");
  Serial.print(DANCE_CYCLES);
  Serial.println(" cycles, legs locked in standing)...");
}

// Mode 8: A -> D on right arm then drop back to side, then E -> G on left arm and end at side
void mode8_SemaphoreDualArm() {
  isWalking = false;
  isClapping = false;
  isWaving = false;
  isDancing = false;

  Serial.println("Mode 8: Right arm A -> D then back to side...");
  for (int i = 0; i < R_SEM_COUNT; i++) {
    Serial.print("  -> Semaphore ");
    Serial.println(rightSemaphoreAD[i].label);
    moveSingleArmChannels(
      R_SEM_CH_1, R_SEM_CH_2, R_SEM_CH_3,
      rightSemaphoreAD[i].ch1, rightSemaphoreAD[i].ch2, rightSemaphoreAD[i].ch3,
      rightSemaphoreAD[i].moveMs
    );
    delay(rightSemaphoreAD[i].holdMs);
  }

  Serial.println("Mode 8: Left arm E -> G then back to side...");
  for (int i = 0; i < L_SEM_COUNT; i++) {
    Serial.print("  -> Semaphore ");
    Serial.println(leftSemaphoreEG[i].label);
    moveSingleArmChannels(
      L_SEM_CH_1, L_SEM_CH_2, L_SEM_CH_3,
      leftSemaphoreEG[i].ch1, leftSemaphoreEG[i].ch2, leftSemaphoreEG[i].ch3,
      leftSemaphoreEG[i].moveMs
    );
    delay(leftSemaphoreEG[i].holdMs);
  }

  Serial.println("Mode 8: Dual-arm semaphore sequence complete.");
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
  Serial.println("  1               : Mode 1 (Standing Position)");
  Serial.println("  2               : Mode 2 (Walk Step 1)");
  Serial.println("  3               : Mode 3 (Walk Step 2)");
  Serial.println("  4 or walk       : Mode 4 (Walk for 5s, then Stand)");
  Serial.println("  5 or clap       : Mode 5 (Counterbalanced Stand & Clap 5 times)");
  Serial.println("  6 or wave       : Mode 6 (Counterbalanced Stand & Wave 4 times)");
  Serial.println("  7 or dance      : Mode 7 (Folk Dance Hand Movements Only)");
  Serial.println("  8 or semaphore  : Mode 8 (Right A->D & Side, Left E->G & Side)");
  Serial.println("  snap <ms>       : Set Mode 1/2/3 speed (default 300, range 100-1500)");
  Serial.println("  speed <ms>      : Set Mode 4 walk speed (default 400, range 150-2000)");
  Serial.println("  clapspeed <ms>  : Set Mode 5 clap speed (default 200, range 100-1000)");
  Serial.println("  dancespeed <ms> : Set Mode 7 dance speed (default 550, range 250-1500)");
  Serial.println("  0 or off        : Turn OFF all motors");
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
    } else if (cmd == "7" || cmd.equalsIgnoreCase("dance")) {
      mode7_StartFolkDance();
    } else if (cmd == "8" || cmd.equalsIgnoreCase("semaphore")) {
      mode8_SemaphoreDualArm();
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
    } else if (cmd.startsWith("dancespeed ") || cmd.startsWith("DANCESPEED ")) {
      danceSpeedMs = constrain(cmd.substring(11).toInt(), 250, 1500);
      Serial.print("Dance speed set to ");
      Serial.print(danceSpeedMs);
      Serial.println(" ms/pose.");
    } else if (cmd == "0" || cmd.equalsIgnoreCase("off")) {
      turnOffAll();
    } else {
      Serial.println("Unknown command. Type '1'-'8', 'walk', 'clap', 'wave', 'dance', 'semaphore', 'snap <ms>', 'speed <ms>', 'clapspeed <ms>', 'dancespeed <ms>', or '0'/'off'.");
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
        if (moveArmsWhileStanding(clapOpen, clapSpeedMs, false)) {
          clapStep = 1;
        }
      } else {
        if (moveArmsWhileStanding(clapCenter, clapSpeedMs, false)) {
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
        if (moveArmsWhileStanding(waveLeftSwing, waveSpeedMs, false)) {
          waveStep = 1;
        }
      } else {
        if (moveArmsWhileStanding(waveRightSwing, waveSpeedMs, false)) {
          wavesCompleted++;
          Serial.print("  -> Wave ");
          Serial.println(wavesCompleted);
          waveStep = 0;
        }
      }
    }
  }

  // Folk Dance routine (6-pose traditional arm choreography while legs stay locked)
  if (isDancing) {
    if (danceCyclesCompleted >= DANCE_CYCLES) {
      Serial.println("Folk Dance complete -> returning to STANDING position.");
      mode1_Stand();
    } else {
      bool ok = false;
      switch (danceStep) {
        case 0:
          Serial.println("  -> Lateral Right");
          ok = moveArmsWhileStanding(danceLateralRight, danceSpeedMs, true);
          break;
        case 1:
          Serial.println("  -> Lateral Left");
          ok = moveArmsWhileStanding(danceLateralLeft, danceSpeedMs, true);
          break;
        case 2:
          Serial.println("  -> Hayon-Hayon Right");
          ok = moveArmsWhileStanding(danceHayonRight, danceSpeedMs, true);
          break;
        case 3:
          Serial.println("  -> Hayon-Hayon Left");
          ok = moveArmsWhileStanding(danceHayonLeft, danceSpeedMs, true);
          break;
        case 4:
          Serial.println("  -> Salok (Fourth Position) Right");
          ok = moveArmsWhileStanding(danceSalokRight, danceSpeedMs, true);
          break;
        case 5:
          Serial.println("  -> Salok (Fourth Position) Left");
          ok = moveArmsWhileStanding(danceSalokLeft, danceSpeedMs, true);
          break;
      }

      if (ok) {
        delay(120); // Brief graceful hold on each folk dance pose
        danceStep++;
        if (danceStep > 5) {
          danceStep = 0;
          danceCyclesCompleted++;
          Serial.print("  -> Dance cycle ");
          Serial.print(danceCyclesCompleted);
          Serial.println(" complete.");
        }
      }
    }
  }
}