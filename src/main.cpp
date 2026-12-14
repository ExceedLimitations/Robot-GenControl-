/*
  Robot Studio v1 — ESP32 Wi-Fi Motion Controller

  Derived from the supplied 16-channel PCA9685 calibration sketch.
  Hardware: ESP32, PCA9685 at I2C address 0x40, SDA=21, SCL=22.
  Open the browser UI at the IP printed on Serial (typically 192.168.4.1).

  IMPORTANT:
  - Set the Wi-Fi password in include/robot_secrets.h before building.
  - The source sketch controls 16 channels, not a verified 17th joint.
  - There is no feedback sensor; all angles are *commands*, not measured positions.
  - Verify physical channel mapping and joint-safe ranges before moving hardware.
  - Support the robot off the ground while testing.
  - Servo power must come from an adequately rated SEPARATE supply (common GND).
  - STOP cancels future motion steps but holds last commanded positions.
    RELAX removes PWM signals and may cause the robot to collapse.
*/

#include <Arduino.h>
#include <strings.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Adafruit_PWMServoDriver.h>
#include "interface.h"
#include "ir_remote.h"
#include "gestures.h"
#include "robot_secrets.h"

static_assert(sizeof(AP_PASSWORD) >= 9 && sizeof(AP_PASSWORD) <= 64,
              "Set an 8 to 63 character Wi-Fi password in include/robot_secrets.h");

static const char *AP_SSID = "Humanoid-Control";

static const uint8_t NUM_CHANNELS = 16;
static const uint8_t MAX_POSES = 14;      // Includes the protected Standing pose
static const uint8_t MAX_ROUTINES = 10;
static const uint8_t MAX_STEPS = 10;
static const uint16_t DEFAULT_TRANSITION_MS = 1200;
static const uint16_t MAX_TRANSITION_MS = 6000;
static const uint16_t MAX_HOLD_MS = 4000;
static const uint16_t SERVO_MIN_US = 600; // Copied from supplied calibration sketch
static const uint16_t SERVO_MAX_US = 2400;
static const uint8_t STORAGE_VERSION = 1;

// These are command limits only; 0..180 is NOT a verified mechanical-safe range.
// REPLACE them with tested per-channel mechanical limits before free-standing tests.
static const uint8_t JOINT_MIN[16] = {
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
static const uint8_t JOINT_MAX[16] = {
  180, 180, 180, 180, 180, 180, 180, 180,
  180, 180, 180, 180, 180, 180, 180, 180
};

// EXACT calibrated "standingAngles" from the attached robot-calibration.ino.
static const uint8_t STANDING_ANGLES[16] = {
  75, 120, 85, 65, 75, 0, 60, 75,
  75, 30, 70, 75, 95, 180, 90, 90
};

// The calibration sketch uses these working angles on boot and Standing on reset.
static const uint8_t HOME_ANGLES[NUM_CHANNELS] = {
  75, 120, 85, 58, 75, 0, 60, 75, 75, 30, 70, 85, 95, 180, 90, 90
};
static const uint16_t ALL_OUTPUTS = 0xffff;
uint16_t enabledOutputs = 0;
int selectedChannel = -1;
int movingChannel = -1;
bool calibrationWake = false;
uint8_t wakeTarget[NUM_CHANNELS];
uint16_t armInterval = 80;
bool serverStarted = false;

// Factory actions from robot_mode.ino, independent of the writable pose library.
// Walk alternates the same two poses that the lunge commands hold individually.
static const uint8_t LUNGE_POSES[2][NUM_CHANNELS] = {
  {75, 95, 95, 65, 120, 0, 60, 75, 75, 20, 70, 75, 100, 180, 90, 90},
  {75, 135, 90, 71, 70, 0, 60, 75, 75, 50, 55, 80, 65, 180, 90, 90}
};
static const uint32_t WALK_DURATION_MS = 5000;
static const uint16_t STEP_PAUSE_MS = 50;
// squat.ino defines each frame relative to the calibrated standing pose.
static const int8_t SQUAT_OFFSETS[NUM_CHANNELS] = {
  0, 0, 65, 0, 70, 110, -40, 0, 0, 10, -60, 0, -70, -100, 35, 0
};
static const uint8_t SQUAT_ONCE = 5;
static const uint8_t SQUAT_LOOP = 6;
bool squatReturning = false;
uint8_t activeMode = 0;
uint8_t walkPhase = 0;
uint32_t walkStarted = 0;
uint16_t walkSpeedMs = 400;
uint16_t snapSpeedMs = 300;

struct StoredPose {
  char name[24];
  uint8_t angles[NUM_CHANNELS];
};

struct RoutineStep {
  uint8_t poseId;
  uint16_t durationMs;
  uint16_t holdMs;
};

struct StoredRoutine {
  char name[24];
  uint8_t stepCount;
  RoutineStep steps[MAX_STEPS];
};

Adafruit_PWMServoDriver pwm(0x40);
WebServer server(80);
StoredPose poses[MAX_POSES];
StoredRoutine routines[MAX_ROUTINES];
uint8_t poseCount = 1;
uint8_t routineCount = 0;

// These are LAST COMMANDED angles; no sensor reads actual joint positions.
uint8_t currentCommand[NUM_CHANNELS];
uint8_t motionStart[NUM_CHANNELS];
uint8_t motionTarget[NUM_CHANNELS];

enum MotionPhase : uint8_t { IDLE = 0, MOVING = 1, HOLDING = 2 };
MotionPhase motionPhase = IDLE;
bool armed = false;
bool arming = false;
uint8_t armChannel = 0;
uint32_t armTick = 0;
uint32_t motionStarted = 0;
uint32_t lastMotionTick = 0;
uint32_t holdStarted = 0;
uint16_t movementDuration = 0;
uint16_t holdDuration = 0;
int activeRoutine = -1;
int activePose = -1;
uint8_t routineStepIndex = 0;

bool validName(String input, char nameOut[24]) {
  input.trim();
  if (input.length() < 1 || input.length() > 23) return false;
  for (size_t i = 0; i < input.length(); i++) {
    const char ch = input.charAt(i);
    if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
          (ch >= '0' && ch <= '9') || ch == ' ' || ch == '_' || ch == '-')) {
      return false;
    }
  }
  input.toCharArray(nameOut, 24);
  return true;
}

bool parseUInt(String input, unsigned long &output) {
  input.trim();
  if (input.length() == 0) return false;
  unsigned long number = 0;
  for (size_t i = 0; i < input.length(); i++) {
    char ch = input.charAt(i);
    if (ch < '0' || ch > '9') return false;
    number = number * 10UL + (unsigned long)(ch - '0');
    if (number > 65535UL) return false;
  }
  output = number;
  return true;
}

bool parseAngles(const String &text, uint8_t output[NUM_CHANNELS]) {
  int start = 0;
  for (uint8_t ch = 0; ch < NUM_CHANNELS; ++ch) {
    int comma = text.indexOf(',', start);
    // Exactly 16 numbers, no trailing comma and no extra 17th value.
    if (ch < NUM_CHANNELS - 1 && comma < 0) return false;
    if (ch == NUM_CHANNELS - 1 && comma >= 0) return false;
    const String segment = comma >= 0 ? text.substring(start, comma) : text.substring(start);
    unsigned long number = 0;
    if (!parseUInt(segment, number) || number > 180UL) return false;
    if (number < JOINT_MIN[ch] || number > JOINT_MAX[ch]) return false;
    output[ch] = (uint8_t)number;
    start = comma + 1;
  }
  return true;
}

bool parseSteps(const String &text, RoutineStep output[MAX_STEPS], uint8_t &count) {
  count = 0;
  if (text.length() > 220) return false;
  int start = 0;
  do {
    if (count >= MAX_STEPS) return false;
    int end = text.indexOf(';', start);
    String fragment = end >= 0 ? text.substring(start, end) : text.substring(start);
    const int first = fragment.indexOf(':');
    const int second = fragment.indexOf(':', first + 1);
    if (first < 0 || second < 0 || fragment.indexOf(':', second + 1) >= 0) return false;
    unsigned long poseId = 0, duration = 0, hold = 0;
    if (!parseUInt(fragment.substring(0, first), poseId) ||
        !parseUInt(fragment.substring(first + 1, second), duration) ||
        !parseUInt(fragment.substring(second + 1), hold)) return false;
    if (poseId >= poseCount || duration < 300 || duration > MAX_TRANSITION_MS ||
        hold > MAX_HOLD_MS) return false;
    output[count].poseId = (uint8_t)poseId;
    output[count].durationMs = (uint16_t)duration;
    output[count].holdMs = (uint16_t)hold;
    count++;
    if (end < 0) break;
    start = end + 1;
  } while (start <= (int)text.length());
  return count >= 1;
}

void setDefaultData() {
  memset(poses, 0, sizeof(poses));
  memset(routines, 0, sizeof(routines));
  strncpy(poses[0].name, "Standing", sizeof(poses[0].name) - 1);
  memcpy(poses[0].angles, STANDING_ANGLES, NUM_CHANNELS);
  for (uint8_t ch = 0; ch < NUM_CHANNELS; ++ch) {
    currentCommand[ch] = constrain(HOME_ANGLES[ch], JOINT_MIN[ch], JOINT_MAX[ch]);
  }
  poseCount = 1;
  routineCount = 0;
}

void loadStorage() {
  setDefaultData();
  Preferences preferences;
  if (!preferences.begin("motionlib", true)) return;
  if (preferences.getUChar("version", 0) != STORAGE_VERSION) {
    preferences.end();
    return;
  }
  uint8_t n = preferences.getUChar("pcount", 0);
  if (n >= 1 && n <= MAX_POSES &&
      preferences.getBytesLength("poses") == sizeof(poses)) {
    StoredPose loaded[MAX_POSES];
    if (preferences.getBytes("poses", loaded, sizeof(loaded)) == sizeof(loaded)) {
      bool good = true;
      for (uint8_t i = 1; i < n && good; ++i) {
        loaded[i].name[23] = '\0';
        char checked[24];
        if (!validName(String(loaded[i].name), checked)) { good = false; break; }
        for (uint8_t ch = 0; ch < NUM_CHANNELS; ch++) {
          if (loaded[i].angles[ch] > 180) { good = false; break; }
        }
      }
      if (good) {
        memcpy(poses, loaded, sizeof(poses));
        poseCount = n;
        strncpy(poses[0].name, "Standing", 24);
        memcpy(poses[0].angles, STANDING_ANGLES, NUM_CHANNELS);
      }
    }
  }
  n = preferences.getUChar("rcount", 0);
  if (n <= MAX_ROUTINES &&
      preferences.getBytesLength("routines") == sizeof(routines)) {
    StoredRoutine loaded[MAX_ROUTINES];
    if (preferences.getBytes("routines", loaded, sizeof(loaded)) == sizeof(loaded)) {
      bool good = true;
      for (uint8_t i = 0; i < n && good; ++i) {
        loaded[i].name[23] = '\0';
        char checked[24];
        if (!validName(String(loaded[i].name), checked) ||
            loaded[i].stepCount == 0 || loaded[i].stepCount > MAX_STEPS) {
          good = false; break;
        }
        for (uint8_t j = 0; j < loaded[i].stepCount; ++j) {
          const RoutineStep &step = loaded[i].steps[j];
          if (step.poseId >= poseCount || step.durationMs < 300 ||
              step.durationMs > MAX_TRANSITION_MS || step.holdMs > MAX_HOLD_MS) {
            good = false; break;
          }
        }
      }
      if (good) { memcpy(routines, loaded, sizeof(routines)); routineCount = n; }
    }
  }
  preferences.end();
}

bool storePoses() {
  Preferences preferences;
  if (!preferences.begin("motionlib", false)) return false;
  bool ok = preferences.putBytes("poses", poses, sizeof(poses)) == sizeof(poses);
  ok = preferences.putUChar("pcount", poseCount) == 1 && ok;
  ok = preferences.putUChar("version", STORAGE_VERSION) == 1 && ok;
  preferences.end();
  return ok;
}

bool storeRoutines() {
  Preferences preferences;
  if (!preferences.begin("motionlib", false)) return false;
  bool ok = preferences.putBytes("routines", routines, sizeof(routines)) == sizeof(routines);
  ok = preferences.putUChar("rcount", routineCount) == 1 && ok;
  ok = preferences.putUChar("version", STORAGE_VERSION) == 1 && ok;
  preferences.end();
  return ok;
}

void writeServoAngle(uint8_t ch, uint8_t angle) {
  angle = constrain((int)angle, (int)JOINT_MIN[ch], (int)JOINT_MAX[ch]);
  const uint16_t pulse = (uint16_t)map(angle, 0, 180, SERVO_MIN_US, SERVO_MAX_US);
  pwm.writeMicroseconds(ch, pulse);
  currentCommand[ch] = angle;
  enabledOutputs |= uint16_t(1U << ch);
  armed = enabledOutputs == ALL_OUTPUTS;
}

void cancelMotion() {
  activeMode = 0;
  motionPhase = IDLE;
  movingChannel = -1;
  activeRoutine = -1;
  activePose = -1;
  routineStepIndex = 0;
}

void relaxAll() {
  cancelMotion();
  arming = false;
  calibrationWake = false;
  selectedChannel = -1;
  enabledOutputs = 0;
  armed = false;
  for (uint8_t i = 0; i < NUM_CHANNELS; i++) {
    pwm.setPWM(i, 0, 4096); // PCA9685 explicit FULL_OFF, NOT a power cutoff
  }
}

void startFrame(const uint8_t target[NUM_CHANNELS], uint16_t duration, uint16_t hold);

void stopMotion() {
  if (arming) relaxAll();
  else cancelMotion();
}

void startArming(const uint8_t *calibrationTarget = nullptr) {
  if (armed || arming) return;
  cancelMotion();
  armChannel = 0;
  arming = true;
  calibrationWake = calibrationTarget != nullptr;
  if (calibrationWake) memcpy(wakeTarget, calibrationTarget, NUM_CHANNELS);
  armInterval = calibrationWake ? 60 : 80;
  armTick = millis() - armInterval; // allow the first output on next loop iteration
}

void updateArming() {
  if (!arming || (uint32_t)(millis() - armTick) < armInterval) return;
  const bool alreadyOn = enabledOutputs & (1U << armChannel);
  writeServoAngle(armChannel, calibrationWake && !alreadyOn ?
                  wakeTarget[armChannel] : currentCommand[armChannel]);
  armTick = millis();
  armChannel++;
  if (armChannel >= NUM_CHANNELS) {
    arming = false;
    if (calibrationWake && memcmp(currentCommand, wakeTarget, NUM_CHANNELS) != 0) {
      startFrame(wakeTarget, 1000, 0);
    }
    calibrationWake = false;
  }
}

void startFrame(const uint8_t target[NUM_CHANNELS], uint16_t duration, uint16_t hold) {
  for (uint8_t ch = 0; ch < NUM_CHANNELS; ch++) {
    motionStart[ch] = currentCommand[ch];
    motionTarget[ch] = constrain((int)target[ch], (int)JOINT_MIN[ch], (int)JOINT_MAX[ch]);
  }
  movementDuration = duration;
  holdDuration = hold;
  motionStarted = millis();
  lastMotionTick = motionStarted - 20;
  motionPhase = MOVING;
}

void startRoutineStep() {
  const StoredRoutine &routine = routines[activeRoutine];
  const RoutineStep &step = routine.steps[routineStepIndex];
  startFrame(poses[step.poseId].angles, step.durationMs, step.holdMs);
}

bool startPose(uint8_t id) {
  if (!armed || arming || id >= poseCount) return false;
  cancelMotion();
  activePose = id;
  startFrame(poses[id].angles, DEFAULT_TRANSITION_MS, 0);
  return true;
}

bool startRoutine(uint8_t id) {
  if (!armed || arming || id >= routineCount) return false;
  cancelMotion();
  activeRoutine = id;
  routineStepIndex = 0;
  startRoutineStep();
  return true;
}

void startGestureFrame(const gestures::Frame &frame);

bool startSavedMovement(RemoteAction action, unsigned id) {
  if (action == RemoteAction::Pose && id < poseCount) return startPose(id);
  if (action == RemoteAction::Routine && id < routineCount) return startRoutine(id);
  if (action == RemoteAction::Gesture && armed && !arming) {
    const auto *gesture = gestures::find(id);
    if (!gesture) return false;
    cancelMotion();
    activeMode = gesture->mode;
    startGestureFrame(gesture->frames[0]);
    return true;
  }
  return false;
}

// Hash logical fields only. Padding in a persisted RoutineStep is unspecified.
static void hashBytes(uint32_t &hash, const void *data, size_t length) {
  const uint8_t *bytes = static_cast<const uint8_t *>(data);
  for (size_t i = 0; i < length; ++i) hash = (hash ^ bytes[i]) * 16777619u;
}

static void hashPose(uint32_t &hash, const StoredPose &pose) {
  hashBytes(hash, pose.name, strlen(pose.name) + 1);
  hashBytes(hash, pose.angles, NUM_CHANNELS);
}

bool movementSignature(RemoteAction action, unsigned id, uint32_t &signature) {
  signature = 2166136261u;
  if (action == RemoteAction::Pose && id < poseCount) {
    hashPose(signature, poses[id]);
    return true;
  }
  if (action == RemoteAction::Gesture) {
    const auto *gesture = gestures::find(id);
    if (!gesture) return false;
    hashBytes(signature, gesture->name, strlen(gesture->name) + 1);
    for (unsigned i = 0; i < gesture->count; ++i) {
      const auto &frame = gesture->frames[i];
      hashBytes(signature, &frame.moveMs, sizeof(frame.moveMs));
      hashBytes(signature, &frame.holdMs, sizeof(frame.holdMs));
      hashBytes(signature, &frame.target, sizeof(frame.target));
      hashBytes(signature, frame.target == gestures::Standing ? STANDING_ANGLES : frame.angles, NUM_CHANNELS);
    }
    return true;
  }
  if (action != RemoteAction::Routine || id >= routineCount) return false;
  const StoredRoutine &routine = routines[id];
  hashBytes(signature, routine.name, strlen(routine.name) + 1);
  for (unsigned i = 0; i < routine.stepCount; ++i) {
    const RoutineStep &step = routine.steps[i];
    if (step.poseId >= poseCount) return false;
    hashBytes(signature, &step.poseId, sizeof(step.poseId));
    hashBytes(signature, &step.durationMs, sizeof(step.durationMs));
    hashBytes(signature, &step.holdMs, sizeof(step.holdMs));
    hashPose(signature, poses[step.poseId]);
  }
  return true;
}

void startSquatFrame(bool returning) {
  squatReturning = returning;
  uint8_t target[NUM_CHANNELS];
  for (uint8_t ch = 0; ch < NUM_CHANNELS; ++ch) {
    const int offset = returning ? 0 : SQUAT_OFFSETS[ch];
    target[ch] = constrain(STANDING_ANGLES[ch] + offset, 0, 180);
  }
  startFrame(target, 1000, 300);
}

void startGestureFrame(const gestures::Frame &frame) {
  const uint8_t *target = frame.angles;
  uint8_t partial[NUM_CHANNELS];
  if (frame.target == gestures::Standing) {
    target = STANDING_ANGLES;
  } else if (frame.target == gestures::RightArm || frame.target == gestures::LeftArm) {
    memcpy(partial, currentCommand, NUM_CHANNELS);
    memcpy(partial + (frame.target == gestures::RightArm ? 5 : 13), frame.angles, 3);
    target = partial;
  }
  startFrame(target, frame.moveMs, frame.holdMs);
}

void frameComplete() {
  if (const auto *gesture = gestures::find(activeMode)) {
    if (++routineStepIndex < gesture->count) startGestureFrame(gesture->frames[routineStepIndex]);
    else cancelMotion();
    return;
  }
  if (activeMode == SQUAT_ONCE || activeMode == SQUAT_LOOP) {
    if (squatReturning && activeMode == SQUAT_ONCE) cancelMotion();
    else startSquatFrame(!squatReturning);
    return;
  }
  if (activeMode == 4) {
    // Like the sketch, finish the current step and pause before checking the deadline.
    if (uint32_t(millis() - walkStarted) >= WALK_DURATION_MS) {
      activeMode = 1;
      startFrame(STANDING_ANGLES, snapSpeedMs, 0);
    } else {
      walkPhase ^= 1;
      startFrame(LUNGE_POSES[walkPhase], walkSpeedMs, STEP_PAUSE_MS);
    }
    return;
  }
  if (activeRoutine >= 0) {
    routineStepIndex++;
    if (routineStepIndex < routines[activeRoutine].stepCount) {
      startRoutineStep();
      return;
    }
  }
  cancelMotion();
}

// Nonblocking: HTTP events (especially STOP) are processed between 50 Hz ticks.
void updateMotion() {
  if (motionPhase == IDLE) return;
  uint32_t now = millis();
  if (motionPhase == MOVING) {
    const uint32_t elapsed = now - motionStarted;
    if ((uint32_t)(now - lastMotionTick) < 20 && elapsed < movementDuration) return;
    lastMotionTick = now;
    float fraction = elapsed >= movementDuration ? 1.0f :
                           (float)elapsed / (float)movementDuration;
    if (activeMode) fraction = 0.5f * (1.0f - cosf(fraction * PI));
    for (uint8_t ch = 0; ch < NUM_CHANNELS; ch++) {
      if (movingChannel >= 0 && ch != movingChannel) continue;
      const float commanded = (float)motionStart[ch] +
                              ((float)motionTarget[ch] - (float)motionStart[ch]) * fraction;
      const uint8_t angle = (uint8_t)roundf(commanded);
      writeServoAngle(ch, angle);
    }
    if (elapsed >= movementDuration) {
      if (holdDuration) {
        motionPhase = HOLDING;
        holdStarted = now;
      } else {
        frameComplete();
      }
    }
  } else if (motionPhase == HOLDING &&
             (uint32_t)(now - holdStarted) >= holdDuration) {
    frameComplete();
  }
}

void sendError(int code, const char *message) {
  server.send(code, "application/json", String("{\"ok\":false,\"error\":\"") + message + "\"}");
}

void sendOk() { server.send(200, "application/json", "{\"ok\":true}"); }

void routeStatus() {
  const char *state;
  if (arming) state = "Enabling";
  else if (movingChannel >= 0) state = "Calibrating";
  else if (!armed) state = enabledOutputs ? "Partial outputs" : "Outputs off";
  else if (const auto *gesture = gestures::find(activeMode)) state = gesture->name;
  else if (activeMode == SQUAT_ONCE) state = "Squat once";
  else if (activeMode == SQUAT_LOOP) state = "Squat loop";
  else if (activeMode == 4) state = "Walking";
  else if (activeMode == 1) state = "Moving to standing";
  else if (activeMode == 2) state = "Moving to Lunge 1";
  else if (activeMode == 3) state = "Moving to Lunge 2";
  else if (motionPhase == MOVING) state = "Moving";
  else if (motionPhase == HOLDING) state = "Holding";
  else state = "Ready";
  String json = String("{\"ok\":true,\"armed\":") + (armed ? "true" : "false") +
                ",\"arming\":" + (arming ? "true" : "false") +
                ",\"state\":\"" + state + "\",\"playing\":" +
                (motionPhase != IDLE ? "true" : "false") +
                ",\"mode\":" + String(activeMode) +
                ",\"poseCount\":" + String(poseCount) +
                ",\"routineCount\":" + String(routineCount) +
                ",\"step\":" + String(routineStepIndex) + "}";
  server.send(200, "application/json", json);
}

void routeConfig() {
  String json;
  json.reserve(180);
  json = "{\"min\":[";
  for (uint8_t ch = 0; ch < NUM_CHANNELS; ++ch) {
    if (ch) json += ',';
    json += String(JOINT_MIN[ch]);
  }
  json += "],\"max\":[";
  for (uint8_t ch = 0; ch < NUM_CHANNELS; ++ch) {
    if (ch) json += ',';
    json += String(JOINT_MAX[ch]);
  }
  json += "]}";
  server.send(200, "application/json", json);
}

void routePoses() {
  String json;
  json.reserve(3600);
  json = "{\"poses\":[";
  for (uint8_t i = 0; i < poseCount; i++) {
    if (i) json += ',';
    json += "{\"id\":" + String(i) + ",\"name\":\"" + poses[i].name + "\",\"angles\":[";
    for (uint8_t j = 0; j < NUM_CHANNELS; j++) {
      if (j) json += ',';
      json += String(poses[i].angles[j]);
    }
    json += "]}";
  }
  json += "]}";
  server.send(200, "application/json", json);
}

void routeRoutines() {
  String json;
  json.reserve(5500);
  json = "{\"routines\":[";
  for (uint8_t i = 0; i < routineCount; i++) {
    if (i) json += ',';
    json += "{\"id\":" + String(i) + ",\"name\":\"" + routines[i].name + "\",\"steps\":[";
    for (uint8_t j = 0; j < routines[i].stepCount; j++) {
      const RoutineStep &s = routines[i].steps[j];
      if (j) json += ',';
      json += "{\"pose\":" + String(s.poseId) + ",\"duration\":" +
              String(s.durationMs) + ",\"hold\":" + String(s.holdMs) + "}";
    }
    json += "]}";
  }
  json += "]}";
  server.send(200, "application/json", json);
}

void routePlay() {
  unsigned long id = 0;
  if (!parseUInt(server.arg("id"), id)) { sendError(400, "Invalid movement ID"); return; }
  if (!armed || arming) { sendError(409, "Enable servo signals first"); return; }
  const String kind = server.arg("kind");
  RemoteAction action = RemoteAction::Empty;
  if (kind == "pose") action = RemoteAction::Pose;
  if (kind == "routine") action = RemoteAction::Routine;
  bool started = startSavedMovement(action, id);
  if (!started) { sendError(400, "Unknown pose or routine"); return; }
  sendOk();
}

void routeMode() {
  if (!armed || arming) { sendError(409, "Enable servo signals first"); return; }
  unsigned long mode, snap, speed;
  if (!parseUInt(server.arg("mode"), mode) || mode < 1) {
    sendError(400, "Unknown robot action");
    return;
  }
  if (mode > SQUAT_LOOP) {
    if (!startSavedMovement(RemoteAction::Gesture, mode)) {
      sendError(400, "Unknown robot action"); return;
    }
    sendOk();
    return;
  }
  if (mode == SQUAT_ONCE || mode == SQUAT_LOOP) {
    cancelMotion();
    activeMode = mode;
    startSquatFrame(false);
    sendOk();
    return;
  }
  if (!parseUInt(server.arg("snap"), snap) || snap < 100 || snap > 1500 ||
      !parseUInt(server.arg("speed"), speed) || speed < 150 || speed > 2000) {
    sendError(400, "Invalid mode or transition timing");
    return;
  }
  cancelMotion();
  activeMode = mode;
  snapSpeedMs = snap;
  walkSpeedMs = speed;
  if (mode == 4) {
    walkStarted = millis();
    walkPhase = 0;
    startFrame(LUNGE_POSES[0], walkSpeedMs, STEP_PAUSE_MS);
  } else {
    const uint8_t *target = mode == 1 ? STANDING_ANGLES : LUNGE_POSES[mode - 2];
    startFrame(target, snapSpeedMs, 0);
  }
  sendOk();
}

void routeTest() {
  if (!armed || arming) { sendError(409, "Enable servo signals first"); return; }
  uint8_t parsed[NUM_CHANNELS];
  if (!parseAngles(server.arg("angles"), parsed)) {
    sendError(400, "Expected 16 angles within configured limits"); return;
  }
  cancelMotion();
  startFrame(parsed, DEFAULT_TRANSITION_MS, 0);
  sendOk();
}

void routeSavePose() {
  if (arming || motionPhase != IDLE) {
    sendError(409, "Stop playback before modifying poses"); return;
  }
  char name[24];
  uint8_t angles[NUM_CHANNELS];
  if (!validName(server.arg("name"), name) ||
      !parseAngles(server.arg("angles"), angles)) {
    sendError(400, "Invalid name or angle values"); return;
  }
  if (strcasecmp(name, "Standing") == 0) {
    sendError(400, "Standing pose is protected"); return;
  }
  int id = -1;
  for (uint8_t i = 1; i < poseCount; ++i) {
    if (strcasecmp(poses[i].name, name) == 0) { id = i; break; }
  }
  bool isNew = false;
  if (id < 0) {
    if (poseCount == MAX_POSES) { sendError(409, "Maximum 14 poses reached"); return; }
    id = poseCount++;
    isNew = true;
  }
  const StoredPose previous = poses[id];
  memset(&poses[id], 0, sizeof(StoredPose));
  strncpy(poses[id].name, name, sizeof(poses[id].name) - 1);
  memcpy(poses[id].angles, angles, NUM_CHANNELS);
  if (!storePoses()) {
    poses[id] = previous;
    if (isNew) poseCount--;
    sendError(500, "Flash storage failed");
    return;
  }
  sendOk();
}

void routeSaveRoutine() {
  if (arming || motionPhase != IDLE) {
    sendError(409, "Stop playback before modifying routines"); return;
  }
  char name[24];
  RoutineStep steps[MAX_STEPS];
  uint8_t stepCount = 0;
  if (!validName(server.arg("name"), name) ||
      !parseSteps(server.arg("steps"), steps, stepCount)) {
    sendError(400, "Invalid name or routine steps"); return;
  }
  int id = -1;
  for (uint8_t i = 0; i < routineCount; ++i) {
    if (strcasecmp(routines[i].name, name) == 0) { id = i; break; }
  }
  bool isNew = false;
  if (id < 0) {
    if (routineCount == MAX_ROUTINES) { sendError(409, "Maximum 10 routines reached"); return; }
    id = routineCount++;
    isNew = true;
  }
  const StoredRoutine previous = routines[id];
  memset(&routines[id], 0, sizeof(StoredRoutine));
  strncpy(routines[id].name, name, sizeof(routines[id].name) - 1);
  routines[id].stepCount = stepCount;
  memcpy(routines[id].steps, steps, sizeof(RoutineStep) * stepCount);
  if (!storeRoutines()) {
    routines[id] = previous;
    if (isNew) routineCount--;
    sendError(500, "Flash storage failed");
    return;
  }
  sendOk();
}

// Accept plain lists and the homeAngles initializer printed by the calibration sketch.
bool parseCalibrationPose(String data, uint8_t angles[NUM_CHANNELS]) {
  data.trim();
  int brace = data.indexOf('{');
  if (brace >= 0) {
    int end = data.indexOf('}', brace + 1);
    if (end < 0) return false;
    String tail = data.substring(end + 1);
    tail.trim();
    if (tail.length() && tail != ";") return false;
    data = data.substring(brace + 1, end);
  }
  if (data.indexOf(',') >= 0) return parseAngles(data, angles);
  data.replace("\t", " ");
  data.trim();
  while (data.indexOf("  ") >= 0) data.replace("  ", " ");
  data.replace(' ', ',');
  return parseAngles(data, angles);
}

void handleSerialCommand(String input) {
  input.trim();
  input.toLowerCase();
  if (!input.length()) return;
  if (input == "stop") {
    stopMotion();
    Serial.println("Motion stopped.");
    return;
  }
  if (input == "offall") {
    relaxAll();
    Serial.println("All PWM outputs disabled.");
    return;
  }
  if (input == "p") {
    Serial.print("int homeAngles[16] = {");
    for (uint8_t ch = 0; ch < NUM_CHANNELS; ++ch) {
      if (ch) Serial.print(", ");
      Serial.print(currentCommand[ch]);
    }
    Serial.println("};");
    return;
  }
  if (input == "off" && selectedChannel >= 0) {
    if (arming) { relaxAll(); return; }
    cancelMotion();
    pwm.setPWM(selectedChannel, 0, 4096);
    enabledOutputs &= ~(1U << selectedChannel);
    armed = false;
    Serial.println("Selected channel relaxed.");
    return;
  }
  if (arming || (motionPhase != IDLE && movingChannel < 0)) {
    Serial.println("Motion in progress. Send stop first.");
    return;
  }
  if (input == "reset" || input.startsWith("load ")) {
    uint8_t target[NUM_CHANNELS];
    if (input == "reset") memcpy(target, poses[0].angles, NUM_CHANNELS);
    else if (!parseCalibrationPose(input.substring(5), target)) {
      Serial.println("Expected 16 angles within configured limits.");
      return;
    }
    cancelMotion();
    if (armed) startFrame(target, 1000, 0);
    else startArming(target);
    return;
  }
  unsigned long value;
  if (input.startsWith("s ")) {
    if (!parseUInt(input.substring(2), value) || value >= NUM_CHANNELS) {
      Serial.println("Expected channel 0-15.");
      return;
    }
    cancelMotion();
    selectedChannel = value;
    writeServoAngle(selectedChannel, currentCommand[selectedChannel]);
    Serial.printf("Selected CH %d at %u deg\n", selectedChannel, currentCommand[selectedChannel]);
    return;
  }
  if (selectedChannel < 0) { Serial.println("Select a channel with s 0 through s 15."); return; }
  int target;
  if (input == "+" || input == "-") {
    int base = movingChannel == selectedChannel ? motionTarget[selectedChannel] : currentCommand[selectedChannel];
    target = base + (input == "+" ? 2 : -2);
  } else if (parseUInt(input, value) && value <= 180) target = value;
  else { Serial.println("Expected angle 0-180, + or -."); return; }
  target = constrain(target, JOINT_MIN[selectedChannel], JOINT_MAX[selectedChannel]);
  cancelMotion();
  if ((enabledOutputs & (1U << selectedChannel)) == 0 || currentCommand[selectedChannel] == target) {
    writeServoAngle(selectedChannel, target);
  } else {
    uint8_t frame[NUM_CHANNELS];
    memcpy(frame, currentCommand, NUM_CHANNELS);
    frame[selectedChannel] = target;
    int duration = constrain(abs(target - currentCommand[selectedChannel]) * 15, 60, 800);
    startFrame(frame, duration, 0);
    movingChannel = selectedChannel;
  }
  Serial.printf("CH %d -> %d deg\n", selectedChannel, target);
}

void readSerialCommands() {
  static char line[192];
  static size_t length = 0;
  static bool overflow = false;
  // Bound work per loop so HTTP stop and motion ticks remain responsive.
  for (int budget = 64; budget > 0 && Serial.available(); --budget) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (overflow) Serial.println("Calibration command too long.");
      else if (length) {
        line[length] = 0;
        handleSerialCommand(String(line));
      }
      length = 0;
      overflow = false;
    } else if (length < sizeof(line) - 1) line[length++] = c;
    else overflow = true;
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22); // Preserves existing SDA and SCL pins
  if (!pwm.begin()) {
    Serial.println("PCA9685 not detected at 0x40 — check wiring!");
    while (true) delay(1000);
  }
  pwm.setOscillatorFrequency(27000000); // From original sketch
  pwm.setPWMFreq(50);
  delay(10);
  relaxAll(); // No motion or servo signal on boot

  loadStorage();
  beginRemote();
  Serial.println("Serial calibration: s <0-15>, angle, +, -, load <16 angles>, off, offall, reset, p, stop");
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(AP_SSID, AP_PASSWORD)) {
    Serial.println("Wi-Fi AP unavailable. Serial calibration is ready.");
    return;
  }

  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", ROBOT_UI); });
  server.on("/api/status", HTTP_GET, routeStatus);
  server.on("/api/config", HTTP_GET, routeConfig);
  server.on("/api/poses", HTTP_GET, routePoses);
  server.on("/api/routines", HTTP_GET, routeRoutines);
  server.on("/api/arm", HTTP_POST, []() { startArming(); sendOk(); });
  server.on("/api/stop", HTTP_POST, []() {
    stopMotion();
    sendOk();
  });
  server.on("/api/relax", HTTP_POST, []() { relaxAll(); sendOk(); });
  server.on("/api/mode", HTTP_POST, routeMode);
  server.on("/api/play", HTTP_POST, routePlay);
  server.on("/api/test", HTTP_POST, routeTest);
  server.on("/api/pose/save", HTTP_POST, routeSavePose);
  server.on("/api/routine/save", HTTP_POST, routeSaveRoutine);
  registerRemoteRoutes();
  server.onNotFound([]() { sendError(404, "Unknown endpoint"); });
  server.begin();
  serverStarted = true;

  Serial.println("\n== Robot Studio v1 ==");
  Serial.print("Wi-Fi name: "); Serial.println(AP_SSID);
  Serial.print("Open this address: http://"); Serial.println(WiFi.softAPIP());
  Serial.println("Initial state: PWM OFF. Support robot before enabling outputs.");
}

void loop() {
  pollRemote();
  if (serverStarted) server.handleClient();
  readSerialCommands();
  pollRemote(); // Service a pending Stop before advancing any actuator.
  updateArming();
  updateMotion();
  delay(1);
}
