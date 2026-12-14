#include "ir_remote.h"
#include <Preferences.h>
#include <esp_random.h>
#define DECODE_NEC
#define DECODE_SONY
#define DECODE_RC5
#define DECODE_SAMSUNG
#define ENABLE_COMPLETE_REPEAT_CHECK
#define NO_LED_FEEDBACK_CODE
#include <IRremote.hpp>

extern WebServer server;
void sendError(int code, const char *message);
void sendOk();
bool parseUInt(String input, unsigned long &output);

namespace {
constexpr uint8_t RECEIVER_PIN = 27;
constexpr unsigned MAX_BUTTONS = 24;
constexpr uint32_t LEARN_MS = 60000;
constexpr uint32_t RELEASE_GAP_MS = 250;

// These protocol values are part of our storage format, independent of library enums.
enum class Protocol : uint8_t { Unknown, Nec, Sony, Rc5, Samsung };
struct Button {
  Protocol protocol;
  uint16_t address;
  uint16_t command;
};
struct Mapping {
  Button button;
  RemoteAction action;
  uint8_t id;
  uint32_t signature;
};
using MappingTable = Mapping[MAX_BUTTONS];
MappingTable mappings{};
Button lastPress{}, captured{};
uint32_t lastPressAt, receiverStarted, learnStarted, revision;
bool learning, warmingUp = true;
char lastFrame[144] = "Waiting for a signal";
char lastEvent[96] = "";

Protocol protocolOf(decode_type_t protocol) {
  switch (protocol) {
    case NEC: case NEC2: return Protocol::Nec;
    case SONY: return Protocol::Sony;
    case RC5: return Protocol::Rc5;
    case SAMSUNG: return Protocol::Samsung;
    default: return Protocol::Unknown;
  }
}

const char *protocolName(Protocol protocol) {
  switch (protocol) {
    case Protocol::Nec: return "NEC";
    case Protocol::Sony: return "Sony";
    case Protocol::Rc5: return "RC5";
    case Protocol::Samsung: return "Samsung";
    default: return "Unknown";
  }
}

String key(const Button &button) {
  char text[24];
  snprintf(text, sizeof(text), "%s/%04X/%04X", protocolName(button.protocol),
           button.address, button.command);
  return String(text);
}

bool sameButton(const Button &a, const Button &b) {
  return a.protocol == b.protocol && a.address == b.address && a.command == b.command;
}

const char *actionName(RemoteAction action) {
  switch (action) {
    case RemoteAction::Stop: return "stop";
    case RemoteAction::Pose: return "pose";
    case RemoteAction::Routine: return "routine";
    case RemoteAction::Gesture: return "gesture";
    default: return "";
  }
}

bool current(const Mapping &mapping) {
  if (mapping.action == RemoteAction::Stop) return true;
  uint32_t signature;
  return movementSignature(mapping.action, mapping.id, signature) && signature == mapping.signature;
}

bool hasRequiredStop(const MappingTable &table) {
  bool hasMotion = false;
  for (const auto &mapping : table) {
    if (mapping.action == RemoteAction::Stop) return true;
    if (mapping.action != RemoteAction::Empty) hasMotion = true;
  }
  return !hasMotion;
}

bool validTable(const MappingTable &table) {
  for (unsigned i = 0; i < MAX_BUTTONS; ++i) {
    const Mapping &m = table[i];
    if (m.action == RemoteAction::Empty) continue;
    if (!*actionName(m.action) || m.button.protocol == Protocol::Unknown ||
        m.button.protocol > Protocol::Samsung) return false;
    for (unsigned j = 0; j < i; ++j) {
      if (table[j].action != RemoteAction::Empty && sameButton(m.button, table[j].button)) return false;
    }
  }
  return hasRequiredStop(table);
}

void loadMappings() {
  Preferences prefs;
  if (!prefs.begin("irremote", true)) return;
  MappingTable loaded{};
  if (prefs.getBytesLength("buttons-v1") == sizeof(loaded) &&
      prefs.getBytes("buttons-v1", loaded, sizeof(loaded)) == sizeof(loaded) &&
      validTable(loaded)) memcpy(mappings, loaded, sizeof(mappings));
  else Serial.println("IR: no valid saved assignments");
  prefs.end();
}

void expireLearning() {
  if (learning && uint32_t(millis() - learnStarted) >= LEARN_MS) {
    learning = false;
    captured = {};
    ++revision;
  }
}

void routeRemoteStatus() {
  expireLearning();
  String json;
  json.reserve(3200);
  json = "{\"pin\":" + String(RECEIVER_PIN) + ",\"last\":\"" + lastFrame +
         "\",\"event\":\"" + lastEvent + "\",\"revision\":\"" + String(revision) + "\",\"learning\":" +
         (learning ? "true" : "false") + ",\"captured\":\"";
  if (learning && captured.protocol != Protocol::Unknown) json += key(captured);
  json += "\",\"mappings\":[";
  bool first = true;
  for (const Mapping &m : mappings) {
    if (m.action == RemoteAction::Empty) continue;
    if (!first) json += ',';
    first = false;
    json += "{\"key\":\"" + key(m.button) + "\",\"action\":\"" + actionName(m.action) +
            "\",\"id\":" + String(m.id) + ",\"valid\":" + (current(m) ? "true}" : "false}");
  }
  json += "]}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

bool checkRevision() {
  expireLearning();
  if (server.arg("revision") == String(revision)) return true;
  sendError(409, "Remote setup changed or expired. Refresh and try again");
  return false;
}

void routeLearn() {
  if (!checkRevision()) return;
  learning = true;
  captured = {};
  learnStarted = millis();
  ++revision;
  sendOk();
}

void routeMapping(bool remove) {
  if (!checkRevision()) return;
  const String requested = server.arg("key");
  const bool learned = learning && captured.protocol != Protocol::Unknown && key(captured) == requested;
  int existing = -1, vacant = -1;
  for (unsigned i = 0; i < MAX_BUTTONS; ++i) {
    if (mappings[i].action == RemoteAction::Empty) {
      if (vacant < 0) vacant = i;
    } else if (key(mappings[i].button) == requested) existing = i;
  }
  if ((learning && !learned) || (existing < 0 && (!learned || remove))) {
    sendError(409, "Select a saved assignment or learn a fresh button"); return;
  }
  int slot = existing >= 0 ? existing : vacant;
  if (slot < 0) { sendError(409, "All 24 remote assignments are in use"); return; }
  MappingTable candidate;
  memcpy(candidate, mappings, sizeof(candidate));
  Mapping &m = candidate[slot];
  if (remove) m = {};
  else {
    if (learned) m.button = captured;
    String action = server.arg("action");
    if (action == "stop") {
      m.action = RemoteAction::Stop;
      m.id = 0;
      m.signature = 0;
    } else {
      m.action = action == "pose" ? RemoteAction::Pose :
                 action == "routine" ? RemoteAction::Routine :
                 action == "gesture" ? RemoteAction::Gesture : RemoteAction::Empty;
      unsigned long id;
      if (!parseUInt(server.arg("id"), id) || !movementSignature(m.action, id, m.signature)) {
        sendError(400, "Select an existing pose, routine, gesture or Stop"); return;
      }
      m.id = id;
    }
  }
  if (!hasRequiredStop(candidate)) {
    sendError(409, "Assign a Stop button before mapping movements. Keep one Stop while movements are assigned"); return;
  }
  Preferences prefs;
  if (!prefs.begin("irremote", false)) {
    sendError(500, "Could not open ESP32 storage for remote assignments"); return;
  }
  MappingTable verified;
  const bool written = prefs.putBytes("buttons-v1", candidate, sizeof(candidate)) == sizeof(candidate);
  const bool confirmed = written &&
      prefs.getBytes("buttons-v1", verified, sizeof(verified)) == sizeof(verified) &&
      memcmp(verified, candidate, sizeof(verified)) == 0;
  prefs.end();
  if (!confirmed) {
    sendError(500, written ? "Could not verify the saved assignment. Retry before using it" :
                             "ESP32 storage write failed. Check the serial log and retry");
    return;
  }
  memcpy(mappings, candidate, sizeof(mappings));
  learning = false;
  captured = {};
  ++revision;
  sendOk();
}
} // namespace

void beginRemote() {
  loadMappings();
  revision = esp_random();
  IrReceiver.begin(RECEIVER_PIN, false);
  receiverStarted = millis();
  Serial.printf("IR listening on GPIO %u at 115200 baud\n", RECEIVER_PIN);
}

void pollRemote() {
  expireLearning();
  const uint32_t now = millis();
  if (warmingUp && now - receiverStarted >= 500) warmingUp = false;
  if (!IrReceiver.decode()) return;
  const IRData frame = IrReceiver.decodedIRData;
  IrReceiver.resume();
  const Button button{protocolOf(frame.protocol), frame.address, frame.command};
  const bool repeat = frame.flags & (IRDATA_FLAGS_IS_REPEAT | IRDATA_FLAGS_IS_AUTO_REPEAT);
  const bool damaged = frame.flags & (IRDATA_FLAGS_WAS_OVERFLOW | IRDATA_FLAGS_PARITY_FAILED);
  const bool same = sameButton(lastPress, button);
  const bool held = same && now - lastPressAt < RELEASE_GAP_MS;
  const char *result = "Unassigned";
  if (damaged || button.protocol == Protocol::Unknown) result = "Unsupported or invalid frame";
  else if (!frame.numberOfBits) {
    if (repeat && same) lastPressAt = now;
    result = "Repeat ignored";
  } else {
    lastPress = button;
    lastPressAt = now;
    const Mapping *assigned = nullptr;
    for (const Mapping &m : mappings) {
      if (m.action != RemoteAction::Empty && sameButton(m.button, button)) { assigned = &m; break; }
    }
    // A rapid switch to Stop can have the library's gap-based repeat flag.
    bool stop = assigned && assigned->action == RemoteAction::Stop;
    if (stop) stopMotion();
    if (warmingUp) result = "Receiver settling";
    else if (held || repeat) result = stop ? "Stopped" : "Repeat ignored";
    else if (learning) {
      if (captured.protocol == Protocol::Unknown) {
        captured = button;
        learnStarted = now;
      }
      result = stop ? "Stopped during learn" : "Learning. Save or cancel to resume playback";
    } else if (stop) result = "Stopped";
    else if (assigned) {
      if (!current(*assigned)) result = "Movement changed. Edit assignment";
      else if (!startSavedMovement(assigned->action, assigned->id)) result = "Enable all outputs first";
      else result = "Playing";
    }
    // Handsets can send several repeat frames before the dashboard polls again.
    if (stop || (!held && !repeat)) {
      snprintf(lastEvent, sizeof(lastEvent), "%s/%04X/%04X - %s",
               protocolName(button.protocol), button.address, button.command, result);
    }
  }
  snprintf(lastFrame, sizeof(lastFrame), "%s addr=0x%04X cmd=0x%04X raw=0x%llX flags=0x%02X repeat=%u | %s",
           getProtocolString(frame.protocol), frame.address, frame.command,
           static_cast<unsigned long long>(frame.decodedRawData), frame.flags, repeat, result);
  // A noisy input must not stall motion ticks waiting for UART buffer space.
  if (Serial.availableForWrite() >= int(strlen(lastFrame) + 2)) Serial.println(lastFrame);
}

void registerRemoteRoutes() {
  server.on("/api/ir", HTTP_GET, routeRemoteStatus);
  server.on("/api/ir/learn", HTTP_POST, routeLearn);
  server.on("/api/ir/cancel", HTTP_POST, [] {
    if (!checkRevision()) return;
    learning = false;
    captured = {};
    ++revision;
    sendOk();
  });
  server.on("/api/ir/assign", HTTP_POST, [] { routeMapping(false); });
  server.on("/api/ir/unassign", HTTP_POST, [] { routeMapping(true); });
}
