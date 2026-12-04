#include <Arduino.h>
#include <Wire.h>
#include <PCA9557.h>
#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>

#define TFT_BL 2
#define ARDUINO_RX 38

PCA9557 Out;

// Separate UART for Arduino communication
HardwareSerial ArduinoSerial(1);

bool lcdReady = false;
float current = 0.0;

// ==========================================
// LCD HARDWARE CONFIGURATION
// ==========================================

class LGFX : public lgfx::LGFX_Device {
public:
  lgfx::Bus_RGB _bus;
  lgfx::Panel_RGB _panel;

  LGFX() {
    {
      auto cfg = _bus.config();
      cfg.panel = &_panel;

      // Blue pins
      cfg.pin_d0 = 15;
      cfg.pin_d1 = 7;
      cfg.pin_d2 = 6;
      cfg.pin_d3 = 5;
      cfg.pin_d4 = 4;

      // Green pins
      cfg.pin_d5 = 9;
      cfg.pin_d6 = 46;
      cfg.pin_d7 = 3;
      cfg.pin_d8 = 8;
      cfg.pin_d9 = 16;
      cfg.pin_d10 = 1;

      // Red pins
      cfg.pin_d11 = 14;
      cfg.pin_d12 = 21;
      cfg.pin_d13 = 47;
      cfg.pin_d14 = 48;
      cfg.pin_d15 = 45;

      // LCD control pins
      cfg.pin_henable = 41;
      cfg.pin_vsync = 40;
      cfg.pin_hsync = 39;
      cfg.pin_pclk = 0;

      // Display timing
      cfg.freq_write = 15000000;

      cfg.hsync_polarity = 0;
      cfg.hsync_front_porch = 40;
      cfg.hsync_pulse_width = 48;
      cfg.hsync_back_porch = 40;

      cfg.vsync_polarity = 0;
      cfg.vsync_front_porch = 1;
      cfg.vsync_pulse_width = 31;
      cfg.vsync_back_porch = 13;

      cfg.pclk_active_neg = 1;
      cfg.de_idle_high = 0;
      cfg.pclk_idle_high = 0;

      _bus.config(cfg);
    }

    {
      auto cfg = _panel.config();

      cfg.memory_width = 800;
      cfg.memory_height = 480;
      cfg.panel_width = 800;
      cfg.panel_height = 480;

      cfg.offset_x = 0;
      cfg.offset_y = 0;

      _panel.config(cfg);
    }

    _panel.setBus(&_bus);
    setPanel(&_panel);
  }
};

LGFX lcd;

// ==========================================
// SETUP
// ==========================================

void setup() {

  // Communication with computer
  Serial.begin(115200);

  delay(1000);

  Serial.println("Starting ESP32...");

  // Check PSRAM
  Serial.print("PSRAM detected: ");
  Serial.println(psramFound() ? "YES" : "NO");

  // Initialize I2C
  Wire.begin(19, 20);

  // Initialize PCA9557
  Wire.beginTransmission(0x18);
  int error = Wire.endTransmission();

  if (error == 0) {

    Out.reset();
    Out.setMode(IO_OUTPUT);
    Out.setState(IO0, IO_LOW);
    Out.setState(IO1, IO_LOW);

    delay(20);

    Out.setState(IO0, IO_HIGH);

    delay(100);

    Out.setMode(IO1, IO_INPUT);
  }

  // Initialize LCD
  lcdReady = lcd.begin();

  if (!lcdReady) {
    Serial.println("LCD initialization FAILED!");
    return;
  }

  Serial.println("LCD initialization successful!");

  // Enable backlight
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);

  // Initialize separate Arduino UART
  ArduinoSerial.begin(9600, SERIAL_8N1,
                      ARDUINO_RX, -1);

  ArduinoSerial.setTimeout(100);

  Serial.println("UART receiver initialized.");
  Serial.println("Listening on GPIO 38.");

  // Draw initial screen
  lcd.fillScreen(TFT_BLACK);

  lcd.setTextColor(TFT_WHITE);
  lcd.setTextSize(4);
  lcd.setCursor(50, 50);
  lcd.println("Battery Current");

  // Separator
  lcd.drawFastHLine(50, 110, 700, TFT_WHITE);

  // Initial status
  lcd.setTextSize(3);
  lcd.setCursor(50, 200);
  lcd.println("Waiting for data...");

  Serial.println("Waiting for Arduino data...");
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  if (!lcdReady) {
    delay(1000);
    return;
  }

  // Check for incoming data on GPIO 38
  if (ArduinoSerial.available() > 0) {

    String received =
        ArduinoSerial.readStringUntil('\n');

    received.trim();

    // Print received data to computer
    Serial.print("Received from Arduino: ");
    Serial.println(received);

    if (received.length() > 0) {

      char *end;
      float value = strtof(received.c_str(), &end);

      // Verify that the data is numerical
      if (end != received.c_str() &&
          *end == '\0' &&
          isfinite(value)) {

        current = value;

        // Clear previous measurement
        lcd.fillRect(0, 150, 800, 250, TFT_BLACK);

        // Display current measurement
        lcd.setTextColor(TFT_GREEN);
        lcd.setTextSize(8);
        lcd.setCursor(50, 200);

        lcd.print(current, 2);
        lcd.print(" A");

        // Display communication status
        lcd.setTextColor(TFT_WHITE);
        lcd.setTextSize(2);
        lcd.setCursor(50, 420);
        lcd.println("Receiving Arduino data");

      } else {

        Serial.println("Invalid numerical data.");

      }
    }
  }
}