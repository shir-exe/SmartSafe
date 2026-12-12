#ifndef SAFE_LOGIC_H
#define SAFE_LOGIC_H

#include <Arduino.h>
#include "config.h"

enum SafeState : uint8_t {
  STATE_LOCKED = 0,
  STATE_ENTERING_CODE,
  STATE_WAIT_2FA,
  STATE_OPEN,
  STATE_LOCKED_OUT,
  STATE_ERROR
};

void safeLogicInit(void);
void safeLogicTick(uint32_t nowMs);

#endif