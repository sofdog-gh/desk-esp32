#include "status_source.h"

DeskStatus loadDeskStatus() {
  // First milestone: fixed input while the display and wiring are validated.
  // Future shape can map directly from JSON such as:
  // {"available": false, "booked_by": "Sofia"}
  return DeskStatus{Availability::Taken, "Sofia"};
}
