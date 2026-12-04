/**********************************************
  Start-up animation: it shows what the clock is doing.

  1. LED test with the start-up melody: a line sweeps the display lighting every LED, all of
     them shine for a moment (a dead LED or module shows up here) and they dissolve into "hola".
  2. WiFi: the arcs light up one by one while it connects, then a check mark is drawn.
  3. Time: "--:--" while NTP answers, then every digit rolls like an odometer into the
     current time (left digits stop first).
***********************************************/

// Waits ms milliseconds answering the web server and OTA (once they are running). Used by
// the start-up and by the short blocking animations of the clock (digit roll, fades).
void serviceWait(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    if (bootServicesUp) {
      server.handleClient();
      if (ENABLE_OTA) {
        ArduinoOTA.handle();
      }
    }
    delay(1);
  }
}

//************************************************************
// 1. LED test
//************************************************************

const int BOOT_GLOW_MAX = 5;  // brightness limit with every LED on

void bootLedTest() {
  const unsigned long SWEEP_END = 900, GLOW_END = 1500, DISSOLVE_END = 2700, TOTAL = 3000;
  const int w = matrix.width();
  const int total = w * 8;
  uint8_t lit[16 * 8 * 8 / 8];  // one bit per LED (16 modules at most), on the stack
  memset(lit, 0xFF, sizeof(lit));
  int litCount = total;

  // The start-up melody, note by note while the animation runs (tone() does not block).
  struct Note { uint16_t at, freq, len; };
  static const Note notes[] = {{0, 415, 500}, {650, 466, 500}, {1300, 370, 1000}};
  uint8_t nextNote = 0;

  matrix.setIntensity(displayIntensity);
  unsigned long start = millis();
  while (true) {
    unsigned long t = millis() - start;
    if (t >= TOTAL) {
      break;
    }
    if (nextNote < sizeof(notes) / sizeof(notes[0]) && t >= notes[nextNote].at) {
      tone(BUZZER_PIN, notes[nextNote].freq, notes[nextNote].len);
      nextNote++;
    }

    matrix.fillScreen(LOW);
    if (t < SWEEP_END) {
      // a bright line sweeps left to right, leaving the LEDs on behind it
      int col = t * w / SWEEP_END;
      matrix.fillRect(0, 0, col + 1, 8, HIGH);
      matrix.write();
    } else if (t < GLOW_END) {
      // everything on, glowing up a little and back. Not to full brightness: all the LEDs
      // at 15 draw over 1 A, the 5 V sags and the MAX7219 chips reset to "off" (black display).
      unsigned long g = t - SWEEP_END, half = (GLOW_END - SWEEP_END) / 2;
      int level = g < half ? g * BOOT_GLOW_MAX / half : (GLOW_END - SWEEP_END - g) * BOOT_GLOW_MAX / half;
      matrix.setIntensity(max(level, displayIntensity));
      matrix.fillScreen(HIGH);
      matrix.write();
    } else {
      // random LEDs go off until only "hola" is left
      matrix.setIntensity(displayIntensity);
      float progress = t >= DISSOLVE_END ? 1.0 : (float)(t - GLOW_END) / (DISSOLVE_END - GLOW_END);
      int remain = total * (1.0 - progress);
      while (litCount > remain) {
        int i = random(total);
        if (lit[i / 8] & (1 << (i % 8))) {
          lit[i / 8] &= ~(1 << (i % 8));
          litCount--;
        }
      }
      for (int i = 0; i < total; i++) {
        if (lit[i / 8] & (1 << (i % 8))) {
          matrix.drawPixel(i / 8, i % 8, HIGH);
        }
      }
      centerPrint(TF(D_HELLO));  // also sends the frame
    }
    delay(15);
  }
  noTone(BUZZER_PIN);
  refreshMatrix();  // in case the chips glitched anyway
  matrix.fillScreen(LOW);
  centerPrint(TF(D_HELLO));
}

//************************************************************
// 2. WiFi
//************************************************************

// Connects to the saved WiFi network with the arcs animation. Returns false when there is
// no saved network or it did not connect in time (then WiFiManager opens its hotspot).
boolean bootConnectWifi(unsigned long timeoutMs) {
  if (WiFi.SSID() == "") {
    return false;
  }
  WiFi.mode(WIFI_STA);
  WiFi.begin();  // saved network
  int x = (matrix.width() - ICON_W) / 2;
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < timeoutMs) {
    matrix.fillScreen(LOW);
    drawIcon(ICON_WIFI, x, 0, (millis() - start) / 120);
    matrix.write();
    delay(30);
  }
  return WiFi.status() == WL_CONNECTED;
}

// Full WiFi icon and a check mark drawn next to it.
void bootShowConnected() {
  int x = (matrix.width() - 2 * ICON_W - 1) / 2;
  for (int step = 0; step <= 8; step++) {
    matrix.fillScreen(LOW);
    drawIcon(ICON_WIFI, x, 0, 9);  // step 9: all the arcs
    drawIcon(ICON_CHECK, x + ICON_W + 1, 0, step);
    matrix.write();
    delay(45);
  }
  delay(600);
}

//************************************************************
// 3. Time
//************************************************************

void bootRollToTime() {
  // "--:--" (colon blinking) until NTP answers, 10 seconds at most
  unsigned long start = millis();
  while (!clockIsSet() && millis() - start < 10000) {
    matrix.fillScreen(LOW);
    centerPrint((millis() / 500) % 2 ? F("-- --") : F("--:--"));
    serviceWait(50);
  }
  if (!clockIsSet()) {
    return;  // the clock shows "--:--" until it syncs
  }

  // Every digit goes '-', then a few digits, up to the real one; each change slides up 8 rows.
  String target = hourMinutes(true);
  int n = target.length();
  int x0 = (matrix.width() - n * width) / 2;
  const int SLIDE = 8;           // frames per change
  const unsigned long FRAME_MS = 16;
  int digitIndex = 0;
  int changes[8] = {0};          // per character: how many changes before it stops
  int lastFrame = 0;
  for (int i = 0; i < n && i < 8; i++) {
    if (isDigit(target[i])) {
      changes[i] = 4 + 2 * digitIndex++;  // left digits stop first
      lastFrame = max(lastFrame, changes[i] * SLIDE);
    }
  }
  for (int frame = 0; frame <= lastFrame; frame++) {
    matrix.fillScreen(LOW);
    for (int i = 0; i < n && i < 8; i++) {
      int x = x0 + i * width;
      char c = target[i];
      if (!isDigit(c) || frame >= changes[i] * SLIDE) {
        matrix.drawChar(x, 0, c, HIGH, LOW, 1);
        continue;
      }
      int j = frame / SLIDE, sub = frame % SLIDE;
      matrix.drawChar(x, -sub, rollChar(c, changes[i], j), HIGH, LOW, 1);
      matrix.drawChar(x, SLIDE - sub, rollChar(c, changes[i], j + 1), HIGH, LOW, 1);
    }
    matrix.write();
    serviceWait(FRAME_MS);
  }
  invalidateClock();  // loop() draws the clock (PM dot, progress bar) from here on
}

// Character number j of the roll of a digit that ends on target after k changes:
// '-', target - k + 1, ..., target.
char rollChar(char target, int k, int j) {
  if (j <= 0) {
    return '-';
  }
  int digit = ((target - '0') - (k - j) + 100) % 10;
  return '0' + digit;
}
