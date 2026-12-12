#ifndef HAL_SAFE_H
#define HAL_SAFE_H

#include <Arduino.h>
#include "config.h"

void halInit(void);
void halSetLockMechanism(bool locked);
void halSetAlarm(bool active);
void halApplyStatusLeds(uint8_t statusFlags);
void halLcdShow(const char* line1, const char* line2);
char halReadKeypadKey(void);
bool halReadResetButtonDebounced(uint32_t nowMs);

// פסיקה ומידע משותף עם מנגנון הגנה אטומית
void halVibrationIsr(void);
bool halConsumeVibrationEvent(uint32_t nowMs);

constexpr char SAFE_NO_KEY = '\0';

#endif