#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "pinDefinitions.hpp"

/*
 * Bidirectional visitor counter
 * ------------------------------
 * Two IR beams (IR_1 outer, IR_2 inner) sit across a doorway.
 *
 *   Entry:  the person breaks IR_1 first, then IR_2   -> count++
 *   Exit:   the person breaks IR_2 first, then IR_1   -> count--
 *
 * A crossing is only committed once BOTH beams are clear again, so a
 * person standing in the doorway or a hesitant step never double-counts.
 *
 * The I2C LCD always shows the live occupancy, and LIGHT is driven HIGH
 * whenever more than one person is inside (LOW otherwise).
 */

// Most I2C 16x2 backpacks are at address 0x27; some are 0x3F.
LiquidCrystal_I2C lcd(0x27, 16, 2);

// IR obstacle modules pull their output LOW when the beam is broken.
static const bool BEAM_BROKEN = LOW;

// Crossing state machine
enum CrossState {
  IDLE,        // both beams clear, waiting for someone to arrive
  ENTERING,    // IR_1 broken first -> heading in
  EXITING      // IR_2 broken first -> heading out
};

static CrossState state = IDLE;
static bool secondBeamSeen = false;   // did the far beam actually break during this crossing?
static int count = 0;

// Simple debounce so electrical noise on the beam edge is ignored.
static const unsigned long DEBOUNCE_MS = 20;

static bool beamBroken(uint8_t pin) {
  if (digitalRead(pin) != BEAM_BROKEN) {
    return false;
  }
  delay(DEBOUNCE_MS);
  return digitalRead(pin) == BEAM_BROKEN;
}

static void updateLight() {
  // More than one person in -> light ON, otherwise OFF.
  digitalWrite(LIGHT, count >= 1 ? HIGH : LOW);
}

static void updateDisplay() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Visitors Inside");
  lcd.setCursor(0, 1);
  lcd.print("Count: ");
  lcd.print(count);
}

void setup() {
  pinMode(IR_1, INPUT_PULLUP);
  pinMode(IR_2, INPUT_PULLUP);
  pinMode(LIGHT, OUTPUT);
  digitalWrite(LIGHT, LOW);

  lcd.init();
  lcd.backlight();

  updateDisplay();
  updateLight();
}

void loop() {
  bool ir1 = beamBroken(IR_1);   // outer beam
  bool ir2 = beamBroken(IR_2);   // inner beam

  switch (state) {
    case IDLE:
      // Whichever beam breaks first tells us the direction of travel.
      if (ir1 && !ir2) {
        state = ENTERING;
        secondBeamSeen = false;
      } else if (ir2 && !ir1) {
        state = EXITING;
        secondBeamSeen = false;
      }
      break;

    case ENTERING:
      // The far (inner) beam must break to confirm the person crossed through.
      if (ir2) {
        secondBeamSeen = true;
      }
      if (!ir1 && !ir2) {
        // Both clear again: commit only if the full doorway was crossed.
        if (secondBeamSeen) {
          count++;
          updateDisplay();
          updateLight();
        }
        state = IDLE;
      }
      break;

    case EXITING:
      // The far (outer) beam must break to confirm the person crossed through.
      if (ir1) {
        secondBeamSeen = true;
      }
      if (!ir1 && !ir2) {
        // Both clear again: commit only if the full doorway was crossed.
        if (secondBeamSeen && count > 0) {
          count--;
        }
        if (secondBeamSeen) {
          updateDisplay();
          updateLight();
        }
        state = IDLE;
      }
      break;
  }
}
