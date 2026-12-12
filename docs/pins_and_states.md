# מיפוי פינים, מצבים ותרחישי בדיקה

## מיפוי פינים עיקרי
- LCD1602 (I2C): `A4` (SDA), `A5` (SCL), `5V`, `GND`
- Vibration Switch: `D3` (`INPUT_PULLUP`, פסיקת `FALLING`)
- Buzzer: `D2`
- Keypad 4x4: שורות `4, 5, 6, 7`, עמודות `8, 10, 11, 13`
- Servo: `D9`
- Reset Button: `D12` (`INPUT_PULLUP`)
- LED Open / LED Locked: `A0` / `A1` (דרך נגדי `220Ω`)

## מצבי מערכת
- `LOCKED`, `ENTERING_CODE`, `WAIT_2FA`, `OPEN`, `LOCKED_OUT`, `ERROR`

## תרחישי בדיקה (למילוי תוצאות צפויות ובפועל)
1. פעולה תקינה (`1234` + `AUTH:9999`) ומעבר ל-`OPEN` וחזרה ל-`LOCKED`.
2. תגובה לקלט בזמן רענון LCD ודיווח UART מחזורי.
3. פקודת `SET_CODE:4321` ודחיית פקודה שגויה / קלט ארוך (`ERR:INPUT_TOO_LONG`).
4. תרחיש תקלה/רטט במצב נעול (`ALERT:VIBRATION` -> `LOCKED_OUT`) והתאוששות.
5. מדידת זמן תגובה ללחיצה/שינוי מצב והשוואה ליעד.