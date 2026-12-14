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

// =========================================================================
// MODE 1: CALIBRATED STANDING POSITION
// =========================================================================
// Index:  0     1     2     3     4     5     6     7   |  8     9    10    11    12    13    14    15
// Joint: LFoot LAnk LKnee LHipP LHipR LShP  LShR  LElb  | RFoot RAnk RKnee RHipP RHipR RShP  RShR  RElb
const int standingAngles[16] = {
           75, 120, 85, 65, 75, 0, 60, 75, 75, 30, 70, 75, 95, 180, 90, 90
};

// =========================================================================
// MODE 2: LUNGE 1
// =========================================================================
const int lunge1[16] = {
           75, 95, 95, 65, 120, 0, 60, 75, 75, 20, 70, 75, 100, 180, 90, 90
};

// =========================================================================
// MODE 3: LUNGE 2
// =========================================================================
const int lunge2[16] = {
           75, 135, 90, 71, 70, 0, 60, 75, 75, 50, 55, 80, 65, 180, 90, 90
};

float currentAngles[16];
bool isEnergized = false;
bool isWalking = false;
int walkPhase = 0; // 0 = Lunge 1, 1 = Lunge 2
unsigned long walkStartTime = 0;

void writeServoRaw(uint8_t ch, float angle) {
  int clamped = constrain((int)round(angle), 0, 180);
  int pulseUs = map(clamped, 0, 180, SERVO_MIN_US, SERVO_MAX_US);
  pwm.writeMicroseconds(ch, pulseUs);
  currentAngles[ch] = clamped;
}

// Turn off PWM signal to all 16 servos
void turnOffAll() {
  isWalking = false;
  for (int i = 0; i < 16; i++) {
    pwm.setPWM(i, 0, 0);
  }
  isEnergized = false;
  Serial.println("Motors OFF (all servos relaxed).");
}

// Smoothly move ALL 16 servos at the same time with gentle ease-in-out
// Returns false if interrupted by a new Serial command
bool moveToPose(const int target[16], int durationMs) {
  if (!isEnergized) {
    // First wake-up from OFF: stagger slightly to avoid a power brownout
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

  const int stepDelayMs = 20; // 50 Hz update rate
  int numSteps = max(1, durationMs / stepDelayMs);

  for (int s = 1; s <= numSteps; s++) {
    if (isWalking && Serial.available() > 0) {
      return false;
    }

    float p = (float)s / (float)numSteps;
    // Cosine ease-in-out: quick in the middle, cushioned at start and stop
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
  isWalking = false;
  Serial.println("Mode 1: Moving to STANDING position...");
  moveToPose(standingAngles, snapSpeedMs);
  Serial.println("Mode 1 active: Holding standing position.");
}

// Mode 2: Lunge 1
void mode2_Lunge1() {
  isWalking = false;
  Serial.println("Mode 2: Moving to LUNGE 1...");
  moveToPose(lunge1, snapSpeedMs);
  Serial.println("Mode 2 active: Holding Lunge 1.");
}

// Mode 3: Lunge 2
void mode3_Lunge2() {
  isWalking = false;
  Serial.println("Mode 3: Moving to LUNGE 2...");
  moveToPose(lunge2, snapSpeedMs);
  Serial.println("Mode 3 active: Holding Lunge 2.");
}

// Mode 4: Walk for 5 seconds, then return to Standing
void mode4_StartWalkLoop() {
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

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  pwm.begin();
  pwm.setOscillatorFrequency(27000000);
  pwm.setPWMFreq(50);
  delay(10);

  turnOffAll(); // Start safe with motors off

  Serial.println("\n=== 17-DOF Mode Controller ===");
  Serial.println("  1           : Mode 1 (Standing Position)");
  Serial.println("  2           : Mode 2 (Lunge 1)");
  Serial.println("  3           : Mode 3 (Lunge 2)");
  Serial.println("  4 or walk   : Mode 4 (Walk for 5s, then Stand)");
  Serial.println("  snap <ms>   : Set Mode 1/2/3 speed (default 300, range 100-1500)");
  Serial.println("  speed <ms>  : Set Mode 4 walk speed (default 400, range 150-2000)");
  Serial.println("  0 or off    : Turn OFF all motors");
}

void loop() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() == 0) return;

    if (cmd == "1") {
      mode1_Stand();
    } else if (cmd == "2") {
      mode2_Lunge1();
    } else if (cmd == "3") {
      mode3_Lunge2();
    } else if (cmd == "4" || cmd.equalsIgnoreCase("walk")) {
      mode4_StartWalkLoop();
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
    } else if (cmd == "0" || cmd.equalsIgnoreCase("off")) {
      turnOffAll();
    } else {
      Serial.println("Unknown command. Type '1', '2', '3', '4'/'walk', 'snap <ms>', 'speed <ms>', or '0'/'off'.");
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
        if (moveToPose(lunge1, walkSpeedMs)) {
          delay(stepPauseMs);
          walkPhase = 1;
        }
      } else {
        Serial.println("  -> Walk Step 2");
        if (moveToPose(lunge2, walkSpeedMs)) {
          delay(stepPauseMs);
          walkPhase = 0;
        }
      }
    }
  }
}