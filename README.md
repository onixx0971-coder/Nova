# Nova - an AI that writes Arduino code, running on your ESP32

Ask Nova for code and it **writes a complete, ready-to-compile Arduino sketch** for your ESP32 - no internet, no API key, no cloud. The whole "AI brain" runs on the chip.

> This is a **code-writing AI**, not a command interpreter. You say what you want ("make me a blink program"), Nova returns the full `.ino` code you can copy straight into the Arduino IDE.

## How the brain works

1. Nova cleans your sentence (lowercase, strip punctuation).
2. It detects what you're asking for by keyword + synonym matching: blink, servo, WiFi, button, fade, buzzer - and lets you **combine** them.
3. A small synthesis engine assembles a real sketch: `#include`s at the top, pin defines, helper functions, then `setup()` and `loop()` - deduplicated and merged into one valid file.

## What Nova can write

| You ask | Nova outputs |
|---|---|
| `blink led` | Blink sketch (GPIO 2) |
| `servo control` | Servo sweep sketch (GPIO 15, needs ESP32Servo lib) |
| `led on and off over wifi` | Web page with LED ON/OFF buttons |
| `led with button` | Button-toggle LED (GPIO 4) |
| `led fade` | PWM fade sketch (GPIO 4) |
| `buzzer beep` | Two-tone buzzer sketch (GPIO 4) |
| `blink and servo over wifi` | Combined sketch with all three |

## Setup

1. **Arduino IDE** + ESP32 support: **File > Preferences**, in "Additional boards manager URLs" add:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
   Then **Tools > Board > Boards Manager** > install **esp32 by Espressif Systems**.
2. Open `esp32-ai-codegen.ino`, pick **ESP32 Dev Module**, choose the COM port, upload.
3. Set your WiFi name/password at the top if you want web access:
   ```cpp
   const char* WIFI_SSID = "YOUR_WIFI_NAME";
   const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
   ```
   (No wiring needed - Nova only generates code. If WiFi fails, it starts its own hotspot `Nova-CodeAI`, password `12345678`.)

## Two ways to ask

### 1. Serial Monitor (115200 baud)
```
You: write me a program to blink the led
Nova: Detected: blink. Here is your Arduino code:
----------------------------------------
// Nova AI - generated Arduino sketch
...
----------------------------------------
```

### 2. Web page over WiFi
Open the IP shown in the Serial Monitor in any browser (or `http://192.168.4.1` in AP mode), type your request, hit **Generate**, and copy the code with one click.

## Good example requests

- `blink led`
- `make a servo sweep`
- `code to control a led on and off over wifi`
- `led with a button`
- `led fade`
- `buzzer beep`
- `blink and servo over wifi`
- `help`

## About the generated code

Each request produces a full, compilable sketch with sensible default pins:
- LED on GPIO 2, button on GPIO 4, servo on GPIO 15, buzzer on GPIO 4
- Servo code uses the standard `Servo.h` (works with the bundled ESP32 core or the ESP32Servo library)
- Fade/buzzer use `ledc` (works on all ESP32 core versions)

## Next steps

- Add more modules to the library in `buildCode()` (e.g. MQTT, DHT22 temperature, OLED display).
- Swap the template engine for a real cloud LLM (OpenAI/Claude) by replacing `buildCode()` with an HTTP call to the API - then Nova can write *anything*.
