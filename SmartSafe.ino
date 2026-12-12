#include <Arduino.h>
#include "safe_logic.h"

void setup() {
  safeLogicInit();
}

void loop() {
  safeLogicTick(millis());
}