#pragma once

#include <WebServer.h>

// Persisted in buttons-v1. Append new values to preserve existing mappings.
enum class RemoteAction : uint8_t { Empty, Stop, Pose, Routine, Gesture };

// The motion library owns IDs, validation and all actuator operations.
bool movementSignature(RemoteAction action, unsigned id, uint32_t &signature);
bool startSavedMovement(RemoteAction action, unsigned id);
void stopMotion();

void beginRemote();
void pollRemote();
void registerRemoteRoutes();
