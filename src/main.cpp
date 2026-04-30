#include <Arduino.h>
#include <GxEPD2_BW.h>
#include <SPI.h>

#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>

#include "status_source.h"

namespace {

// ESP32-S3 DevKitC-style wiring. Change these constants if you wire the module
// differently; the README table uses the same names.
constexpr int EPD_CS = 10;
constexpr int EPD_DC = 7;
constexpr int EPD_RST = 8;
constexpr int EPD_BUSY = 9;
constexpr int EPD_SCK = 12;
constexpr int EPD_MOSI = 11;
constexpr int EPD_MISO_UNUSED = -1;

constexpr unsigned long kStatusPollIntervalMs = 60000UL;

// Waveshare 2.9 inch black/white SPI e-paper, 296x128. If your panel is an
// older revision, see the README for the one class name to swap here.
GxEPD2_BW<GxEPD2_290_T94_V2, GxEPD2_290_T94_V2::HEIGHT> display(
    GxEPD2_290_T94_V2(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

DeskStatus currentStatus{Availability::Free, ""};
bool hasRenderedStatus = false;
unsigned long lastPollAtMs = 0;

bool sameStatus(const DeskStatus& left, const DeskStatus& right) {
  return left.availability == right.availability && left.bookedBy == right.bookedBy;
}

const __FlashStringHelper* availabilityLabel(Availability availability) {
  return availability == Availability::Free ? F("free") : F("taken");
}

uint16_t textWidth(const String& text, const GFXfont* font) {
  display.setFont(font);
  int16_t x = 0;
  int16_t y = 0;
  uint16_t width = 0;
  uint16_t height = 0;
  display.getTextBounds(text, 0, 0, &x, &y, &width, &height);
  return width;
}

String fitText(const String& text, const GFXfont* font, uint16_t maxWidth) {
  if (textWidth(text, font) <= maxWidth) {
    return text;
  }

  String shortened = text;
  while (shortened.length() > 1) {
    shortened.remove(shortened.length() - 1);
    String candidate = shortened + "...";
    if (textWidth(candidate, font) <= maxWidth) {
      return candidate;
    }
  }

  return "...";
}

void drawCentered(const String& text, int16_t baselineY, const GFXfont* font) {
  display.setFont(font);

  int16_t x = 0;
  int16_t y = 0;
  uint16_t width = 0;
  uint16_t height = 0;
  display.getTextBounds(text, 0, baselineY, &x, &y, &width, &height);

  const int16_t cursorX = (display.width() - width) / 2 - x;
  display.setCursor(cursorX, baselineY);
  display.print(text);
}

void drawHeader(const String& label) {
  display.fillRect(0, 0, display.width(), 58, GxEPD_BLACK);
  display.setTextColor(GxEPD_WHITE);
  drawCentered(label, 43, &FreeSansBold24pt7b);
  display.setTextColor(GxEPD_BLACK);
}

void drawTakenStatus(const DeskStatus& status) {
  drawHeader("TAKEN");

  const String name = status.bookedBy.length() == 0 ? "Unknown" : status.bookedBy;
  const uint16_t maxNameWidth = display.width() - 24;
  const GFXfont* nameFont =
      textWidth(name, &FreeSansBold24pt7b) <= maxNameWidth ? &FreeSansBold24pt7b : &FreeSansBold18pt7b;
  const String fittedName = fitText(name, nameFont, maxNameWidth);
  drawCentered(fittedName, 111, nameFont);
}

void drawFreeStatus() {
  drawHeader("FREE");
  drawCentered("Desk available", 93, &FreeSansBold18pt7b);
}

void renderDeskStatus(const DeskStatus& status) {
  display.setRotation(1);
  display.setFullWindow();
  display.firstPage();

  do {
    display.fillScreen(GxEPD_WHITE);
    if (status.availability == Availability::Free) {
      drawFreeStatus();
    } else {
      drawTakenStatus(status);
    }
  } while (display.nextPage());

  // E-paper keeps the image without power. Hibernate reduces idle draw between
  // checks and GxEPD2 will wake the panel on the next refresh.
  display.hibernate();
}

void logStatus(const DeskStatus& status) {
  Serial.print(F("Desk status: "));
  Serial.print(availabilityLabel(status.availability));
  if (status.availability == Availability::Taken) {
    Serial.print(F(" by "));
    Serial.print(status.bookedBy.length() == 0 ? F("Unknown") : status.bookedBy);
  }
  Serial.println();
}

void refreshIfChanged() {
  DeskStatus nextStatus;
  if (!loadDeskStatus(nextStatus)) {
    if (hasRenderedStatus) {
      Serial.println(F("Keeping the last displayed status."));
      return;
    }

    Serial.println(F("Using fallback status for first render."));
    nextStatus = fallbackDeskStatus();
  }

  if (hasRenderedStatus && sameStatus(currentStatus, nextStatus)) {
    Serial.println(F("Status unchanged; display refresh skipped."));
    return;
  }

  currentStatus = nextStatus;
  hasRenderedStatus = true;
  logStatus(currentStatus);
  renderDeskStatus(currentStatus);
  Serial.println(F("Display updated."));
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println();
  Serial.println(F("Desk e-paper status display starting."));

  SPI.begin(EPD_SCK, EPD_MISO_UNUSED, EPD_MOSI, EPD_CS);
  display.init(115200, true, 2, false);

  refreshIfChanged();
  lastPollAtMs = millis();
}

void loop() {
  const unsigned long now = millis();
  if (now - lastPollAtMs >= kStatusPollIntervalMs) {
    lastPollAtMs = now;
    refreshIfChanged();
  }

  delay(100);
}
