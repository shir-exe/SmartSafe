
#include "safe_logic.h"
#include "hal_safe.h"

namespace {
  SafeState currentState = STATE_LOCKED;
  uint8_t statusFlags = SYS_FLAG_LOCKED;

  char accessCode[CODE_LENGTH + 1] = "1234";
  char authToken[CODE_LENGTH + 1] = "9999";
  char enteredBuf[CODE_LENGTH + 1] = "";
  uint8_t enteredLen = 0;

  uint8_t failedAttempts = 0;
  uint32_t stateEnteredMs = 0;
  uint32_t lastLcdTickMs = 0;
  uint32_t lastReportTickMs = 0;

  char uartLineBuf[UART_MAX_LINE + 1] = "";
  size_t uartLineLen = 0;
  bool uartLineOverflow = false;

  const char* stateToStr(SafeState s) {
    switch (s) {
      case STATE_LOCKED:        return "LOCKED";
      case STATE_ENTERING_CODE: return "ENTERING_CODE";
      case STATE_WAIT_2FA:      return "WAIT_2FA";
      case STATE_OPEN:          return "OPEN";
      case STATE_LOCKED_OUT:    return "LOCKED_OUT";
      case STATE_ERROR:         return "ERROR";
      default:                  return "UNKNOWN";
    }
  }

  void clearEnteredCode(void) {
    enteredLen = 0;
    enteredBuf[0] = '\0';
  }

  void enterState(SafeState nextState, uint32_t nowMs) {
    currentState = nextState;
    stateEnteredMs = nowMs;

    statusFlags &= ~(SYS_FLAG_LOCKED | SYS_FLAG_OPEN | SYS_FLAG_ALARM | SYS_FLAG_ERROR);

    switch (currentState) {
      case STATE_LOCKED:
      case STATE_ENTERING_CODE:
      case STATE_WAIT_2FA:
        statusFlags |= SYS_FLAG_LOCKED;
        halSetAlarm(false);
        halSetLockMechanism(true);
        break;

      case STATE_OPEN:
        statusFlags |= SYS_FLAG_OPEN;
        halSetAlarm(false);
        halSetLockMechanism(false);
        clearEnteredCode();
        failedAttempts = 0;
        break;

      case STATE_LOCKED_OUT:
        statusFlags |= (SYS_FLAG_LOCKED | SYS_FLAG_ALARM);
        halSetLockMechanism(true);
        halSetAlarm(true);
        clearEnteredCode();
        break;

      case STATE_ERROR:
        statusFlags |= (SYS_FLAG_LOCKED | SYS_FLAG_ERROR);
        halSetAlarm(false);
        clearEnteredCode();
        break;
    }

    halApplyStatusLeds(statusFlags);

    Serial.print(F("STATE:"));
    Serial.println(stateToStr(currentState));
  }

  bool isValidDigits(const char* str, size_t expectedLen) {
    if (strlen(str) != expectedLen) {
      return false;
    }

    for (size_t i = 0; i < expectedLen; i++) {
      if (str[i] < '0' || str[i] > '9') {
        return false;
      }
    }

    return true;
  }

  void handleUartCommand(const char* cmd, uint32_t nowMs) {

    // פקודת אימות כפול: AUTH:9999
    if (strncmp(cmd, "AUTH:", 5) == 0) {
      const char* token = cmd + 5;

      if ((currentState == STATE_WAIT_2FA) &&
          isValidDigits(token, CODE_LENGTH)) {

        if (strcmp(token, authToken) == 0) {
          Serial.println(F("2FA:OK"));
          enterState(STATE_OPEN, nowMs);
          return;
        }
      }

      failedAttempts++;
      Serial.println(F("2FA:FAIL"));

      if (failedAttempts >= MAX_FAILED_TRIES) {
        enterState(STATE_LOCKED_OUT, nowMs);
      } else {
        enterState(STATE_LOCKED, nowMs);
      }

      return;
    }

    // פקודת שינוי קוד ראשי: SET_CODE:4321
    if (strncmp(cmd, "SET_CODE:", 9) == 0) {
      const char* newCode = cmd + 9;

      if (isValidDigits(newCode, CODE_LENGTH)) {
        strncpy(accessCode, newCode, CODE_LENGTH);
        accessCode[CODE_LENGTH] = '\0';

        Serial.println(F("CODE:UPDATED"));
        return;
      }

      Serial.println(F("ERR:BAD_CODE"));
      enterState(STATE_ERROR, nowMs);
      return;
    }

    // פקודת נעילה מרחוק: LOCK
    if (strcmp(cmd, "LOCK") == 0) {
      failedAttempts = 0;
      enterState(STATE_LOCKED, nowMs);
      return;
    }

    Serial.println(F("ERR:BAD_CMD"));
    enterState(STATE_ERROR, nowMs);
  }

  void pollUart(uint32_t nowMs) {
    while (Serial.available() > 0) {
      char c = (char)Serial.read();

      if (c == '\r') {
        continue;
      }

      if (c == '\n') {
        uartLineBuf[uartLineLen] = '\0';

        bool hadOverflow = uartLineOverflow;
        size_t lineLen = uartLineLen;

        if (hadOverflow) {
          Serial.println(F("ERR:INPUT_TOO_LONG"));
          enterState(STATE_ERROR, nowMs);
        }
        else if (lineLen > 0) {
          // התיקון: קודם מעבדים את הפקודה ורק אחר כך מאפסים את הבאפר
          handleUartCommand(uartLineBuf, nowMs);
        }

        // איפוס הבאפר לאחר סיום העיבוד
        uartLineLen = 0;
        uartLineOverflow = false;
        uartLineBuf[0] = '\0';

        continue;
      }

      if (uartLineLen < UART_MAX_LINE) {
        uartLineBuf[uartLineLen++] = c;
      } else {
        uartLineOverflow = true;
      }
    }
  }

  void updateDisplay(uint32_t nowMs) {
    if ((nowMs - lastLcdTickMs) < LCD_REFRESH_MS) {
      return;
    }

    lastLcdTickMs = nowMs;

    char line2[LCD_COLS + 1] = "";

    switch (currentState) {
      case STATE_LOCKED:
        halLcdShow("SAFE: LOCKED", "PRESS KEY / UART");
        break;

      case STATE_ENTERING_CODE:
        for (uint8_t i = 0; i < enteredLen && i < CODE_LENGTH; i++) {
          line2[i] = '*';
        }

        line2[enteredLen] = '\0';
        halLcdShow("ENTER CODE:", line2);
        break;

      case STATE_WAIT_2FA:
        halLcdShow("CODE OK - 2FA", "SEND AUTH:XXXX");
        break;

      case STATE_OPEN:
        halLcdShow("SAFE: OPEN", "BTN/LOCK TO CLOSE");
        break;

      case STATE_LOCKED_OUT:
        halLcdShow("ALARM: LOCKEDOUT", "WAIT / RESET");
        break;

      case STATE_ERROR:
        halLcdShow("ERROR: UART/BUF", "RECOVERING...");
        break;
    }
  }
}

void safeLogicInit(void) {
  Serial.begin(UART_BAUD_RATE);
  halInit();
  enterState(STATE_LOCKED, millis());
}

void safeLogicTick(uint32_t nowMs) {
  pollUart(nowMs);

  // בדיקת אירוע רטט מהפסיקה כשהמערכת נעולה
  if (halConsumeVibrationEvent(nowMs)) {
    if (currentState == STATE_LOCKED ||
        currentState == STATE_ENTERING_CODE ||
        currentState == STATE_WAIT_2FA) {

      Serial.println(F("ALERT:VIBRATION"));
      enterState(STATE_LOCKED_OUT, nowMs);
    }
  }

  // לחצן איפוס / נעילה
  if (halReadResetButtonDebounced(nowMs)) {
    failedAttempts = 0;
    enterState(STATE_LOCKED, nowMs);
  }

  // קליטת מקשים מה-Keypad
  char key = halReadKeypadKey();

  if (key != SAFE_NO_KEY) {

    if (currentState == STATE_LOCKED) {
      clearEnteredCode();
      enterState(STATE_ENTERING_CODE, nowMs);

      Serial.print(F("KEY:"));
      Serial.println(key);
    }

    if (currentState == STATE_ENTERING_CODE) {

      if (key == '*') {
        clearEnteredCode();
        enterState(STATE_LOCKED, nowMs);

      } else if (key >= '0' && key <= '9') {

        if (enteredLen < CODE_LENGTH) {
          enteredBuf[enteredLen++] = key;
          enteredBuf[enteredLen] = '\0';
        }

        if (enteredLen == CODE_LENGTH) {

          if (strcmp(enteredBuf, accessCode) == 0) {
            clearEnteredCode();

            Serial.println(F("CODE:OK -> 2FA"));
            enterState(STATE_WAIT_2FA, nowMs);

          } else {
            failedAttempts++;
            clearEnteredCode();

            Serial.println(F("CODE:WRONG"));

            if (failedAttempts >= MAX_FAILED_TRIES) {
              enterState(STATE_LOCKED_OUT, nowMs);
            } else {
              enterState(STATE_LOCKED, nowMs);
            }
          }
        }
      }
    }
  }

  // מעברי זמן (timeouts והתאוששות)
  if (currentState == STATE_WAIT_2FA &&
      ((nowMs - stateEnteredMs) >= AUTH_TIMEOUT_MS)) {

    Serial.println(F("2FA:TIMEOUT"));
    enterState(STATE_LOCKED, nowMs);

  } else if (currentState == STATE_LOCKED_OUT &&
             ((nowMs - stateEnteredMs) >= LOCKOUT_MS)) {

    failedAttempts = 0;

    Serial.println(F("LOCKOUT:CLEARED"));
    enterState(STATE_LOCKED, nowMs);

  } else if (currentState == STATE_ERROR &&
             ((nowMs - stateEnteredMs) >= ERROR_RECOVER_MS)) {

    Serial.println(F("ERROR:RECOVERED"));
    enterState(STATE_LOCKED, nowMs);
  }

  updateDisplay(nowMs);

  // דיווח סטטוס מחזורי ב-UART
  if ((nowMs - lastReportTickMs) >= STATUS_REPORT_MS) {
    lastReportTickMs = nowMs;

    Serial.print(F("STATUS:"));
    Serial.print(stateToStr(currentState));
    Serial.print(F(",FAILS:"));
    Serial.println(failedAttempts);
  }
}
