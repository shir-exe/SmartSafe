#include "hal_safe.h"
#include <Keypad.h>
#include <LiquidCrystal_I2C.h>

namespace {
  const char KEYMAP[KEYPAD_ROWS][KEYPAD_COLS] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
  };

  uint8_t rowPinsCopy[KEYPAD_ROWS] = {
    KEYPAD_ROW_PINS[0], KEYPAD_ROW_PINS[1], KEYPAD_ROW_PINS[2], KEYPAD_ROW_PINS[3]
  };
  uint8_t colPinsCopy[KEYPAD_COLS] = {
    KEYPAD_COL_PINS[0], KEYPAD_COL_PINS[1], KEYPAD_COL_PINS[2], KEYPAD_COL_PINS[3]
  };

  

  Keypad keypad(makeKeymap(KEYMAP), rowPinsCopy, colPinsCopy, KEYPAD_ROWS, KEYPAD_COLS);
  LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLS, LCD_ROWS);

  // שימוש בפולס PWM ישיר של 50Hz ללא תלות ב-Timer1/Timer2
  void writeServoPulseUs(uint16_t pulseUs) {
    for (uint8_t i = 0; i < 15; i++) {
      digitalWrite(PIN_SERVO, HIGH);
      delayMicroseconds(pulseUs);
      digitalWrite(PIN_SERVO, LOW);
      delayMicroseconds(20000 - pulseUs);
    }
  }

  volatile bool     isrVibFlag       = false;
  volatile uint32_t isrLastVibMicros = 0;

  uint32_t lastAcceptedVibMs = 0;
  uint8_t  lastBtnStableState = HIGH;
  uint8_t  lastBtnReading     = HIGH;
  uint32_t lastBtnChangeMs    = 0;

  char lastLine1[LCD_COLS + 1] = "";
  char lastLine2[LCD_COLS + 1] = "";
}

void halVibrationIsr(void) {
  uint32_t nowUs = micros();
  // סינון מהיר ב-ISR למניעת סערת פסיקות ממגען מכני
  if ((uint32_t)(nowUs - isrLastVibMicros) > 20000UL) {
    isrLastVibMicros = nowUs;
    isrVibFlag = true;
  }
}

void halInit(void) {
  pinMode(PIN_VIBRATION_INT, INPUT_PULLUP);
  pinMode(PIN_RESET_BTN, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_SERVO, OUTPUT);
  pinMode(PIN_LED_OPEN, OUTPUT);
  pinMode(PIN_LED_LOCKED, OUTPUT);

  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_SERVO, LOW);
  digitalWrite(PIN_LED_OPEN, LOW);
  digitalWrite(PIN_LED_LOCKED, LOW);

  lcd.init();
  lcd.backlight();
  lcd.clear();

  attachInterrupt(digitalPinToInterrupt(PIN_VIBRATION_INT), halVibrationIsr, FALLING);
}

void halSetLockMechanism(bool locked) {
  uint16_t pulseUs = locked ? 1000U : 2000U;
  writeServoPulseUs(pulseUs);
}

void halSetAlarm(bool active) {
  digitalWrite(PIN_BUZZER, active ? HIGH : LOW);
}

void halApplyStatusLeds(uint8_t statusFlags) {
  bool openLed   = ((statusFlags & SYS_FLAG_OPEN) != 0U);
  bool lockedLed = ((statusFlags & (SYS_FLAG_LOCKED | SYS_FLAG_ALARM | SYS_FLAG_ERROR)) != 0U);

  digitalWrite(PIN_LED_OPEN, openLed ? HIGH : LOW);
  digitalWrite(PIN_LED_LOCKED, lockedLed ? HIGH : LOW);
}

void halLcdShow(const char* line1, const char* line2) {
  if ((strcmp(line1, lastLine1) == 0) && (strcmp(line2, lastLine2) == 0)) {
    return;
  }

  strncpy(lastLine1, line1, LCD_COLS);
  lastLine1[LCD_COLS] = '\0';
  strncpy(lastLine2, line2, LCD_COLS);
  lastLine2[LCD_COLS] = '\0';

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(lastLine1);
  lcd.setCursor(0, 1);
  lcd.print(lastLine2);
}

char halReadKeypadKey(void) {
  char k = keypad.getKey();
  return (k == NO_KEY) ? SAFE_NO_KEY : k;
}

bool halReadResetButtonDebounced(uint32_t nowMs) {
  uint8_t reading = digitalRead(PIN_RESET_BTN);
  if (reading != lastBtnReading) {
    lastBtnChangeMs = nowMs;
    lastBtnReading = reading;
  }

  bool pressedEvent = false;
  if ((nowMs - lastBtnChangeMs) >= BTN_DEBOUNCE_MS) {
    if (reading != lastBtnStableState) {
      lastBtnStableState = reading;
      if (lastBtnStableState == LOW) {
        pressedEvent = true;
      }
    }
  }
  return pressedEvent;
}

bool halConsumeVibrationEvent(uint32_t nowMs) {
  bool pending = false;

  // קטע קריטי: כיבוי זמני של פסיקה בזמן קריאה ואיפוס של מידע משותף
  noInterrupts();
  pending = isrVibFlag;
  isrVibFlag = false;
  interrupts();

  if (!pending) {
    return false;
  }

  if ((nowMs - lastAcceptedVibMs) < VIB_DEBOUNCE_MS) {
    return false;
  }

  lastAcceptedVibMs = nowMs;
  return true;
}

