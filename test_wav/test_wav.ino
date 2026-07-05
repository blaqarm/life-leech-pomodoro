// ТЕСТ — только воспроизведение start.wav по кругу
// Изолируем проблему со звуком

#include <SPIFFS.h>
#include <ESP_I2S.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>

#define TFT_SCK 4
#define TFT_SDA 6
#define TFT_AO  5
#define TFT_RES 7
#define TFT_CS  10

#define I2S_BCLK 1
#define I2S_LRC  0
#define I2S_DIN  2

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_AO, TFT_SDA, TFT_SCK, TFT_RES);
I2SClass i2s;

void showMsg(const char* msg, uint16_t color) {
  tft.fillScreen(0x0000);
  tft.setTextColor(color);
  tft.setTextSize(1);
  tft.setCursor(5, 20);
  tft.print(msg);
}

void setup() {
  // I2S первым
  i2s.setPins(I2S_BCLK, I2S_LRC, I2S_DIN);
  i2s.begin(I2S_MODE_STD, 22050, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);

  SPIFFS.begin(true);

  tft.initR(INITR_BLACKTAB);
  tft.setRotation(0);
  tft.fillScreen(0x0000);
}

void loop() {
  File file = SPIFFS.open("/start.wav", "r");

  if (!file) {
    showMsg("FILE NOT FOUND", 0xF800);
    delay(2000);
    return;
  }

  // Показываем размер файла
  char buf[40];
  snprintf(buf, sizeof(buf), "Size: %d bytes", (int)file.size());
  showMsg(buf, 0x07E0);
  delay(500);

  // Ищем chunk data
  uint8_t hdr[4];
  uint32_t chunkSize;
  file.seek(12);
  int dataPos = -1;
  while (file.position() < 200) {
    if (file.read(hdr, 4) < 4) break;
    if (file.read((uint8_t*)&chunkSize, 4) < 4) break;
    if (memcmp(hdr, "data", 4) == 0) {
      dataPos = file.position();
      break;
    }
    file.seek(file.position() + chunkSize);
  }

  snprintf(buf, sizeof(buf), "data at: %d", dataPos);
  tft.setCursor(5, 40);
  tft.setTextColor(dataPos > 0 ? 0x07E0 : 0xF800);
  tft.print(buf);
  delay(500);

  // Играем
  uint8_t audio[512];
  size_t n;
  while ((n = file.read(audio, sizeof(audio))) > 0) {
    i2s.write(audio, n);
  }
  file.close();

  tft.setCursor(5, 60);
  tft.setTextColor(0xFFFF);
  tft.print("Played. Wait 2s");
  delay(2000);
}
