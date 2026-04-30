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

// Keep this as the only public data-source function. When remote updates are
// added, this can fetch JSON from Wi-Fi without changing the display renderer.
DeskStatus loadDeskStatus();
