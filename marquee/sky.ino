/**********************************************
  Sky: sunrise / sunset (from OpenWeatherMap) and the moon phase (computed, no internet),
  shown with the weather in the scrolling text.
***********************************************/

const float SYNODIC_MONTH = 29.530588853;     // days from new moon to new moon
const uint32_t KNOWN_NEW_MOON = 947182440UL;  // 2000-01-06 18:14 UTC

// Days since the last new moon (0 .. 29.53).
float moonAgeDays(uint32_t utc) {
  float age = fmod((float)((int32_t)(utc - KNOWN_NEW_MOON)) / 86400.0, SYNODIC_MONTH);
  return age < 0 ? age + SYNODIC_MONTH : age;
}

// 0 = new, 1 = waxing crescent, 2 = first quarter, ... 4 = full, ... 7 = waning crescent
int moonPhaseIndex(uint32_t utc) {
  return (int)floor(moonAgeDays(utc) / SYNODIC_MONTH * 8 + 0.5) % 8;
}

TextId moonPhaseText(uint32_t utc) {
  return (TextId)(D_MOON_NEW + moonPhaseIndex(utc));
}

// The next of today's sunrise / sunset (after sunset: tomorrow's sunrise, about the same time).
// Returns false when OpenWeatherMap has not said yet.
boolean nextSunEvent(uint32_t now, uint32_t& at, boolean& rise) {
  uint32_t sunrise = weatherClient.getSunrise();
  uint32_t sunset = weatherClient.getSunset();
  if (sunrise == 0 || sunset == 0) {
    return false;
  }
  if (now < sunrise) {
    at = sunrise;
    rise = true;
  } else if (now < sunset) {
    at = sunset;
    rise = false;
  } else {
    at = sunrise + 86400UL;
    rise = true;
  }
  return true;
}

// Emoji of the moon phase for the web page (as seen from the northern hemisphere: the
// emoji fonts draw it that way everywhere).
String moonEmoji(uint32_t utc) {
  static const char* const MOONS[8] = {"🌑", "🌒", "🌓", "🌔", "🌕", "🌖", "🌗", "🌘"};
  return MOONS[moonPhaseIndex(utc)];
}

// "[sun] Amanecer 06:02  [moon] Luna creciente  " for the weather part of the text.
String skyScrollText() {
  String text;
  uint32_t now = time(nullptr);
  uint32_t at;
  boolean rise;
  if (SHOW_SUN && nextSunEvent(now, at, rise)) {
    text += iconText(rise ? ICON_SUNRISE : ICON_SUNSET) + fillText(rise ? D_SUNRISE : D_SUNSET, timeOfDay(at)) + F("  ");
  }
  if (SHOW_MOON && clockIsSet()) {
    text += iconText(ICON_MOON_PHASE) + TF(moonPhaseText(now)) + F("  ");
  }
  return text;
}

//************************************************************
// Icons (drawIcon(), icons.ino)
//************************************************************

// Sun coming up over the horizon (sunrise) or going down behind it (sunset), then a pause.
void drawSunOnHorizon(boolean rising, int x, int y, long step) {
  int k = step % 11;
  int travel = k > 6 ? 6 : k;
  int cy = rising ? 9 - travel : 3 + travel;  // center row of the sun: 9 = hidden, 3 = up
  for (int dy = -2; dy <= 2; dy++) {
    for (int dx = -2; dx <= 2; dx++) {
      if (dx * dx + dy * dy <= 5 && cy + dy < 7) {
        matrix.drawPixel(x + 5 + dx, y + cy + dy, HIGH);
      }
    }
  }
  if (cy == 3) {  // all the way up: rays
    matrix.drawPixel(x + 1, y + 3, HIGH);
    matrix.drawPixel(x + 9, y + 3, HIGH);
    matrix.drawPixel(x + 2, y + 0, HIGH);
    matrix.drawPixel(x + 8, y + 0, HIGH);
  }
  matrix.drawFastHLine(x, y + 7, ICON_W, HIGH);  // horizon
}

// cos() for a 7 LED drawing: Bhaskara's approximation (error < 0.002). The real cos() would
// bring in 800 bytes of tables that the ESP8266 keeps in RAM.
float roughCos(float a) {
  float x = fmod(a + PI / 2, 2 * PI);  // cos(a) = sin(a + pi/2)
  if (x < 0) x += 2 * PI;
  float sign = 1;
  if (x > PI) {
    x -= PI;
    sign = -1;
  }
  float p = x * (PI - x);
  return sign * 16 * p / (5 * PI * PI - 4 * p);
}

// The moon as it looks tonight: a 7x7 disk with its outline and the lit part filled. In the
// southern hemisphere it is seen the other way round (waxing = lit on the left).
void drawMoonPhase(int x, int y) {
  float angle = 2 * PI * moonAgeDays(time(nullptr)) / SYNODIC_MONTH;
  float c = roughCos(angle);
  boolean south = LATITUDE.toFloat() < 0;
  for (int dy = -3; dy <= 3; dy++) {
    float w = sqrt(10.5 - dy * dy);  // half width of the disk on this row
    for (int dx = -3; dx <= 3; dx++) {
      int d2 = dx * dx + dy * dy;
      if (d2 > 10) {
        continue;
      }
      float px = south ? -dx : dx;
      boolean lit = angle < PI ? px > w * c : px < -w * c;
      if (lit || d2 >= 8) {  // lit part, or the outline
        matrix.drawPixel(x + 5 + dx, y + 3 + dy, HIGH);
      }
    }
  }
}
