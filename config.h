#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// --- פיני חומרה (עדכנו לפי החיווט הפיזי שלכן) ---
constexpr uint8_t PIN_VIBRATION_INT = 3;   // D3 - פסיקה חיצונית (FALLING) עם INPUT_PULLUP
constexpr uint8_t PIN_BUZZER        = 2;   // D2 - זמזם (אקטיבי HIGH/LOW)
constexpr uint8_t PIN_SERVO         = 9;   // D9 - PWM למנגנון נעילה (אם תפוס, הזיזו לפינה פנויה ועדכנו כאן)
constexpr uint8_t PIN_RESET_BTN     = 12;  // D12 - לחצן איפוס / נעילה (INPUT_PULLUP)
constexpr uint8_t PIN_LED_OPEN      = A0;  // A0 - לד ירוק (מצב פתוח)
constexpr uint8_t PIN_LED_LOCKED    = A1;  // A1 - לד אדום (מצב נעול / חסום)

constexpr uint8_t KEYPAD_ROWS = 4;
constexpr uint8_t KEYPAD_COLS = 4;

// דוגמה למיפוי 8 פינים למקלדת 4x4 - התאימו לפי החיווט בפועל
constexpr uint8_t KEYPAD_ROW_PINS[KEYPAD_ROWS] = {13, 11, 10, 8};
constexpr uint8_t KEYPAD_COL_PINS[KEYPAD_COLS] = {7, 6, 5, 4};

// --- הגדרות LCD ו-UART ---
constexpr uint8_t  LCD_I2C_ADDR     = 0x27;  // לרוב 0x27 או 0x3F
constexpr uint8_t  LCD_COLS         = 16;
constexpr uint8_t  LCD_ROWS         = 2;
constexpr uint32_t UART_BAUD_RATE   = 9600;
constexpr size_t   UART_MAX_LINE    = 31;    // גבול תווים לפקודת UART (ללא '\0')

// --- הגדרות קוד, אימות כפול וסרוו ---
constexpr uint8_t  CODE_LENGTH      = 4;
constexpr uint8_t  MAX_FAILED_TRIES = 3;
constexpr uint8_t  SERVO_ANGLE_LOCK = 0;
constexpr uint8_t  SERVO_ANGLE_OPEN = 90;

// --- זמני תזמון וסינון (מילישניות) ---
constexpr uint32_t VIB_DEBOUNCE_MS  = 300;
constexpr uint32_t BTN_DEBOUNCE_MS  = 50;
constexpr uint32_t AUTH_TIMEOUT_MS  = 15000;
constexpr uint32_t LOCKOUT_MS       = 10000;
constexpr uint32_t ERROR_RECOVER_MS = 2000;
constexpr uint32_t LCD_REFRESH_MS   = 250;
constexpr uint32_t STATUS_REPORT_MS = 5000;

// --- מסיכות ביטים לדגלי סטטוס וחומרה ---
constexpr uint8_t SYS_FLAG_LOCKED     = (1U << 0);
constexpr uint8_t SYS_FLAG_OPEN       = (1U << 1);
constexpr uint8_t SYS_FLAG_ALARM      = (1U << 2);
constexpr uint8_t SYS_FLAG_ERROR      = (1U << 3);
constexpr uint8_t SYS_FLAG_VIB_EVENT  = (1U << 4);

#endif