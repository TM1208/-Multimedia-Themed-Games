// Arduino UNO R4 WiFi 賽車控制器（透過 USB 序列埠連接網頁）
// 函式庫：LiquidCrystal I2C（Frank de Brabander）
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);   // 沒顯示文字可改成 0x3F

const int PIN_X = A0, PIN_Y = A1;
const int PIN_SWITCH = 2, PIN_BUTTON = 3;   // 另一腳接 GND
const bool FLIP_X = false;   // 左右相反就改 true
const bool FLIP_Y = true;    // 前後相反就改 false

int centerX, centerY;
unsigned long lastSend = 0;
char line[48];
int len = 0;

int readAxis(int pin, int center, bool flip) {
  int v = analogRead(pin) - center;
  if (abs(v) < 60) return 0;               // 中央死區
  v = constrain(v * 100L / 480, -100, 100);
  return flip ? -v : v;
}

void showLine(int row, const char *s) {
  lcd.setCursor(0, row);
  for (int i = 0; i < 16; i++) {
    char c = *s ? *s++ : ' ';
    lcd.write(c == '#' ? (uint8_t)255 : (uint8_t)c);   // # 顯示為實心油量格
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_SWITCH, INPUT_PULLUP);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  lcd.init();
  lcd.backlight();
  showLine(0, "Arduino Racing");
  showLine(1, "Connect web page");
  delay(500);
  centerX = analogRead(PIN_X);   // 開機時請勿碰搖桿
  centerY = analogRead(PIN_Y);
}

void loop() {
  // 傳送：D,左右,油門,開關,按鈕
  if (millis() - lastSend >= 30) {
    lastSend = millis();
    Serial.print("D,");
    Serial.print(readAxis(PIN_X, centerX, FLIP_X));
    Serial.print(',');
    Serial.print(readAxis(PIN_Y, centerY, FLIP_Y));
    Serial.print(',');
    Serial.print(digitalRead(PIN_SWITCH) == LOW);
    Serial.print(',');
    Serial.println(digitalRead(PIN_BUTTON) == LOW);
  }

  // 接收：L|第一行|第二行
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') {
      line[len] = '\0';
      len = 0;
      if (strncmp(line, "L|", 2) == 0) {
        char *second = strchr(line + 2, '|');
        if (second) {
          *second = '\0';
          showLine(0, line + 2);
          showLine(1, second + 1);
        }
      }
    } else if (len < (int)sizeof(line) - 1) {
      line[len++] = c;
    }
  }
}
