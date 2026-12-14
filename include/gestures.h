#pragma once

#include <stdint.h>

// Read-only actions from the standalone sketches. Times are in milliseconds.
// Full targets use PCA9685 order. Arm targets replace just three channels.
namespace gestures {
enum Target : uint8_t { Standing, Full, RightArm, LeftArm };

struct Frame {
  uint16_t moveMs;
  uint16_t holdMs;
  Target target;
  uint8_t angles[16];
};

constexpr Frame prepare = {300, 400, Standing, {}};
constexpr Frame finish = {300, 0, Standing, {}};

// wave.ino, also present in folkdance.ino and flagsignals.ino.
constexpr Frame clapOpen = {200, 0, Full, {75, 112, 85, 65, 75, 122, 35, 65,  75, 38, 70, 75, 95, 58, 115, 115}};
constexpr Frame clapCenter = {200, 60, Full, {75, 112, 85, 65, 75, 122, 5, 0,  75, 38, 70, 75, 95, 58, 145, 180}};
constexpr Frame waveLeftSwing = {220, 0, Full, {75, 112, 85, 65, 75, 155, 25, 45,  75, 38, 70, 75, 95, 180, 90, 90}};
constexpr Frame waveRightSwing = {220, 0, Full, {75, 112, 85, 65, 75, 155, 25, 115,  75, 38, 70, 75, 95, 180, 90, 90}};

constexpr Frame clap[] = {
  prepare,
  {450, 250, Full, {75, 112, 85, 65, 75, 122, 5, 0,  75, 38, 70, 75, 95, 58, 145, 180}},
  clapOpen, clapCenter, clapOpen, clapCenter, clapOpen, clapCenter,
  clapOpen, clapCenter, clapOpen, clapCenter,
  finish
};

constexpr Frame wave[] = {
  prepare,
  {450, 0, Full, {75, 112, 85, 65, 75, 155, 25, 45,  75, 38, 70, 75, 95, 180, 90, 90}},
  waveRightSwing, waveLeftSwing, waveRightSwing, waveLeftSwing,
  waveRightSwing, waveLeftSwing, waveRightSwing,
  finish
};

// folkdance.ino
constexpr Frame danceLateralRight = {550, 120, Full, {75, 115, 85, 65, 75, 85, 105, 55,  75, 35, 70, 75, 95, 95, 130, 145}};
constexpr Frame danceLateralLeft = {550, 120, Full, {75, 115, 85, 65, 75, 85, 20, 35,  75, 35, 70, 75, 95, 95, 45, 125}};
constexpr Frame danceHayonRight = {550, 120, Full, {75, 115, 85, 65, 75, 55, 45, 15,  75, 35, 70, 75, 95, 175, 80, 115}};
constexpr Frame danceHayonLeft = {550, 120, Full, {75, 115, 85, 65, 75, 5, 70, 65,  75, 35, 70, 75, 95, 125, 105, 165}};
constexpr Frame danceSalokRight = {550, 120, Full, {75, 115, 85, 65, 75, 155, 45, 30,  75, 35, 70, 75, 95, 105, 115, 155}};
constexpr Frame danceSalokLeft = {550, 120, Full, {75, 115, 85, 65, 75, 75, 35, 25,  75, 35, 70, 75, 95, 25, 105, 150}};

constexpr Frame folkDance[] = {
  prepare,
  danceLateralRight, danceLateralLeft, danceHayonRight, danceHayonLeft, danceSalokRight, danceSalokLeft,
  danceLateralRight, danceLateralLeft, danceHayonRight, danceHayonLeft, danceSalokRight, danceSalokLeft,
  finish
};

// flagsignals.ino keeps the legs and opposite arm at their current commands.
constexpr Frame flags[] = {
  {320, 220, RightArm, {35, 85, 80}}, // A
  {300, 220, RightArm, {85, 95, 85}}, // B
  {300, 220, RightArm, {130, 85, 85}}, // C
  {300, 220, RightArm, {165, 60, 85}}, // D
  {380, 180, RightArm, {0, 60, 75}}, // Side
  {320, 220, LeftArm, {130, 120, 95}}, // E
  {300, 220, LeftArm, {85, 135, 95}}, // F
  {300, 220, LeftArm, {40, 125, 95}}, // G
  {380, 150, LeftArm, {180, 90, 90}}, // Side
};

// dab.ino
constexpr Frame dab[] = {
  {300, 300, Standing, {}},
  {280, 2000, Full, {75, 112, 85, 65, 70, 160, 75, 100,  75, 38, 70, 75, 95, 45, 145, 180}},
  finish
};

// beating.ino
constexpr Frame conductDown = {500, 0, Full, {75, 112, 85, 65, 75, 60, 35, 30,  75, 38, 70, 75, 95, 180, 90, 90}};
constexpr Frame conductLeft = {500, 0, Full, {75, 112, 85, 65, 75, 85, 8, 35,  75, 38, 70, 75, 95, 180, 90, 90}};
constexpr Frame conductRight = {500, 0, Full, {75, 112, 85, 65, 75, 95, 75, 45,  75, 38, 70, 75, 95, 180, 90, 90}};
constexpr Frame conductUp = {500, 0, Full, {75, 112, 85, 65, 75, 125, 40, 55,  75, 38, 70, 75, 95, 180, 90, 90}};

constexpr Frame anthem[] = {
  prepare,
  {450, 150, Full, {75, 112, 85, 65, 75, 125, 40, 55,  75, 38, 70, 75, 95, 180, 90, 90}},
  conductDown, conductLeft, conductRight, conductUp,
  conductDown, conductLeft, conductRight, conductUp,
  {600, 2500, Full, {75, 112, 85, 65, 75, 105, 5, 5,  75, 38, 70, 75, 95, 180, 90, 90}},
  finish
};

// john.ino uses a 350 ms base time multiplied by each sign's speed factor.
constexpr Frame greeting[] = {
  prepare,
  {420, 150, Full, {75, 112, 85, 65, 75, 155, 18, 30,  75, 38, 70, 75, 95, 180, 90, 90}}, // fslHelloStart
  {315, 450, Full, {75, 112, 85, 65, 75, 140, 45, 95,  75, 38, 70, 75, 95, 180, 90, 90}}, // fslHelloEnd
  {385, 450, Full, {75, 112, 85, 65, 75, 105, 8, 10,  75, 38, 70, 75, 95, 180, 90, 90}}, // fslMyChest
  {385, 100, Full, {75, 112, 85, 65, 75, 136, 18, 28,  75, 38, 70, 75, 95, 82, 135, 160}}, // fslNameOpen
  {210, 100, Full, {75, 112, 85, 65, 75, 116, 15, 20,  75, 38, 70, 75, 95, 82, 135, 160}}, // fslNameTap
  {210, 80, Full, {75, 112, 85, 65, 75, 136, 18, 28,  75, 38, 70, 75, 95, 82, 135, 160}}, // fslNameOpen
  {210, 350, Full, {75, 112, 85, 65, 75, 116, 15, 20,  75, 38, 70, 75, 95, 82, 135, 160}}, // fslNameTap
  {385, 380, Full, {75, 112, 85, 65, 75, 125, 30, 75,  75, 38, 70, 75, 95, 180, 90, 90}}, // fslB1
  {175, 40, Full, {75, 112, 85, 65, 75, 135, 42, 88,  75, 38, 70, 75, 95, 180, 90, 90}}, // fslBShift
  {210, 480, Full, {75, 112, 85, 65, 75, 125, 50, 95,  75, 38, 70, 75, 95, 180, 90, 90}}, // fslB2
  {350, 350, Full, {75, 112, 85, 65, 75, 108, 8, 10,  75, 38, 70, 75, 95, 180, 90, 90}}, // fslI
  {420, 650, Full, {75, 112, 85, 65, 75, 118, 5, 0,  75, 38, 70, 75, 95, 68, 145, 180}}, // fslLove
  {350, 650, Full, {75, 112, 85, 65, 75, 95, 38, 85,  75, 38, 70, 75, 95, 180, 90, 90}}, // fslYou
  finish
};

struct Sequence {
  uint8_t mode;
  const char *name;
  const Frame *frames;
  uint8_t count;
};

template <unsigned N>
constexpr Sequence sequence(uint8_t mode, const char *name, const Frame (&frames)[N]) {
  return {mode, name, frames, N};
}

constexpr Sequence actions[] = {
  sequence(7, "Clap", clap),
  sequence(8, "Wave", wave),
  sequence(9, "Folk dance", folkDance),
  sequence(10, "Flag signals", flags),
  sequence(11, "Dab", dab),
  sequence(12, "Lupang Hinirang", anthem),
  sequence(13, "FSL greeting", greeting)
};

inline const Sequence *find(unsigned long mode) {
  for (const auto &action : actions) {
    if (action.mode == mode) return &action;
  }
  return nullptr;
}
} // namespace gestures
