# כספת חכמה עם קוד ואימות כפול (Smart Safe)

פרויקט גמר במערכות Embedded על בסיס לוח תואם Arduino Uno (Freenove Control Board), הכולל מכונת מצבים, שכבת HAL, פסיקות עם מניעת רעשים וגישה אטומית למידע משותף, אימות כפול ושליטה/דיווח ב-UART[cite: 2, 12].

## חברות הצוות
- [שם חברת צוות 1]
- [שם חברת צוות 2]

## רכיבים וספריות
- **חומרה:** Freenove Control Board, Keypad 4x4, LCD1602 (I2C), Servo Motor, Buzzer, Vibration Switch, Push Button, נורות LED (ירוקה ואדומה) ונגדי הגבלת זרם.
- **ספריות:** `Keypad`, `LiquidCrystal_I2C`, `Wire`.

## בנייה, העלאה והפעלה
1. פותחים את `SmartSafe/SmartSafe.ino` ב-Arduino IDE.
2. בוחרים בלוח המתאים (`Arduino Uno`) ובפורט ה-USB.
3. מקמפלים ומעלים את הקוד, ופותחים `Serial Monitor` במהירות `9600` (עם `Newline`).