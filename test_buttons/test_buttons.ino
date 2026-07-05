// тест какая кнопка залипла
// вывод состояния на дисплей

#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>

#define TFT_SCK   4
#define TFT_SDA   6
#define TFT_AO    5
#define TFT_RES   7
#define TFT_CS    10

#define BTN_START  3
#define BTN_RESET  9

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_AO, TFT_SDA, TFT_SCK, TFT_RES);

void setup() {
  pinMode(BTN_START, INPUT_PULLUP);
  pinMode(BTN_RESET, INPUT_PULLUP);

  tft.initR(INITR_BLACKTAB);
  tft.setRotation(0);
  tft.fillScreen(0x0000);
  tft.setTextColor(0xFFFF);
  tft.setTextSize(2);
}

void loop() {
  int s = digitalRead(BTN_START);
  int r = digitalRead(BTN_RESET);

  tft.fillScreen(0x0000);
  tft.setCursor(5, 20);
  tft.print("START:");
  tft.setCursor(5, 50);
  tft.setTextColor(s == HIGH ? 0x07E0 : 0xF800); // зелёный=норма красный=нажата
  tft.print(s == HIGH ? "OK(1)" : "PRESS(0)");

  tft.setTextColor(0xFFFF);
  tft.setCursor(5, 90);
  tft.print("RESET:");
  tft.setCursor(5, 120);
  tft.setTextColor(r == HIGH ? 0x07E0 : 0xF800);
  tft.print(r == HIGH ? "OK(1)" : "PRESS(0)");

  delay(200);
}
