#include "Backlights.h"
#include <math.h>

boolean Backlights::backlightState = false;
byte Backlights::backlightHue = 128;
byte Backlights::backlightSaturation = 255;
byte Backlights::backlightBrightness = 255;
#if (NUM_LEDS > 6)
byte Backlights::underlightHue = 128;
byte Backlights::underlightSaturation = 128;
byte Backlights::underlightBrightness = 128;
#endif

// The web UI limits the speed to 1-20 but MQTT can send anything, and 21 would make
// rainbow and aurora divide by zero
static uint8_t getSpeed() {
  return constrain(Backlights::getBreathPerMin().value, 1, 20);
}

void Backlights::begin()  {
  pixels.Begin(); // This initializes the NeoPixel library.
  pixels.Show();
}

// The notification being shown, see notify(). notifyMs is 0 when there's none. Set by other tasks,
// so only touched inside the critical section.
static portMUX_TYPE notifyMux = portMUX_INITIALIZER_UNLOCKED;
static uint8_t notifyRgb[3];
static uint8_t notifyEffect = 0;
static uint8_t notifyBrightness = 255;
static uint32_t notifyStart = 0;
static uint32_t notifyMs = 0;

#define NOTIFY_MAX_MS (600UL * 1000)  // 10 minutes at most
#define NOTIFY_FLASH_MS 500           // One flash: on for half, off for half
#define NOTIFY_PULSE_MS 1500          // One pulse: up and down again

void Backlights::notify(uint8_t r, uint8_t g, uint8_t b, notify_effect effect, uint32_t ms, uint8_t brightness) {
  if (ms > NOTIFY_MAX_MS) {
    ms = NOTIFY_MAX_MS;
  }
  portENTER_CRITICAL(&notifyMux);
  notifyRgb[0] = r;
  notifyRgb[1] = g;
  notifyRgb[2] = b;
  notifyEffect = effect;
  notifyBrightness = brightness;
  notifyStart = millis();
  notifyMs = ms;
  portEXIT_CRITICAL(&notifyMux);
}

void Backlights::stopNotify() {
  portENTER_CRITICAL(&notifyMux);
  notifyMs = 0;
  portEXIT_CRITICAL(&notifyMux);
}

bool Backlights::notifyCommand(const char *command) {
  char effectName[8] = "";
  char colour[8] = "";
  int seconds = 10;
  int brightness = 255;

  while (*command == ' ') {
    command++;
  }
  if (*command == 0 || strcasecmp(command, "stop") == 0 || strcasecmp(command, "off") == 0) {
    stopNotify();
    return true;
  }

  int count = sscanf(command, "%7s #%6[0-9a-fA-F] %d %d", effectName, colour, &seconds, &brightness);
  if (count < 2 || strlen(colour) != 6 || seconds <= 0) {
    return false;
  }

  notify_effect effect;
  if (strcasecmp(effectName, "solid") == 0) {
    effect = notify_solid;
  } else if (strcasecmp(effectName, "flash") == 0) {
    effect = notify_flash;
  } else if (strcasecmp(effectName, "pulse") == 0) {
    effect = notify_pulse;
  } else {
    return false;
  }

  uint32_t rgb = strtoul(colour, NULL, 16);
  notify((uint8_t)(rgb >> 16), (uint8_t)(rgb >> 8), (uint8_t)rgb, effect,
    (uint32_t)seconds * 1000, (uint8_t)constrain(brightness, 0, 255));
  return true;
}

bool Backlights::showNotification() {
  uint8_t rgb[3], effect, level;
  uint32_t start, ms;
  portENTER_CRITICAL(&notifyMux);
  ms = notifyMs;
  start = notifyStart;
  effect = notifyEffect;
  level = notifyBrightness;
  rgb[0] = notifyRgb[0];
  rgb[1] = notifyRgb[1];
  rgb[2] = notifyRgb[2];
  portEXIT_CRITICAL(&notifyMux);

  if (ms == 0) {
    return false;
  }
  uint32_t elapsed = millis() - start;
  if (elapsed >= ms) {
    portENTER_CRITICAL(&notifyMux);
    if (notifyStart == start) {
      notifyMs = 0;   // Unless a new one came meanwhile
    }
    portEXIT_CRITICAL(&notifyMux);
    return false;     // Back to the pattern
  }

  // 0..1 for the effect, times the notification's brightness and the clock's (dimmer at night)
  float k = 1.0f;
  if (effect == notify_flash) {
    k = (elapsed % NOTIFY_FLASH_MS) < NOTIFY_FLASH_MS / 2 ? 1.0f : 0.0f;
  } else if (effect == notify_pulse) {
    k = (1.0f - cosf(2 * M_PI * (elapsed % NOTIFY_PULSE_MS) / NOTIFY_PULSE_MS)) / 2;
  }
  k = k * level / 255 * brightness / 255;

  RgbColor color((uint8_t)(rgb[0] * k), (uint8_t)(rgb[1] * k), (uint8_t)(rgb[2] * k));
  color = colorGamma.Correct(color);
  for (uint8_t led = 0; led < NUM_LEDS; led++) {
    pixels.SetPixelColor(led, color);
  }
  show();
  return true;
}

void Backlights::loop() {
  if (showNotification()) {
    return;
  }

  //   enum patterns { dark, constant, rainbow, pulse, breath, num_patterns };
  uint8_t current_pattern = getLEDPattern();

  if (backlightState) {
#if (NUM_LEDS > 6)
    fill(backlightHue, backlightSaturation, backlightBrightness, 0, 6);
    fill(underlightHue, underlightSaturation, underlightBrightness, 6, NUM_LEDS);
#else
    fill(backlightHue, backlightSaturation, backlightBrightness, 0, NUM_LEDS);
#endif
    show();
  } else if (off || current_pattern == dark) {
    clear();
    show();
  }
  else if (current_pattern == constant) {
    uint16_t val = getLEDValue();

    val = val * brightness / 255;
    
    fill(getLEDHue(), getLEDSaturation(), val, 0, NUM_LEDS);
    show();
  }
  else if (current_pattern == rainbow) {
    rainbowPattern();
  }
  else if (current_pattern == pulse) {
    pulsePattern();
  }
  else if (current_pattern == breath) {
    breathPattern();
  }
    else if (current_pattern == aurora) {
    auroraPattern();
  }
}

void Backlights::pulsePattern() {
  float pulse_length_millis = (60.0f * 1000) / getSpeed();
  float valAdjust = 1 + abs(sin(2 * M_PI * millis() / pulse_length_millis)) * 254;
  uint16_t val = valAdjust * getLEDValue().value / 256;
  val = val * brightness / 255;

  fill(getLEDHue(), getLEDSaturation(), val, 0, NUM_LEDS);

  show();
}

void Backlights::breathPattern() {
  // https://sean.voisen.org/blog/2011/10/breathing-led-with-arduino/
  // Avoid a 0 value as it shuts off the LEDs and we have to re-initialize.
  float pulse_length_millis = (60.0f * 1000) / getSpeed();
  float val = (exp(sin(2 * M_PI * millis() / pulse_length_millis)) - 0.36787944f) * 108.0f;
  val = val * getLEDValue().value / 256;
  val = val * brightness / 255;

  fill(getLEDHue(), getLEDSaturation(), val, 0, NUM_LEDS);

  show();
}

void Backlights::rainbowPattern() {
  const uint16_t hue_per_digit = (256/NUM_DIGITS)/2;

  uint16_t hue = millis()/((21-getSpeed()) * 10) % 256;  
  
  uint16_t val = getLEDValue();

  val = val * brightness / 255;

  for (uint8_t digit=0; digit < NUM_LEDS; digit++) {
    // Shift the hue for this LED.
    uint16_t digitHue = (hue + digit*hue_per_digit) % 256;
 		setPixelColor(digit, digitHue, getLEDSaturation(), val);
  }
  show();
}

void Backlights::auroraPattern()
{
  const uint16_t hue_per_led = getHuePerLed().value; //(256/NUM_LEDS)/2;

  uint16_t hue = millis()/((21-getSpeed()) * 10) % 256;  
  
  uint16_t val = getLEDValue();

  val = val * brightness / 255;

  for (uint8_t digit=0; digit < NUM_LEDS; digit++) {
    // Shift the hue for this LED.
    uint16_t digitHue = (hue + digit*hue_per_led) % 256;
 		setPixelColor(digit, digitHue, getLEDSaturation(), val);
  }
  show();
}

void Backlights::fill(byte hue, byte sat, byte val, byte start, byte end) {
	RgbColor color = HsbColor((byte)(hue)/256.0, (byte)(sat)/256.0, val/256.0);

  for (uint8_t digit=start; digit < end; digit++) {
		pixels.SetPixelColor(digit, colorGamma.Correct(color));
  }
}

void Backlights::clear() {
  fill(0, 0, 0, 0, NUM_LEDS);
}

void Backlights::show() {
  pixels.Show();
}

void Backlights::setPixelColor(uint8_t digit, uint8_t hue, uint8_t sat, uint8_t val) {
    RgbColor color = HsbColor((byte)(hue)/256.0, (byte)(sat)/256.0, val/256.0);
    pixels.SetPixelColor(digit, colorGamma.Correct(color));
}

const String Backlights::patterns_str[Backlights::num_patterns] = 
  { "Dark", "Constant", "Rainbow", "Pulse", "Breath", "Aurora" };
