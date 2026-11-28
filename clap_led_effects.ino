/*
  Clap-Controlled LED Effects with Mode Button
  Board:  Arduino Uno
  Sensor: 3-pin digital sound sensor (DO, VCC, GND)

  Wiring:
    Sound sensor DO  -> D11
    Sound sensor VCC -> 5V
    Sound sensor GND -> GND
    LEDs 1-9         -> D2..D10 (each through a 220 ohm resistor to GND)
    Mode button      -> D12 and GND (internal pull-up is used)

  Modes (button cycles through them):
    0: Toggle      - each clap turns all LEDs on/off
    1: Chaser      - each clap moves one lit LED forward
    2: Spread      - each clap lights the next pair outward from the center
    3: Rising bar  - each clap raises a bar that falls back by itself
    4: Random      - each clap lights one random LED
*/

#define SOUND_DO   11
#define BTN_PIN    12
#define FIRST_LED  2
#define LED_COUNT  9
#define MODE_COUNT 5

int mode = 0;
bool allOn = false;
int pos = 0;
int spread = -1;
int level = 0;

unsigned long lastDecay = 0;
unsigned long lastClap = 0;
unsigned long lastBtn = 0;
bool lastBtnState = HIGH;

// Turn all LEDs on or off
void allLeds(bool on) {
  for (int i = 0; i < LED_COUNT; i++) {
    digitalWrite(FIRST_LED + i, on);
  }
}

// Returns true once per clap (250 ms debounce).
// If your sensor module outputs LOW when it hears a sound, change HIGH to LOW.
bool clapDetected() {
  if (digitalRead(SOUND_DO) == HIGH && millis() - lastClap > 250) {
    lastClap = millis();
    return true;
  }
  return false;
}

// Switch to the next mode and show the mode number
// by lighting the first (mode + 1) LEDs for 0.4 seconds
void nextMode() {
  mode = (mode + 1) % MODE_COUNT;

  allLeds(false);
  allOn = false;
  pos = 0;
  spread = -1;
  level = 0;

  for (int i = 0; i <= mode; i++) {
    digitalWrite(FIRST_LED + i, HIGH);
  }
  delay(400);
  allLeds(false);
}

void setup() {
  pinMode(SOUND_DO, INPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);

  for (int i = 0; i < LED_COUNT; i++) {
    pinMode(FIRST_LED + i, OUTPUT);
  }

  // Leave A0 unconnected: its noise is used as a random seed
  randomSeed(analogRead(A0));
}

void loop() {
  // Button: change mode on press
  bool btn = digitalRead(BTN_PIN);
  if (btn == LOW && lastBtnState == HIGH && millis() - lastBtn > 250) {
    lastBtn = millis();
    nextMode();
  }
  lastBtnState = btn;

  bool clap = clapDetected();

  switch (mode) {

    case 0:  // Toggle all LEDs
      if (clap) {
        allOn = !allOn;
        allLeds(allOn);
      }
      break;

    case 1:  // Chaser
      if (clap) {
        digitalWrite(FIRST_LED + pos, LOW);
        pos = (pos + 1) % LED_COUNT;
        digitalWrite(FIRST_LED + pos, HIGH);
      }
      break;

    case 2:  // Spread from the center (D6)
      if (clap) {
        spread++;
        if (spread > 4) {
          spread = -1;
          allLeds(false);
        } else {
          digitalWrite(FIRST_LED + 4 - spread, HIGH);
          digitalWrite(FIRST_LED + 4 + spread, HIGH);
        }
      }
      break;

    case 3:  // Rise on clap, fall by itself
      if (clap) {
        level = min(level + 3, LED_COUNT);
        lastDecay = millis();
      } else if (level > 0 && millis() - lastDecay > 150) {
        level--;
        lastDecay = millis();
      }
      for (int i = 0; i < LED_COUNT; i++) {
        digitalWrite(FIRST_LED + i, i < level ? HIGH : LOW);
      }
      break;

    case 4:  // Random LED
      if (clap) {
        allLeds(false);
        digitalWrite(FIRST_LED + random(LED_COUNT), HIGH);
      }
      break;
  }
}
