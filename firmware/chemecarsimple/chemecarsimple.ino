#include <Wire.h>
#include <FastLED.h>

#define EZO_ADDRESS   112
#define LED_PIN       5
#define NUM_LEDS      12
#define BUTTON_PIN    7
#define OUTPUT_PIN    9

#define LED_TYPE      WS2812B
#define COLOR_ORDER   GRB
#define BRIGHTNESS    80  // reduced from 255 to stay within Arduino Micro 5 V LDO thermal limits

CRGB leds[NUM_LEDS];

char RGB_data[32];
byte code = 0;
byte in_char = 0;
byte i = 0;
int sensorDelay = 450;  // EZO-RGB 'r' command takes 400 ms

int r = 0, g = 0, b = 0;

bool timerRunning = false;
bool timerStopped = false;
bool lastButtonState = HIGH;

unsigned long startTime = 0;
unsigned long stopTime = 0;
unsigned long lastRainbowUpdate = 0;
uint8_t rainbowHue = 0;

unsigned long lastButtonChange = 0;

// counts consecutive valid readings below the stop thresholds
int lowReadingCount = 0;

void setup() {
  Serial.begin(9600);
  Wire.begin();

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(OUTPUT_PIN, OUTPUT);
  digitalWrite(OUTPUT_PIN, LOW);

  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);

  delay(1000);
  Serial.println("Press button to start sequence.");

  setRainbow();
  FastLED.show();
}

void loop() {
  handleButton();

  if (!timerRunning && !timerStopped) {
    updateRainbowAnimation();
  }

  if (timerRunning && !timerStopped) {
    if (!readRGBSensor()) {
      return;
    }

    float elapsedSeconds = (millis() - startTime) / 1000.0;

    Serial.print("Timer: ");
    Serial.print(elapsedSeconds, 2);
    Serial.print(" s | RGB: ");
    Serial.print(r);
    Serial.print(", ");
    Serial.print(g);
    Serial.print(", ");
    Serial.print(b);

    if (r < 12 && g < 8 && b < 5) {
      lowReadingCount++;
      Serial.print(" | low count: ");
      Serial.println(lowReadingCount);
    } else {
      lowReadingCount = 0;
      Serial.println();
    }

    if (lowReadingCount >= 2) {
      stopTime = millis();
      timerRunning = false;
      timerStopped = true;

      digitalWrite(OUTPUT_PIN, LOW);

      Serial.println("STOP CONDITION MET (2 LOW READINGS IN A ROW)");

      float finalSeconds = (stopTime - startTime) / 1000.0;
      Serial.print("Final time: ");
      Serial.print(finalSeconds, 2);
      Serial.println(" s");

      setSolidColor(CRGB::Red);
      FastLED.show();
    }
  }

  if (timerStopped) {
    float finalSeconds = (stopTime - startTime) / 1000.0;

    Serial.print("Stopped | Final time: ");
    Serial.print(finalSeconds, 2);
    Serial.print(" s | RGB: ");
    Serial.print(r);
    Serial.print(", ");
    Serial.print(g);
    Serial.print(", ");
    Serial.println(b);

    delay(500);
  }
}

void handleButton() {
  bool buttonState = digitalRead(BUTTON_PIN);
  unsigned long now = millis();

  if (lastButtonState == HIGH && buttonState == LOW && (now - lastButtonChange) >= 30) {
    lastButtonChange = now;
    if (!timerRunning && !timerStopped) {
      Serial.println("Button pressed.");
      Serial.println("Pulsing green for 3 seconds before start...");

      pulseColor(CRGB::Green, 3000, 8);

      setSolidColor(CRGB::Green);
      FastLED.show();

      startTime = millis();
      timerRunning = true;
      lowReadingCount = 0;   // reset safety counter on start
      digitalWrite(OUTPUT_PIN, HIGH);

      Serial.println("Timer started.");
    }
  } else if (buttonState != lastButtonState) {
    lastButtonChange = now;
  }

  lastButtonState = buttonState;
}

bool readRGBSensor() {
  Wire.beginTransmission(EZO_ADDRESS);
  Wire.write("r");
  Wire.endTransmission();

  delay(sensorDelay);

  memset(RGB_data, 0, sizeof(RGB_data));
  i = 0;

  Wire.requestFrom(EZO_ADDRESS, 32, 1);

  if (Wire.available()) {
    code = Wire.read();
  } else {
    Serial.println("No response from sensor");
    delay(200);
    return false;
  }

  bool valid = false;

  switch (code) {
    case 1:
      while (Wire.available()) {
        in_char = Wire.read();
        RGB_data[i] = in_char;
        i++;
        if (in_char == 0 || i >= sizeof(RGB_data) - 1) {
          break;
        }
      }

      if (sscanf(RGB_data, "%d,%d,%d", &r, &g, &b) == 3) {
        valid = true;
      } else {
        Serial.print("Malformed sensor payload: ");
        Serial.println(RGB_data);
      }
      break;

    case 2:
      Serial.println("Sensor read failed");
      break;

    case 254:
      Serial.println("Sensor pending");
      break;

    case 255:
      Serial.println("Sensor no data");
      break;

    default:
      Serial.print("Unknown response code: ");
      Serial.println(code);
      break;
  }

  delay(200);
  return valid;
}

void setSolidColor(CRGB color) {
  for (int j = 0; j < NUM_LEDS; j++) {
    leds[j] = color;
  }
}

void setRainbow() {
  for (int j = 0; j < NUM_LEDS; j++) {
    leds[j] = CHSV(rainbowHue + j * 10, 255, 255);
  }
}

void updateRainbowAnimation() {
  if (millis() - lastRainbowUpdate > 30) {
    lastRainbowUpdate = millis();
    rainbowHue++;
    setRainbow();
    FastLED.show();
  }
}

void pulseColor(CRGB color, unsigned long durationMs, int stepDelay) {
  unsigned long pulseStart = millis();

  while (millis() - pulseStart < durationMs) {
    for (int level = 0; level <= 255; level += 5) {
      fillPulseColor(color, level);
      FastLED.show();
      delay(stepDelay);
      if (millis() - pulseStart >= durationMs) return;
    }

    for (int level = 255; level >= 0; level -= 5) {
      fillPulseColor(color, level);
      FastLED.show();
      delay(stepDelay);
      if (millis() - pulseStart >= durationMs) return;
    }
  }
}

void fillPulseColor(CRGB color, uint8_t level) {
  CRGB scaled = color;
  scaled.nscale8_video(level);

  for (int j = 0; j < NUM_LEDS; j++) {
    leds[j] = scaled;
  }
}