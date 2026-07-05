// LIFE LEECH POMODORO
// ESP32-C3 Super Mini
// ST7735S + TM1637 + MAX98357A + SPIFFS + 2 свитча

#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <TM1637Display.h>
#include <SPIFFS.h>
#include <ESP_I2S.h>
#include "sprites.h"

// Пины ST7735S 
#define TFT_SCK   4
#define TFT_SDA   6
#define TFT_AO    5
#define TFT_RES   7
#define TFT_CS    10

// Пины TM1637 
#define TM_CLK    21
#define TM_DIO    20

// Пины MAX98357A 
#define I2S_BCLK  1
#define I2S_LRC   0
#define I2S_DIN   2

// Свитчи 
#define BTN_START  3
#define BTN_RESET  9

// Настройки 
#define POMODORO_MINUTES  45
#define ANIM_FRAME_MS     120
#define RESET_WAV_COUNT   7

const char* RESET_WAVS[] = {
  "/reset_1.wav",
  "/reset_2.wav",
  "/reset_3.wav",
  "/reset_5.wav",
  "/reset_6.wav",
  "/reset_7.wav"
};

// Объекты
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_AO, TFT_SDA, TFT_SCK, TFT_RES);
TM1637Display   display(TM_CLK, TM_DIO);
I2SClass        i2s;

// Переменные таймера
int           pomodoroSeconds = POMODORO_MINUTES * 60;
unsigned long startTime       = 0;
unsigned long pausedElapsed   = 0;
bool          isRunning       = false;
bool          isFinished      = false;

// Переменные анимации
int           currentFrame  = 0;
unsigned long lastFrameTime = 0;

// Дебаунс кнопок
unsigned long lastBtn1  = 0;
unsigned long lastBtn2  = 0;
#define DEBOUNCE_MS 200   // тест 60

// Отрисовка фрейма
void drawFrame(int frameIndex) {
  const uint16_t* frameData = (const uint16_t*)pgm_read_ptr(&FRAMES[frameIndex]);

  tft.startWrite();
  tft.setAddrWindow(0, 0, FRAME_W, FRAME_H);

  uint16_t lineBuf[FRAME_W];
  for (int y = 0; y < FRAME_H; y++) {
    for (int x = 0; x < FRAME_W; x++) {
      lineBuf[x] = pgm_read_word(&frameData[y * FRAME_W + x]);
    }
    tft.writePixels(lineBuf, FRAME_W);
  }
  tft.endWrite();
}

// wav воспроизведение целиком (без прерываний)
// TODO если прерывыть звук отрисовкий, появляются щелчки



void playWav(const char* path) {
  File file = SPIFFS.open(path, "r");
  if (!file) return;

  //  chunk "data"
  uint8_t  hdr[4];
  uint32_t chunkSize;
  file.seek(12);
  while (file.position() < 200) {
    if (file.read(hdr, 4) < 4) break;
    if (file.read((uint8_t*)&chunkSize, 4) < 4) break;
    if (memcmp(hdr, "data", 4) == 0) break;
    file.seek(file.position() + chunkSize);
  }

  uint8_t buf[512];
  size_t  n;


while ((n = file.read(buf, sizeof(buf))) > 0) {
  int16_t* samples = (int16_t*)buf;
  int sampleCount = n / 2;
  for (int i = 0; i < sampleCount; i++) {
    samples[i] = samples[i] >> 2;  // 2 в 4 раза тише
  }
  i2s.write(buf, n);
}
    
   file.close();
}



// Обновление TM1637
void updateTimer(int remainingSecs) {
  int mins = remainingSecs / 60;
  int secs = remainingSecs % 60;
  display.showNumberDecEx(mins * 100 + secs, 0b01000000, true);
}

// Кнопки
void handleButtons() {
  unsigned long now = millis();

  // SW1 старт / пауза
  if (digitalRead(BTN_START) == LOW && (now - lastBtn1) > DEBOUNCE_MS) {
    lastBtn1 = now;
    //while (digitalRead(BTN_START) == LOW);

    if (isFinished) return;

    if (!isRunning) {
      startTime = millis() - pausedElapsed * 1000UL;
      isRunning = true;
      playWav("/start.wav");
      lastFrameTime = millis(); // сброс таймера анимации после звука
    } else {
      pausedElapsed = (millis() - startTime) / 1000;
      isRunning = false;
      playWav("/reset_0.wav");
      lastFrameTime = millis();
    }
  }

  // SW2 — сброс
  if (digitalRead(BTN_RESET) == LOW && (now - lastBtn2) > DEBOUNCE_MS) {
    lastBtn2 = now;
    //while (digitalRead(BTN_RESET) == LOW);

    isRunning     = false;
    isFinished    = false;
    pausedElapsed = 0;
    startTime     = 0;
    updateTimer(pomodoroSeconds);

    int idx = random(0, RESET_WAV_COUNT);
    playWav(RESET_WAVS[idx]);
    lastFrameTime = millis();
  }
}

// SETUP
void setup() {
  Serial.begin(115200);

  pinMode(BTN_START, INPUT_PULLUP);
  pinMode(BTN_RESET, INPUT_PULLUP);

  // I2S — первым
  i2s.setPins(I2S_BCLK, I2S_LRC, I2S_DIN);
  i2s.begin(I2S_MODE_STD, 22050, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);

  // SPIFFS
  SPIFFS.begin(true);

  // TFT
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(2);
  //tft.invertDisplay(true);
  tft.fillScreen(0x0000);

  // TM1637
  display.setBrightness(5);
  updateTimer(pomodoroSeconds);

  // Первый фрейм
  drawFrame(0);
  lastFrameTime = millis();

  randomSeed(esp_random());
}

// LOOP
void loop() {
  handleButtons();

  unsigned long now = millis();

  // Анимация — только когда НЕ играет звук 
  if (now - lastFrameTime >= ANIM_FRAME_MS) {
    lastFrameTime = now;
    currentFrame  = (currentFrame + 1) % FRAME_COUNT;
    drawFrame(currentFrame);
  }

  // Таймер
  if (isRunning && !isFinished) {
    int elapsed   = (int)((millis() - startTime) / 1000);
    int remaining = pomodoroSeconds - elapsed;

    if (remaining <= 0) {
      isRunning  = false;
      isFinished = true;
      updateTimer(0);
      playWav("/end.wav");
      lastFrameTime = millis();
      return;
    }

    updateTimer(remaining);
  }

  delay(50);
}
