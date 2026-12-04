/**********************************************
  Forecast alerts on the display.

  - Alerts (rain coming / stopping, thunderstorm, wind gusts, frost, sudden temperature
    change) and the daily summaries are built from ForecastClient every time the text
    scrolls, so "in 40 minutes" counts down between downloads.
  - The first time an alert shows up the clock beeps; while the same alert is still there
    it is shown again on every scroll, quietly. An alert counts as new again once it has
    been gone for an hour.
  - Every alert has a small animated icon inside the scrolling text (rain falling, lightning,
    sun shining, wind blowing, snowflake turning, thermometer going up or down).
***********************************************/

// Alert types (one bit each in the masks below)
const uint8_t AL_RAIN = 0, AL_STOP = 1, AL_STORM = 2, AL_WIND = 3, AL_FROST = 4, AL_CHANGE = 5, AL_COUNT = 6;
// Icons: drawn 11x8 over two letter cells of the scrolling text
// (ICON_COUNT in I18n.h)
const uint8_t ICON_RAIN = 0, ICON_SUN = 1, ICON_STORM = 2, ICON_WIND = 3, ICON_SNOW = 4, ICON_WARMER = 5, ICON_COLDER = 6;
const int ICON_W = 11;  // icon width in LEDs (two letter cells)

struct Alert {
  uint8_t type;
  uint8_t icon;
  String text;  // UTF-8
};
Alert alerts[AL_COUNT];
uint8_t alertCount = 0;
uint8_t alertsAnnounced = 0;           // alerts that already beeped
uint32_t alertLastSeen[AL_COUNT] = {0};

// What the next scroll needs before the text (set by buildScrollMessage)
uint8_t pendingNewAlerts = 0;          // alerts in the next text that never beeped

//************************************************************
// Texts
//************************************************************

// Fills "{}" of a display text.
String fillText(TextId id, const String& value) {
  String text = TF(id);
  text.replace("{}", value);
  return text;
}

// Seconds from now -> "40 minutos", "1 hora", "1 h 30 min" (5 / 15 minute steps).
String durationText(long seconds) {
  long minutes = (seconds + 150) / 300 * 5;
  if (minutes < 5) {
    minutes = 5;
  }
  if (minutes < 60) {
    return fillText(D_FC_MINUTES, String(minutes));
  }
  long h = minutes / 60;
  long m = (minutes % 60 + 7) / 15 * 15;
  if (m == 60) {
    h++;
    m = 0;
  }
  if (m == 0) {
    return h == 1 ? String(TF(D_FC_HOUR)) : fillText(D_FC_HOURS, String(h));
  }
  return String(h) + F(" h ") + m + F(" min");
}

// UTC epoch -> local "18:00" or "6:30 PM"
String timeOfDay(uint32_t utc) {
  time_t t = utc;
  struct tm local;
  localtime_r(&t, &local);
  if (IS_24HOUR) {
    return zeroPad(local.tm_hour) + ":" + zeroPad(local.tm_min);  // "08:00", like the clock
  }
  int h12 = local.tm_hour % 12 == 0 ? 12 : local.tm_hour % 12;
  String text = String(h12);
  if (local.tm_min != 0) {
    text += ":" + zeroPad(local.tm_min);
  }
  return text + (local.tm_hour < 12 ? F(" AM") : F(" PM"));
}

String temperatureText(float celsius) {
  float value = IS_METRIC ? celsius : celsius * 9.0 / 5.0 + 32.0;
  return String((int)lround(value)) + "°" + getTempSymbol();
}

String temperatureDiffText(float celsius) {
  float value = IS_METRIC ? celsius : celsius * 9.0 / 5.0;
  return String((int)lround(fabs(value))) + "°";
}

String windText(float kmh) {
  return IS_METRIC ? String((int)lround(kmh)) + F(" km/h") : String((int)lround(kmh * 0.621371)) + F(" mph");
}

// WMO weather code (Open-Meteo) -> description
TextId weatherCodeText(uint8_t code) {
  if (code == 0) return D_W_CLEAR;
  if (code == 1) return D_W_MOSTLY_CLEAR;
  if (code == 2) return D_W_PARTLY;
  if (code == 3) return D_W_CLOUDY;
  if (code == 45 || code == 48) return D_W_FOG;
  if (code >= 51 && code <= 57) return D_W_DRIZZLE;
  if (code == 65 || code == 67) return D_W_HEAVY_RAIN;
  if (code >= 61 && code <= 67) return D_W_RAIN;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return D_W_SNOW;
  if (code >= 80 && code <= 82) return D_W_SHOWERS;
  if (code >= 95) return D_W_STORM;
  return D_W_CLOUDY;
}

// "nublado, 13/25°C, lluvia 60%" for today (0) or tomorrow (1); "" when not available.
String daySummary(int offset) {
  const ForecastClient::Day* d = forecastClient.day(time(nullptr), offset);
  if (d == nullptr) {
    return "";
  }
  String text = TF(weatherCodeText(d->code));
  text += F(", ");
  String low = temperatureText(d->low);
  low.remove(low.indexOf("°"));  // "13/25°C"
  text += low + "/" + temperatureText(d->high);
  if (d->rainProb >= 20) {
    text += F(", ");
    text += fillText(D_FC_RAIN_PROB, String(d->rainProb));
  }
  return text;
}

//************************************************************
// Alerts
//************************************************************

void addAlert(uint8_t type, const String& text) {
  addAlert(type, type, text);  // AL_xx and ICON_xx share numbers up to AL_FROST
}

void addAlert(uint8_t type, uint8_t icon, const String& text) {
  alerts[alertCount].type = type;
  alerts[alertCount].icon = icon;
  alerts[alertCount].text = text;
  alertCount++;
}

// Builds the list of alerts for the current time from the last forecast.
void evaluateAlerts() {
  alertCount = 0;
  uint32_t now = time(nullptr);
  if (!FORECAST_ENABLED || !clockIsSet() || !forecastClient.isFresh(now)) {
    return;
  }
  uint32_t at;
  if (ALERT_RAIN && forecastClient.rainComing(now, at)) {
    addAlert(AL_RAIN, fillText(D_FC_RAIN, durationText(at - now)));
  }
  if (ALERT_RAIN_STOP && forecastClient.rainStopping(now, at)) {
    addAlert(AL_STOP, fillText(D_FC_STOP, durationText(at - now)));
  }
  if (ALERT_STORM && forecastClient.storm(now, at)) {
    if (at - now < 7200) {
      addAlert(AL_STORM, fillText(D_FC_STORM_IN, durationText(at - now)));
    } else {
      addAlert(AL_STORM, fillText(D_FC_STORM_AT, timeOfDay(at)));
    }
  }
  float kmh;
  if (ALERT_WIND && forecastClient.gusts(now, ALERT_WIND_KMH, at, kmh)) {
    String text = fillText(D_FC_WIND, windText(kmh));
    if (at > now + 1800) {
      text += fillText(D_FC_FROM, timeOfDay(at));
    }
    addAlert(AL_WIND, text);
  }
  // Tomorrow, told the evening before
  const ForecastClient::Day* today = forecastClient.day(now, 0);
  const ForecastClient::Day* tomorrow = forecastClient.day(now, 1);
  if (hour() >= 18 && today && tomorrow) {
    if (ALERT_FROST && tomorrow->low <= FC_FROST_C) {
      addAlert(AL_FROST, fillText(D_FC_FROST, temperatureText(tomorrow->low)));
    }
    float change = tomorrow->high - today->high;
    if (ALERT_CHANGE && fabs(change) >= FC_CHANGE_C) {
      addAlert(AL_CHANGE, change < 0 ? ICON_COLDER : ICON_WARMER, fillText(change < 0 ? D_FC_COLDER : D_FC_WARMER, temperatureDiffText(change)));
    }
  }

  // Which ones are new: never announced, or gone for an hour and back
  uint8_t active = 0;
  for (int i = 0; i < alertCount; i++) {
    active |= 1 << alerts[i].type;
    alertLastSeen[alerts[i].type] = now;
  }
  for (int t = 0; t < AL_COUNT; t++) {
    if (!(active & (1 << t)) && now - alertLastSeen[t] > 3600) {
      alertsAnnounced &= ~(1 << t);
    }
  }
}

// Alerts in the list that have not beeped yet.
uint8_t newAlerts() {
  uint8_t mask = 0;
  for (int i = 0; i < alertCount; i++) {
    mask |= 1 << alerts[i].type;
  }
  return mask & ~alertsAnnounced;
}

// Icon placeholder inside a text: a private-use character that forDisplay() turns into
// the two letter cells the icon takes on the display.
String iconChar(uint8_t icon) {
  uint16_t cp = ICON_CODEPOINT + icon;
  String s;
  s += (char)(0xE0 | (cp >> 12));
  s += (char)(0x80 | ((cp >> 6) & 0x3F));
  s += (char)(0x80 | (cp & 0x3F));
  return s;
}

// Alerts and summaries at the start of the scrolling text. Also notes which alerts are new
// (they beep in showScroll()).
String forecastScrollText() {
  evaluateAlerts();
  String text;
  for (int i = 0; i < alertCount; i++) {
    text += iconChar(alerts[i].icon) + " " + alerts[i].text + F("   ");
  }
  pendingNewAlerts = newAlerts();
  if (!FORECAST_ENABLED || !forecastClient.isFresh(time(nullptr)) || !clockIsSet()) {
    return text;
  }
  // Night (0 to 6): no forecast, the current weather (OpenWeatherMap) is enough.
  if (SUMMARY_TODAY && hour() >= 6 && hour() < 10) {
    String summary = daySummary(0);
    if (summary != "") {
      text += String(TF(D_FC_TODAY)) + summary + F("   ");
    }
  }
  if (SUMMARY_TOMORROW && hour() >= 22) {
    String summary = daySummary(1);
    if (summary != "") {
      text += String(TF(D_FC_TOMORROW)) + summary + F("   ");
    }
  }
  return text;
}

// Icon bitmaps (11x8, bit 10 = left column), in flash
static const uint16_t CLOUD[4] PROGMEM = {
  0b00011011100,
  0b01111111110,
  0b11111111111,
  0b01111111110,
};
static const uint16_t SUN_CORE[8] PROGMEM = {
  0, 0, 0b00001110000, 0b00011111000, 0b00001110000, 0, 0, 0};
static const uint16_t SUN_STRAIGHT[8] PROGMEM = {
  0b00000100000, 0, 0, 0b01000000010, 0, 0, 0b00000100000, 0};
static const uint16_t SUN_DIAGONAL[8] PROGMEM = {
  0, 0b00100000100, 0, 0, 0, 0b00100000100, 0, 0};
// Snowflake turning: arms straight, then diagonal
static const uint16_t SNOW_STRAIGHT[8] PROGMEM = {
  0b00000100000,
  0b00000100000,
  0b00010101000,
  0b00111111100,
  0b00010101000,
  0b00000100000,
  0b00000100000,
  0};
static const uint16_t SNOW_DIAGONAL[8] PROGMEM = {
  0b00100000100,
  0b00010001000,
  0b00001110000,
  0b00001110000,
  0b00001110000,
  0b00010001000,
  0b00100000100,
  0};
// Thermometer glass and bulb; the mercury (column 5, rows 1-4) is drawn on top.
static const uint16_t THERMOMETER[8] PROGMEM = {
  0b00001110000,
  0b00001010000,
  0b00001010000,
  0b00001010000,
  0b00001010000,
  0b00011111000,
  0b00011111000,
  0b00001110000};

//************************************************************
// Beep for new alerts
//************************************************************

// Scrolls msg; a short beep first if it brings an alert that never beeped.
void showScroll(const String& msg) {
  if (pendingNewAlerts != 0 && ALERT_BEEP) {
    alertBeep();
  }
  alertsAnnounced |= pendingNewAlerts;
  pendingNewAlerts = 0;
  startScroll(msg);
}

void alertBeep() {
  tone(BUZZER_PIN, 2093, 150);  // C7: short and clear; tone() does not block
}

//************************************************************
// Icons (11x8, bit 10 = left column)
//************************************************************


// rows: PROGMEM bitmap
void drawRows(const uint16_t* rows, int count, int x, int y) {
  for (int r = 0; r < count; r++) {
    for (int c = 0; c < ICON_W; c++) {
      if (pgm_read_word(&rows[r]) & (1 << (ICON_W - 1 - c))) {
        matrix.drawPixel(x + c, y + r, HIGH);
      }
    }
  }
}

// Draws an icon with its top left corner at x, y; step moves the animation.
void drawIcon(uint8_t icon, int x, int y, long step) {
  switch (icon) {
    case ICON_RAIN: {
      drawRows(CLOUD, 4, x, y);
      // Drops in columns 1, 3, 5, 7, 9 falling straight down; every other column is half
      // a fall behind, so they don't line up into a diagonal (which looked like sideways rain).
      for (int i = 0; i < 5; i++) {
        matrix.drawPixel(x + 1 + 2 * i, y + 4 + (step + (i % 2) * 2) % 4, HIGH);
      }
      break;
    }
    case ICON_STORM: {
      drawRows(CLOUD, 4, x, y);
      if (step % 6 < 3) {  // lightning on and off
        matrix.drawPixel(x + 6, y + 4, HIGH);
        matrix.drawPixel(x + 5, y + 5, HIGH);
        matrix.drawPixel(x + 6, y + 5, HIGH);
        matrix.drawPixel(x + 5, y + 6, HIGH);
        matrix.drawPixel(x + 4, y + 7, HIGH);
      }
      // rain on both sides, falling straight down like the rain icon
      matrix.drawPixel(x + 1, y + 4 + step % 4, HIGH);
      matrix.drawPixel(x + 9, y + 4 + step % 4, HIGH);
      break;
    }
    case ICON_SUN:
      drawRows(SUN_CORE, 8, x, y);
      drawRows(step % 4 < 2 ? SUN_STRAIGHT : SUN_DIAGONAL, 8, x, y);
      break;
    case ICON_WIND: {
      static const uint8_t rows[3] = {1, 4, 6};
      for (int i = 0; i < 3; i++) {
        for (int c = 0; c < ICON_W; c++) {
          if ((c + step + i * 2) % 6 < 4) {
            matrix.drawPixel(x + c, y + rows[i], HIGH);
          }
        }
      }
      break;
    }
    case ICON_SNOW:
      drawRows((step / 3) % 2 == 0 ? SNOW_STRAIGHT : SNOW_DIAGONAL, 8, x, y);
      break;
    case ICON_WARMER:
    case ICON_COLDER: {
      // The mercury fills the tube from the bulb up (warmer) or empties it (colder).
      drawRows(THERMOMETER, 8, x, y);
      int level = (step / 2) % 5;  // 0..4 LEDs
      if (icon == ICON_COLDER) {
        level = 4 - level;
      }
      for (int r = 0; r < level; r++) {
        matrix.drawPixel(x + 5, y + 4 - r, HIGH);
      }
      break;
    }
  }
}

// Icon cells inside the scrolling text: forDisplay() writes each icon as two bytes,
// ICON_CELL + 2*icon and ICON_CELL + 2*icon + 1.
boolean isIconCell(char c) {
  return (uint8_t)c >= ICON_CELL && (uint8_t)c < ICON_CELL + 2 * ICON_COUNT;
}

//************************************************************
// Web: test button
//************************************************************

// Made-up text of an alert type (AL_xx), with its icon; the temperature change shows both ways.
String testAlertText(uint8_t type) {
  switch (type) {
    case AL_RAIN: return iconChar(ICON_RAIN) + " " + fillText(D_FC_RAIN, durationText(1800)) + F("   ");
    case AL_STOP: return iconChar(ICON_SUN) + " " + fillText(D_FC_STOP, durationText(2700)) + F("   ");
    case AL_STORM: return iconChar(ICON_STORM) + " " + fillText(D_FC_STORM_IN, durationText(5400)) + F("   ");
    case AL_WIND: return iconChar(ICON_WIND) + " " + fillText(D_FC_WIND, windText(70)) + F("   ");
    case AL_FROST: return iconChar(ICON_SNOW) + " " + fillText(D_FC_FROST, temperatureText(1)) + F("   ");
    case AL_CHANGE:
      return iconChar(ICON_COLDER) + " " + fillText(D_FC_COLDER, temperatureDiffText(-8)) + F("   ") +
             iconChar(ICON_WARMER) + " " + fillText(D_FC_WARMER, temperatureDiffText(7)) + F("   ");
  }
  return "";
}

// Shows a made-up alert of the given type (AL_xx), or of every type (-1), with the beep of
// a new alert. Whatever was scrolling is replaced.
void showTestAlert(int type) {
  String msg = F(" ");
  for (int t = 0; t < AL_COUNT; t++) {
    if (type < 0 || type == t) {
      msg += testAlertText(t);
    }
  }
  if (ALERT_BEEP) {
    alertBeep();
  }
  startScroll(msg);
}
