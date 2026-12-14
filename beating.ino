#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <math.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

const int SERVO_MIN_US = 600;
const int SERVO_MAX_US = 2400;

// Transition speed for Mode 1 Standing (adjustable live with 'snap <ms>')
int snapSpeedMs = 300;

// Mode 2 Lupang Hinirang leader (adjustable live with 'leadspeed <ms>')
int leadSpeedMs = 500;                         // time per conducting beat
const int LEAD_MEASURES = 2;                   // number of 4-beat measures conducted
const unsigned long HEART_HOLD_MS = 2500;      // hold time with hand over chest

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

// Counterbalanced leg stance used while conducting and saluting (ankles [1]=112, [9]=38)
const int balancedStance[16] = {
           75, 112, 85, 65, 75, 0, 60, 75, 75, 38, 70, 75, 95, 180, 90, 90
};

// =========================================================================
// MODE 2: LUPANG HINIRANG LEADER (Arms only - legs stay locked in counterbalanced stance)
// =========================================================================
// Beat 1: hand drops down in front of the waist
const int conductDown[16] = {
           75, 112, 85, 65, 75,  60, 35, 30,   75, 38, 70, 75, 95,  180, 90, 90
};

// Beat 2: hand sweeps across the body toward the left
const int conductLeft[16] = {
           75, 112, 85, 65, 75,  85, 8, 35,    75, 38, 70, 75, 95,  180, 90, 90
};

// Beat 3: hand sweeps out to the right
const int conductRight[16] = {
           75, 112, 85, 65, 75,  95, 75, 45,   75, 38, 70, 75, 95,  180, 90, 90
};

// Beat 4: hand rebounds up to chest height (also the "ready" pose before beat 1)
const int conductUp[16] = {
           75, 112, 85, 65, 75,  125, 40, 55,  75, 38, 70, 75, 95,  180, 90, 90
};

// Finish: right palm over the left chest (anthem salute)
const int anthemHeart[16] = {
           75, 112, 85, 65, 75,  105, 5, 5,    75, 38, 70, 75, 95,  180, 90, 90
};

float currentAngles[16];
bool isEnergized = false;
bool isLeading = false;

int leadStep = 0;
int leadBeat = 0;
int leadMeasuresDone = 0;
unsigned long leadHoldStart = 0;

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
  isLeading = false;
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
    if (isLeading && Serial.available() > 0) {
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
    if (isLeading && Serial.available() > 0) {
      return false;
    }

    float p = (float)s / (float)numSteps;
    float eased = 0.5f * (1.0f - cosf(p * PI));

    // Keep all 10 leg servos locked in standing balance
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
  isLeading = false;
  Serial.println("Mode 1: Moving to STANDING position...");
  moveToPose(standingAngles, snapSpeedMs);
  Serial.println("Mode 1 active: Holding standing position.");
}

// Mode 2: Lupang Hinirang leader (arms only) - conduct 4-beat pattern, hand over chest, return to Stand
void mode2_StartAnthem() {
  mode1_Stand();
  delay(400);

  isLeading = true;
  leadStep = 0;
  leadBeat = 0;
  leadMeasuresDone = 0;
  leadHoldStart = 0;
  Serial.print("Mode 2: Lupang Hinirang leader (");
  Serial.print(LEAD_MEASURES);
  Serial.print(" measures at ");
  Serial.print(leadSpeedMs);
  Serial.println(" ms/beat, legs locked)...");
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  pwm.begin();
  pwm.setOscillatorFrequency(27000000);
  pwm.setPWMFreq(50);
  delay(10);

  turnOffAll(); // Start safe with motors off

  Serial.println("\n=== 16-DOF Stand & Anthem Controller ===");
  Serial.println("  1 or stand     : Mode 1 (Standing Position)");
  Serial.println("  2 or anthem    : Mode 2 (Lupang Hinirang Leader, Arms Only)");
  Serial.println("  snap <ms>      : Set Stand transition speed (default 300, range 100-1500)");
  Serial.println("  leadspeed <ms> : Set Anthem beat speed (default 500, range 250-1500)");
  Serial.println("  0 or off       : Turn OFF all motors");
}

void loop() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() == 0) return;

    if (cmd == "1" || cmd.equalsIgnoreCase("stand")) {
      mode1_Stand();
    } else if (cmd == "2" || cmd.equalsIgnoreCase("anthem") || cmd.equalsIgnoreCase("leader")) {
      mode2_StartAnthem();
    } else if (cmd.startsWith("snap ") || cmd.startsWith("SNAP ")) {
      snapSpeedMs = constrain(cmd.substring(5).toInt(), 100, 1500);
      Serial.print("Stand transition speed set to ");
      Serial.print(snapSpeedMs);
      Serial.println(" ms.");
    } else if (cmd.startsWith("leadspeed ") || cmd.startsWith("LEADSPEED ")) {
      leadSpeedMs = constrain(cmd.substring(10).toInt(), 250, 1500);
      Serial.print("Leader beat speed set to ");
      Serial.print(leadSpeedMs);
      Serial.println(" ms/beat.");
    } else if (cmd == "0" || cmd.equalsIgnoreCase("off")) {
      turnOffAll();
    } else {
      Serial.println("Unknown command. Type '1' ('stand'), '2' ('anthem'), 'snap <ms>', 'leadspeed <ms>', or '0' ('off').");
    }
  }

  // Lupang Hinirang leader routine (legs locked; right arm conducts, then hand over chest)
  if (isLeading) {
    if (leadStep == 0) {
      // Ready: right hand raised to the start of the pattern
      Serial.println("  -> Ready");
      if (moveArmsWhileStanding(conductUp, 450)) {
        delay(150);
        leadStep = 1;
      }
    } else if (leadStep == 1) {
      // Conduct the 4-beat pattern: down, left, right, up
      if (leadMeasuresDone >= LEAD_MEASURES) {
        leadStep = 2;
      } else {
        bool ok = false;
        switch (leadBeat) {
          case 0:
            Serial.println("  -> Beat 1 (down)");
            ok = moveArmsWhileStanding(conductDown, leadSpeedMs);
            break;
          case 1:
            Serial.println("  -> Beat 2 (left)");
            ok = moveArmsWhileStanding(conductLeft, leadSpeedMs);
            break;
          case 2:
            Serial.println("  -> Beat 3 (right)");
            ok = moveArmsWhileStanding(conductRight, leadSpeedMs);
            break;
          case 3:
            Serial.println("  -> Beat 4 (up)");
            ok = moveArmsWhileStanding(conductUp, leadSpeedMs);
            break;
        }

        if (ok) {
          leadBeat++;
          if (leadBeat > 3) {
            leadBeat = 0;
            leadMeasuresDone++;
            Serial.print("  -> Measure ");
            Serial.print(leadMeasuresDone);
            Serial.println(" complete.");
          }
        }
      }
    } else if (leadStep == 2) {
      // Right palm over the left chest
      Serial.println("  -> Right hand over left chest");
      if (moveArmsWhileStanding(anthemHeart, 600)) {
        leadHoldStart = millis();
        leadStep = 3;
      }
    } else if (millis() - leadHoldStart >= HEART_HOLD_MS) {
      Serial.println("Leader routine complete -> returning to STANDING position.");
      mode1_Stand();
    }
  }
}