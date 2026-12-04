/**********************************************
  Special dates: Christmas (Dec 25), New Year (Jan 1), Pi Day (Mar 14), the solstices
  (Jun 21 and Dec 21: summer or winter depending on the hemisphere), Halloween (Oct 31)
  and the birthdays set on the web page.

  At 00:00 of that day the clock plays a full-screen animation followed by the greeting.
  During the whole day the animation comes back before every scrolling text, which starts
  with the greeting. Each date can be turned off (web: Fechas), and tried from there.
  Two dates on the same day (a birthday on Christmas) play one after the other.
***********************************************/

// (CEL_xx ids, BIRTHDAY_MAX and Birthday in Settings.h)
int pendingCelebration = -1;  // "Try" button: played by loop() as soon as it can

// "Try" button of the web page: plays the animation and the greeting right away (interrupting
// any text). Called by loop(); true when it did.
boolean runPendingCelebration() {
  if (pendingCelebration < 0) {
    return false;
  }
  uint8_t which = pendingCelebration;
  pendingCelebration = -1;
  if (!displayOn) {
    return false;
  }
  scrolling = false;
  playCelebration(which);
  startScroll(String(F(" ")) + celebrationGreeting(which, true));
  return true;
}

// Adds a birthday from "25/12" (day/month) and a name; false when the date is not valid or
// the list is full.
boolean addBirthday(const String& date, const String& name) {
  int slash = date.indexOf('/');
  if (slash < 1 || birthdayCount >= BIRTHDAY_MAX) {
    return false;
  }
  int d = date.substring(0, slash).toInt();
  int m = date.substring(slash + 1).toInt();
  static const uint8_t DAYS[12] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (m < 1 || m > 12 || d < 1 || d > DAYS[m - 1]) {
    return false;
  }
  birthdays[birthdayCount].day = d;
  birthdays[birthdayCount].month = m;
  birthdays[birthdayCount].name = name.substring(0, 20);
  birthdayCount++;
  return true;
}

// Is it the birthday of someone in the list today?
boolean birthdayToday() {
  for (int i = 0; i < birthdayCount; i++) {
    if (birthdays[i].month == month() && birthdays[i].day == day()) {
      return true;
    }
  }
  return false;
}

// The special dates of today that are turned on, one bit per CEL_xx (0 = none).
uint8_t celebrationsToday() {
  if (!clockIsSet()) {
    return 0;
  }
  int m = month(), d = day();
  uint8_t mask = 0;
  if (CELEBRATE_XMAS && m == 12 && d == 25) mask |= 1 << CEL_XMAS;
  if (CELEBRATE_NEW_YEAR && m == 1 && d == 1) mask |= 1 << CEL_NEW_YEAR;
  if (CELEBRATE_PI && m == 3 && d == 14) mask |= 1 << CEL_PI;
  if (CELEBRATE_SOLSTICE && (m == 6 || m == 12) && d == 21) mask |= 1 << CEL_SOLSTICE;
  if (CELEBRATE_HALLOWEEN && m == 10 && d == 31) mask |= 1 << CEL_HALLOWEEN;
  if (CELEBRATE_BIRTHDAYS && birthdayToday()) mask |= 1 << CEL_BIRTHDAY;
  return mask;
}

void playCelebrations(uint8_t mask) {
  for (int c = 0; c < CEL_COUNT; c++) {
    if (mask & (1 << c)) {
      playCelebration(c);
    }
  }
}

String celebrationGreetings(uint8_t mask) {
  String text;
  for (int c = 0; c < CEL_COUNT; c++) {
    if (mask & (1 << c)) {
      text += celebrationGreeting(c, false);
    }
  }
  return text;
}

// The year to celebrate: this one on January 1 (and the next one when tried in December).
int newYearNumber() {
  return month() == 12 ? year() + 1 : year();
}

// The solstice of this half of the year (June or December) starts the summer here?
boolean solsticeIsSummer() {
  boolean june = month() >= 3 && month() <= 8;
  boolean south = LATITUDE.toFloat() < 0;
  return june != south;
}

// "Ana y Juan" (today's birthdays). When trying it on another day: the first name of the list.
String birthdayNames(boolean trying) {
  String names;
  int found = 0;
  for (int i = 0; i < birthdayCount; i++) {
    if (birthdays[i].month == month() && birthdays[i].day == day() && birthdays[i].name != "") {
      if (found++ > 0) {
        names += TF(D_AND);
      }
      names += birthdays[i].name;
    }
  }
  if (found == 0 && trying && birthdayCount > 0) {
    names = birthdays[0].name;
  }
  return names;
}

// Greeting with its icon, e.g. "[tree] ¡Feliz Navidad!   ".
String celebrationGreeting(uint8_t which, boolean trying) {
  String text;
  switch (which) {
    case CEL_XMAS:
      text = iconText(ICON_TREE) + TF(D_MERRY_XMAS);
      break;
    case CEL_NEW_YEAR:
      text = iconText(ICON_FIREWORK) + fillText(D_HAPPY_NEW_YEAR, String(newYearNumber()));
      break;
    case CEL_PI:
      text = iconText(ICON_PI) + TF(D_PI_DAY);
      break;
    case CEL_SOLSTICE:
      text = solsticeIsSummer() ? iconText(ICON_SUN) + TF(D_SUMMER) : iconText(ICON_SNOW) + TF(D_WINTER);
      break;
    case CEL_HALLOWEEN:
      text = iconText(ICON_PUMPKIN) + TF(D_HALLOWEEN);
      break;
    case CEL_BIRTHDAY: {
      String names = birthdayNames(trying);
      text = iconText(ICON_CAKE) + (names != "" ? fillText(D_BIRTHDAY, names) : String(TF(D_BIRTHDAY_ANON)));
      break;
    }
  }
  return text + F("   ");
}

// Full-screen animation (~4-6 s, the web server keeps answering).
void playCelebration(uint8_t which) {
  switch (which) {
    case CEL_XMAS: playChristmas(); break;
    case CEL_NEW_YEAR: playFireworks(); break;
    case CEL_PI: playPi(); break;
    case CEL_SOLSTICE: solsticeIsSummer() ? playSummer() : playWinter(); break;
    case CEL_HALLOWEEN: playHalloween(); break;
    case CEL_BIRTHDAY: playBirthday(); break;
  }
  invalidateClock();
}

// Draws an 8-row bitmap centered on the display.
void drawCentered(const uint16_t* rows) {
  drawRows(rows, (matrix.width() - ICON_W) / 2, 0);
}

//************************************************************
// Christmas: tree with blinking lights, a twinkling star and snow
//************************************************************

static const uint16_t TREE_BIG[8] PROGMEM = {
  0b00000000000,  // (star drawn apart)
  0b00001010000,
  0b00010001000,
  0b00011011000,
  0b00100000100,
  0b01100000110,
  0b11111111111,
  0b00001110000};
// Places for the lights inside the tree (column, row)
static const int8_t TREE_LIGHTS[][2] = {{5, 2}, {4, 3}, {6, 3}, {5, 4}, {3, 5}, {5, 5}, {7, 5}, {4, 4}, {6, 4}};

void playChristmas() {
  const int w = matrix.width();
  const int tx = (w - ICON_W) / 2;
  const int FLAKES = 10;
  int8_t flakeX[FLAKES], flakeY[FLAKES];
  for (int i = 0; i < FLAKES; i++) {
    flakeX[i] = random(w);
    flakeY[i] = random(8);
  }
  const int FRAMES = 85;  // x 60 ms
  for (int f = 0; f < FRAMES; f++) {
    matrix.fillScreen(LOW);
    // snow falling around the tree
    for (int i = 0; i < FLAKES; i++) {
      if (f % 3 == 0) {
        flakeY[i]++;
        if (flakeY[i] > 7) {
          flakeY[i] = 0;
          flakeX[i] = random(w);
        }
      }
      if (flakeX[i] < tx - 1 || flakeX[i] > tx + ICON_W) {
        matrix.drawPixel(flakeX[i], flakeY[i], HIGH);
      }
    }
    // the tree grows from the trunk up during the first second
    int rows = f < 16 ? f / 2 + 1 : 8;
    for (int r = 8 - rows; r < 8; r++) {
      uint16_t bits = pgm_read_word(&TREE_BIG[r]);
      for (int c = 0; c < ICON_W; c++) {
        if (bits & (1 << (ICON_W - 1 - c))) {
          matrix.drawPixel(tx + c, r, HIGH);
        }
      }
    }
    if (f >= 16) {
      for (auto& light : TREE_LIGHTS) {
        if (random(3) == 0) {
          matrix.drawPixel(tx + light[0], light[1], HIGH);
        }
      }
      if ((f / 4) % 2 == 0) {  // star
        matrix.drawPixel(tx + 5, 0, HIGH);
        matrix.drawPixel(tx + 4, 0, f % 8 < 2);
        matrix.drawPixel(tx + 6, 0, f % 8 < 2);
      }
    }
    matrix.write();
    serviceWait(60);
  }
}

//************************************************************
// New Year: fireworks
//************************************************************

void playFireworks() {
  const int w = matrix.width();
  const int ROCKETS = 4;
  // state: 0 = waiting, 1 = going up, 2 = bursting
  int8_t state[ROCKETS] = {0}, rx[ROCKETS], ry[ROCKETS], top[ROCKETS], radius[ROCKETS];
  int16_t wait[ROCKETS];
  for (int i = 0; i < ROCKETS; i++) {
    wait[i] = i * 9;  // they start one after the other
  }
  static const int8_t dirs[8][2] = {{0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}};
  const int FRAMES = 110;  // x 50 ms
  for (int f = 0; f < FRAMES; f++) {
    matrix.fillScreen(LOW);
    for (int i = 0; i < ROCKETS; i++) {
      if (state[i] == 0) {
        if (wait[i]-- <= 0 && f < FRAMES - 25) {
          state[i] = 1;
          rx[i] = 3 + random(w - 6);
          ry[i] = 8;
          top[i] = 1 + random(3);
        }
      } else if (state[i] == 1) {
        ry[i]--;
        matrix.drawPixel(rx[i], ry[i], HIGH);
        if (ry[i] + 1 < 8) matrix.drawPixel(rx[i], ry[i] + 1, f % 2);  // sparkling trail
        if (ry[i] <= top[i]) {
          state[i] = 2;
          radius[i] = 0;
        }
      } else {
        radius[i]++;
        int r = radius[i];
        if (r > 5) {
          state[i] = 0;
          wait[i] = 3 + random(10);
          continue;
        }
        for (int d = 0; d < 8; d++) {
          int k = (d % 2) ? (r * 3 + 2) / 4 : r;  // round burst
          if (r < 4 || (d + f) % 2 == 0) {        // the last rings fade out
            matrix.drawPixel(rx[i] + dirs[d][0] * k, ry[i] + dirs[d][1] * k, HIGH);
          }
          if (r >= 2) {
            int k2 = (d % 2) ? ((r - 2) * 3 + 2) / 4 : r - 2;  // inner ring
            matrix.drawPixel(rx[i] + dirs[d][0] * k2, ry[i] + dirs[d][1] * k2 + 1, r < 5);
          }
        }
      }
    }
    matrix.write();
    serviceWait(50);
  }
}

//************************************************************
// Pi Day: a big π drawn stroke by stroke, with sparkles
//************************************************************

static const uint16_t PI_BIG[8] PROGMEM = {
  0b00000000000,
  0b11111111111,
  0b00010001000,
  0b00010001000,
  0b00010001000,
  0b00010001000,
  0b00100001000,
  0b01000001100};

void playPi() {
  const int x0 = (matrix.width() - ICON_W) / 2;
  // the LEDs of π in drawing order: the bar left to right, then each leg top down
  int8_t order[40][2];
  int n = 0;
  for (int c = 0; c < ICON_W; c++) {
    order[n][0] = c;
    order[n][1] = 1;
    n++;
  }
  for (int leg = 0; leg < 2; leg++) {
    for (int r = 2; r < 8; r++) {
      uint16_t bits = pgm_read_word(&PI_BIG[r]);
      for (int c = leg == 0 ? 0 : 5; c < (leg == 0 ? 5 : ICON_W); c++) {
        if ((bits & (1 << (ICON_W - 1 - c))) && n < 40) {
          order[n][0] = c;
          order[n][1] = r;
          n++;
        }
      }
    }
  }
  const int FRAMES = 70;  // x 50 ms
  for (int f = 0; f < FRAMES; f++) {
    matrix.fillScreen(LOW);
    int shown = f < n ? f + 1 : n;
    for (int i = 0; i < shown; i++) {
      matrix.drawPixel(x0 + order[i][0], order[i][1], HIGH);
    }
    if (f >= n) {  // done: sparkles around it
      for (int k = 0; k < 4; k++) {
        int x = random(matrix.width());
        if (x < x0 - 1 || x > x0 + ICON_W) matrix.drawPixel(x, random(8), HIGH);
      }
    }
    matrix.write();
    serviceWait(50);
  }
}

//************************************************************
// Solstices: a big sun shining (summer) or a heavy snowfall (winter)
//************************************************************

void playSummer() {
  const int cx = matrix.width() / 2;
  static const int8_t dirs[8][2] = {{0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}};
  const int FRAMES = 70;  // x 60 ms
  for (int f = 0; f < FRAMES; f++) {
    matrix.fillScreen(LOW);
    int rise = f < 12 ? 12 - f : 0;  // it comes up from below first
    for (int dy = -3; dy <= 3; dy++) {
      for (int dx = -3; dx <= 3; dx++) {
        if (dx * dx + dy * dy <= 10) matrix.drawPixel(cx + dx, 4 + dy + rise, HIGH);
      }
    }
    if (rise == 0) {
      // long rays turning: straight ones, then diagonal ones
      for (int d = (f / 3) % 2; d < 8; d += 2) {
        for (int k = 5; k <= 7 + (f % 2); k++) {
          matrix.drawPixel(cx + dirs[d][0] * k, 4 + dirs[d][1] * k, HIGH);
        }
      }
      // heat sparkles far out
      matrix.drawPixel(random(cx - 8), random(8), HIGH);
      matrix.drawPixel(cx + 8 + random(cx - 8), random(8), HIGH);
    }
    matrix.write();
    serviceWait(60);
  }
}

void playWinter() {
  const int w = matrix.width();
  const int x0 = (w - ICON_W) / 2;
  const int FLAKES = 18;
  int8_t fx[FLAKES], fy[FLAKES];
  for (int i = 0; i < FLAKES; i++) {
    fx[i] = random(w);
    fy[i] = random(8) - 8;  // they start above the display
  }
  const int FRAMES = 75;  // x 60 ms
  for (int f = 0; f < FRAMES; f++) {
    matrix.fillScreen(LOW);
    for (int i = 0; i < FLAKES; i++) {
      if (f % 2 == 0) {
        fy[i]++;
        if (f % 6 == 0) fx[i] += random(3) - 1;  // drifting a little
        if (fy[i] > 7) {
          fy[i] = -random(4);
          fx[i] = random(w);
        }
      }
      matrix.drawPixel(fx[i], fy[i], HIGH);
    }
    if (f > 20) {  // then a big snowflake in the middle, turning
      matrix.fillRect(x0, 0, ICON_W, 8, LOW);
      drawIcon(ICON_SNOW, x0, 0, f / 2);
    }
    matrix.write();
    serviceWait(60);
  }
}

//************************************************************
// Halloween: a pumpkin with blinking eyes and bats flying around
//************************************************************

static const uint16_t PUMPKIN[8] PROGMEM = {
  0b00000100000,
  0b00011011000,
  0b01111111110,
  0b11011111011,
  0b11111111111,
  0b10101010101,
  0b01000000010,
  0b00111111100};

void drawBat(int x, int y, boolean wingsUp) {
  matrix.drawPixel(x, y, HIGH);  // body
  if (wingsUp) {
    matrix.drawPixel(x - 1, y - 1, HIGH);
    matrix.drawPixel(x + 1, y - 1, HIGH);
    matrix.drawPixel(x - 2, y - 1, HIGH);
    matrix.drawPixel(x + 2, y - 1, HIGH);
  } else {
    matrix.drawPixel(x - 1, y, HIGH);
    matrix.drawPixel(x + 1, y, HIGH);
    matrix.drawPixel(x - 2, y + 1, HIGH);
    matrix.drawPixel(x + 2, y + 1, HIGH);
  }
}

void playHalloween() {
  const int w = matrix.width();
  const int x0 = (w - ICON_W) / 2;
  const int FRAMES = 80;  // x 60 ms
  for (int f = 0; f < FRAMES; f++) {
    matrix.fillScreen(LOW);
    drawCentered(PUMPKIN);
    if ((f / 5) % 4 == 3) {  // the eyes close now and then
      matrix.drawPixel(x0 + 2, 3, HIGH);
      matrix.drawPixel(x0 + 8, 3, HIGH);
    }
    // two bats crossing, one each way, flapping (not over the pumpkin)
    int bx1 = -3 + f * (w + 6) / FRAMES;
    int bx2 = w + 2 - f * (w + 6) / FRAMES;
    int by1 = 2 + ((f / 3) % 4 == 0 ? 1 : 0);
    int by2 = 5 - ((f / 3) % 4 == 2 ? 1 : 0);
    if (bx1 < x0 - 2 || bx1 > x0 + ICON_W + 1) drawBat(bx1, by1, f % 4 < 2);
    if (bx2 < x0 - 2 || bx2 > x0 + ICON_W + 1) drawBat(bx2, by2, (f + 2) % 4 < 2);
    matrix.write();
    serviceWait(60);
  }
}

//************************************************************
// Birthday: a cake whose candles flicker and then go out
//************************************************************

static const uint16_t CAKE[8] PROGMEM = {
  0b00000000000,
  0b00010101000,
  0b00010101000,
  0b01111111110,
  0b10101010101,
  0b11111111111,
  0b10000000001,
  0b11111111111};

void playBirthday() {
  const int x0 = (matrix.width() - ICON_W) / 2;
  const int FRAMES = 80;  // x 60 ms
  const int BLOW = 55;    // frame when the candles are blown out
  for (int f = 0; f < FRAMES; f++) {
    matrix.fillScreen(LOW);
    drawCentered(CAKE);
    for (int c = 3; c <= 7; c += 2) {
      if (f < BLOW) {
        if (random(4) != 0) matrix.drawPixel(x0 + c, 0, HIGH);  // flames flickering
      } else if ((f - BLOW) / 4 < 2) {
        matrix.drawPixel(x0 + c + ((f - BLOW) / 4), 0, (f - BLOW) % 2);  // a puff of smoke
      }
    }
    if (f >= BLOW) {  // confetti around
      for (int k = 0; k < 3; k++) {
        int x = random(matrix.width());
        if (x < x0 - 1 || x > x0 + ICON_W) matrix.drawPixel(x, random(8), HIGH);
      }
    }
    matrix.write();
    serviceWait(60);
  }
}
