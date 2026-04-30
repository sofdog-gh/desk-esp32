#pragma once

#include <Arduino.h>

enum class Availability : uint8_t {
  Free,
  Taken,
};

struct DeskStatus {
  Availability availability;
  String bookedBy;
};

DeskStatus fallbackDeskStatus();

// Loads the latest status into status. Returns false when the remote source is
// unreachable or invalid, so callers can keep the last known display.
bool loadDeskStatus(DeskStatus& status);
