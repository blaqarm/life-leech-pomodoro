# Life Leech Pomodoro 💀⏱️

DIY pomodoro timer built on ESP32-C3 Super Mini, featuring animated sprites of the Life Leech weapon from Blood (1997) and sound effects from the game.

The skull on the staff animates while you work. When the timer runs out, the death sound plays. Hit reset and a random Blood sound effect fires off.

![Life Leech Pomodoro](lifeleechpomodoro.png)

## Demo

[![Life Leech Pomodoro Demo](https://img.youtube.com/vi/psGICdMZLWc/hqdefault.jpg)](https://youtube.com/shorts/psGICdMZLWc)
_Click to watch the demo on YouTube_

## How It Works

- Press **Start** — timer begins, Life Leech skull animates on the TFT display, start sound plays
- Press **Pause** — timer pauses, pause sound plays
- Press **Reset** — timer resets to 25 minutes, a random sound effect plays
- Timer hits **00:00** — end sound plays, animation continues

The 7-segment display (TM1637) shows the remaining time in MM:SS format while the TFT display runs the sprite animation independently.

## Hardware

| Component                  | Purpose                       |
| -------------------------- | ----------------------------- |
| ESP32-C3 Super Mini        | Microcontroller               |
| ST7735S 1.8" TFT (128×160) | Life Leech sprite animation   |
| TM1637 4-digit 7-segment   | Timer display MM:SS           |
| MAX98357A I2S DAC          | Audio amplifier               |
| 8Ω speaker                 | Sound output                  |
| 2× mechanical switches     | Start/Pause and Reset buttons |
| USB-C cable                | Power supply                  |

## Wiring

### ST7735S → ESP32-C3

| ST7735S Pin | ESP32 Pin | Side / Position     |
| ----------- | --------- | ------------------- |
| VCC         | 3V3       | left, 3rd from top  |
| GND         | GND       | left, 2nd from top  |
| LED         | 3V3       | same as VCC         |
| SCK         | GPIO4     | left, 4th from top  |
| SDA         | GPIO6     | right, 2nd from top |
| AO (DC)     | GPIO5     | right, 1st from top |
| RES         | GPIO7     | right, 3rd from top |
| CS          | GPIO10    | right, 6th from top |

### TM1637 → ESP32-C3

| TM1637 Pin | ESP32 Pin | Side / Position     |
| ---------- | --------- | ------------------- |
| VCC        | 3V3       | left, 3rd from top  |
| GND        | GND       | left, 2nd from top  |
| CLK        | GPIO21    | right, 8th from top |
| DIO        | GPIO20    | right, 7th from top |

### MAX98357A → ESP32-C3

| MAX98357A Pin | ESP32 Pin     | Side / Position    |
| ------------- | ------------- | ------------------ |
| VIN           | 5V            | left, 1st from top |
| GND           | GND           | left, 2nd from top |
| BCLK          | GPIO1         | left, 7th from top |
| LRC           | GPIO0         | left, 8th from top |
| DIN           | GPIO2         | left, 6th from top |
| GAIN          | not connected | —                  |
| SD            | not connected | —                  |
| OUT+ / OUT−   | speaker       | —                  |

### Switches → ESP32-C3

| Switch            | Contact 1          | Contact 2 |
| ----------------- | ------------------ | --------- |
| SW1 (Start/Pause) | GPIO3 (left, 5th)  | GND       |
| SW2 (Reset)       | GPIO9 (right, 5th) | GND       |

No external pull-up resistors needed — `INPUT_PULLUP` is used in code.

### Power Bus

All GND wires solder to one point. All 3V3 wires (ST7735S VCC, ST7735S LED, TM1637 VCC) solder to one point.

## Software Setup

### Prerequisites (Arch Linux)

```bash
sudo pacman -S esptool
yay -S mkspiffs

# Install arduino-cli
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | sh
echo 'export PATH=$PATH:$HOME/bin' >> ~/.zshrc
source ~/.zshrc

# Add ESP32 board support
arduino-cli config init
arduino-cli config add board_manager.additional_urls \
  https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32

# Install libraries
arduino-cli lib install "Adafruit ST7735 and ST7789 Library"
arduino-cli lib install "Adafruit GFX Library"
arduino-cli lib install "TM1637"
```

### Preparing Sprites

Extract Life Leech animation frames from Blood game assets. Each frame should be a separate PNG file named `frame_0.png` through `frame_6.png`.

Convert sprites to C header:

```bash
python3 convert_sprites.py
cp sprites.h life_leach_pomodoro/
```

### Preparing Audio

WAV files must be 22050Hz, 16-bit, mono PCM:

```bash
ffmpeg -i original.wav -ar 22050 -ac 1 -acodec pcm_s16le output.wav
```

Required files in `data/` directory:

- `start.wav` — plays on start and pause
- `end.wav` — plays when timer reaches 00:00
- `reset_0.wav` through `reset_7.wav` — random sound on reset (skip reset_4 if missing)

### Building and Flashing

```bash
# Compile
arduino-cli compile --fqbn esp32:esp32:esp32c3 life_leach_pomodoro

# Flash firmware
sudo chmod 666 /dev/ttyACM0
arduino-cli upload -p /dev/ttyACM0 --fqbn esp32:esp32:esp32c3 life_leach_pomodoro

# Create and flash SPIFFS image with WAV files
~/.arduino15/packages/esp32/tools/mkspiffs/0.2.3/mkspiffs \
  -c data/ -s 0x160000 spiffs.bin
esptool --chip esp32c3 --port /dev/ttyACM0 write-flash 0x290000 spiffs.bin
```

### Volume Control

In `playWav()`, adjust the bit shift value:

```cpp
samples[i] = samples[i] >> 2;  // >> 1 = half, >> 2 = quarter, >> 3 = eighth
```

## Project Structure

```
life_leach_pomodoro/
├── life_leach_pomodoro/
│   ├── life_leach_pomodoro.ino
│   └── sprites.h
├── data/
│   ├── start.wav
│   ├── end.wav
│   ├── reset_0.wav
│   └── ...
├── convert_sprites.py
└── README.md
```

## Troubleshooting

**ESP32 keeps disconnecting/reconnecting:** Hold BOOT button, plug USB, release BOOT, then `esptool --chip esp32c3 --port /dev/ttyACM0 erase-flash`

**Permission denied on /dev/ttyACM0:** `sudo chmod 666 /dev/ttyACM0` or add udev rule:

```bash
echo 'SUBSYSTEM=="tty", ATTRS{idVendor}=="303a", ATTRS{idProduct}=="1001", MODE="0666"' | sudo tee /etc/udev/rules.d/99-esp32.rules
```

**Display colors inverted:** Toggle `tft.invertDisplay(true/false)` in setup

**Port number keeps changing (ttyACM0 → ttyACM1 → ...):** Check current port with `ls /dev/ttyACM*`

**Audio clicks/pops:** Don't update display animation during WAV playback — sound must play uninterrupted

## Credits

- **Blood** (1997)
- Built with Arduino framework on ESP32-C3

## License

MIT
