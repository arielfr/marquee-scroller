/**********************************************
  Scrolling text: every "Text every (min)" a text goes by in parts, in this order:

    Clima -> Noticias -> Fútbol -> F1 -> 3D (OctoPrint)

  - Two sweeps of light over the clock announce the text (startScrollText()); on the hour,
    the sweep of the hour is one of them.
  - Each part comes after a separator: a sweep of light leaves its name behind, the name stays
    a moment and another sweep takes it away (sectionSeparator()). A part with nothing to say is skipped, separator and all.
  - Parts are built when their turn comes (nextScrollPart(), called by loop() whenever no
    text is scrolling), so no text waits in RAM. Match and race events, and "Try" buttons,
    can go in between two parts.
  - The first text after boot waits until every source had its first load: answered, or
    failed (then that part is left out this time). After that "Text every (min)" rules,
    and "Data every (min)" decides when the weather is downloaded again.

  Adding a source: write its text function (empty String = nothing to show) and its
  first-load function (true once its first download was answered or failed), add its title
  (D_SEC_xxx in I18n.h) and add one row to SOURCES below. The order of the rows is the order
  on the display.
***********************************************/

String weatherScrollText();
String newsScrollText();
String printerScrollText();
boolean weatherFirstLoadDone();
boolean printerFirstLoad();

// In flash (PROGMEM), not RAM: read a row with source(i).
const ScrollSource SOURCES[] PROGMEM = {
  {D_SEC_WEATHER, weatherScrollText, weatherFirstLoadDone},
  {D_SEC_NEWS, newsScrollText, weatherFirstLoadDone},  // (downloaded with the weather)
  {D_SEC_FOOTBALL, footballScrollText, footballFirstLoadDone},
  {D_SEC_F1, f1ScrollText, f1FirstLoadDone},
  {D_SEC_PRINTER, printerScrollText, printerFirstLoad},
};
const uint8_t SOURCE_COUNT = sizeof(SOURCES) / sizeof(SOURCES[0]);

ScrollSource source(uint8_t i) {
  ScrollSource row;
  memcpy_P(&row, &SOURCES[i], sizeof(row));
  return row;
}

// Without WiFi or NTP some sources never get to try: the first text goes anyway after this.
const unsigned long FIRST_TEXT_MAX_WAIT_MS = 3 * 60000UL;

uint8_t scrollPartNext = SOURCE_COUNT;  // next part to show (SOURCE_COUNT: none waiting)
boolean firstTextDone = false;
unsigned long firstTextWaitMs = 0;      // when the wait for the first loads began
boolean printerChecked = false;

//************************************************************
// The text and its parts
//************************************************************

// Line-of-light sweeps over the clock before the parts: "the text is coming".
const uint8_t TEXT_SWEEPS = 2;

// Starts a scrolling text: the animation of a special date first, then two sweeps (the one
// of the hour, hourSweep()), then the parts. sweptAlready: sweeps that just went by (the
// one of the hour, when the text comes on the hour), so there are still two in all.
// Called every "Text every (min)" by loop(), and once by runFirstText().
void startScrollText(uint8_t sweptAlready) {
  displayRefreshCount = minutesBetweenScrolling;
  uint8_t party = celebrationsToday();
  if (party != 0) {
    playCelebrations(party);
  }
  drawClock();
  for (uint8_t i = sweptAlready; i < TEXT_SWEEPS; i++) {
    hourSweep();
  }
  scrollPartNext = 0;
  nextScrollPart();
}

// Starts the next part that has something to show, after its separator. False when there
// is none left.
boolean nextScrollPart() {
  while (scrollPartNext < SOURCE_COUNT) {
    if (!displayOn) {
      clearScrollParts();
      return false;
    }
    uint8_t part = scrollPartNext++;
    ScrollSource row = source(part);
    String text = row.text();
    if (part == 0) {
      beepNewAlerts();  // the weather part found the new alerts (alerts.ino)
    }
    if (text.length() > 0) {
      sectionSeparator(row.title);
      startScroll(String(F(" ")) + text);
      return true;
    }
  }
  return false;
}

// Stops the parts still waiting (display off).
void clearScrollParts() {
  scrollPartNext = SOURCE_COUNT;
}

//************************************************************
// First text after boot
//************************************************************

boolean firstTextShown() {
  return firstTextDone;
}

// Called by loop() on every pass: once every source had its first load, shows the first
// text after boot (or the weather error). True when it started something.
boolean runFirstText() {
  if (firstTextDone || !displayOn || scrolling) {
    return false;
  }
  if (!weatherFirstLoadDone()) {
    return false;  // loop() downloads the weather first, in one go
  }
  if (firstTextWaitMs == 0) {
    firstTextWaitMs = millis();
  }
  boolean ready = true;
  for (uint8_t i = 0; i < SOURCE_COUNT; i++) {
    ready = source(i).firstLoad() && ready;  // (every source gets its call)
  }
  if (!ready && millis() - firstTextWaitMs < FIRST_TEXT_MAX_WAIT_MS) {
    return false;  // football and F1 come one request at a time, every few seconds
  }
  firstTextDone = true;
  if (weatherClient.getError() != "") {
    displayRefreshCount = minutesBetweenScrolling;
    startScroll(errorText(weatherClient.getError()));
    return true;
  }
  startScrollText(0);
  return true;
}

// Weather, forecast and news are downloaded together by getWeatherData() (answered or
// failed), which sets lastEpoch at the end.
boolean weatherFirstLoadDone() {
  return lastEpoch != 0;
}

// OctoPrint is otherwise asked once a minute: the first time, right away.
boolean printerFirstLoad() {
  if (OCTOPRINT_ENABLED && !printerChecked) {
    printerClient.getPrinterJobResults();
    printerChecked = true;
  }
  return true;
}

//************************************************************
// Texts of the parts (football and F1: football.ino, f1.ino)
//************************************************************

// Weather: the greeting of the day, alerts and summaries, date, city, the current weather,
// sun and moon, and your message.
String weatherScrollText() {
  String temperature = weatherClient.getTempRounded(0);
  String description = weatherClient.getDescription(0);

  String msg;
  msg.reserve(256);
  msg += celebrationGreetings(celebrationsToday());  // the greeting of the day goes first
  msg += forecastScrollText();  // alerts and the today / tomorrow summary (alerts.ino)

  if (SHOW_DATE) {
    msg += TF(dayId(weekday()));
    if (uiLang == LANG_EN) {
      msg += String(F(", ")) + TF(monthId(month())) + F(" ") + day() + F("  ");
    } else {
      msg += String(F(" ")) + day() + F(" ") + TF(monthId(month())) + F("  ");
    }
  }

  if (SHOW_CITY) {
    msg += weatherClient.getCity(0) + F("  ");
  }

  msg += iconText(ICON_TEMPERATURE) + temperature + getTempSymbol() + F("  ");

  //show high/low temperature
  if (SHOW_HIGHLOW) {
    msg += String(TF(D_MAXMIN)) + weatherClient.getHigh(0) + F("/") + weatherClient.getLow(0) + "" + getTempSymbol() + F("  ");
  }

  if (SHOW_CONDITION) {
    msg += iconText(weatherIcon(weatherClient.getIcon(0))) + description + F("  ");
  }
  if (SHOW_HUMIDITY) {
    msg += iconText(ICON_HUMIDITY) + TF(D_HUMIDITY) + weatherClient.getHumidityRounded(0) + F("%  ");
  }
  if (SHOW_WIND) {
    msg += iconText(ICON_WIND_ARROW) + TF(D_WIND) + weatherClient.getDirectionText(0) + F(" @ ") + weatherClient.getWindRounded(0) + "" + getSpeedSymbol() + F("  ");
  }
  //line to show barometric pressure
  if (SHOW_PRESSURE) {
    msg += String(TF(D_PRESSURE)) + weatherClient.getPressure(0) + getPressureSymbol() + F("  ");
  }
  msg += skyScrollText();  // sunrise / sunset and moon phase, as part of the weather

  if (marqueeMessage != "") {
    msg += iconText(ICON_HEART) + marqueeMessage + F("  ");
  }
  return msg;
}

// Headlines: all of them, or one per text.
String newsScrollText() {
  if (!NEWS_ENABLED || newsClient.count() == 0) {
    return "";
  }
  String msg = iconText(ICON_NEWS);  // a newspaper before each headline
  if (NEWS_PREFIX && newsLabel != "") {
    msg += newsLabel + F(": ");
  }
  if (NEWS_ALL) {
    for (int i = 0; i < newsClient.count(); i++) {
      if (i > 0) {
        msg += F("   ") + iconText(ICON_NEWS);
      }
      msg += newsClient.getTitle(i);
    }
  } else {
    if (newsIndex >= newsClient.count()) {
      newsIndex = 0;
    }
    msg += newsClient.getTitle(newsIndex);
    newsIndex += 1;
  }
  msg += F("  ");
  return msg;
}

// The print in progress (OctoPrint).
String printerScrollText() {
  if (!OCTOPRINT_ENABLED || !printerClient.isPrinting()) {
    return "";
  }
  return iconText(ICON_PRINTER) + printerClient.getFileName() + F(" (") + printerClient.getProgressCompletion() + F("%)  ");
}

//************************************************************
// Separator
//************************************************************

// Separator before each part of the scrolling text ("Clima", "Noticias"...): a curtain. The
// line of light of the hour sweep crosses the display and leaves the name behind it, the
// name stays a moment, and a second sweep takes it away. A name wider than the display
// slides to show its end while it stays.
const int CURTAIN_STEP_MS = 20;   // per column of the sweeps
const int TITLE_HOLD_MS = 1800;   // the name on the display
const int TITLE_PAN_MS = 60;      // per column, when it slides

void sectionSeparator(TextId title) {
  String text = forDisplay(String(TF(title)));
  int textWidth = text.length() * width - spacer;
  int pan = max(0, textWidth - matrix.width());
  int x = pan > 0 ? 0 : (matrix.width() - textWidth) / 2;
  int y = (matrix.height() - 8) / 2;
  for (int b = -3; b <= matrix.width(); b++) {  // in: the name shows left of the band
    paintTitle(text, x, y);
    matrix.fillRect(b, 0, matrix.width(), matrix.height(), LOW);
    paintSweepBand(b);
    matrix.write();
    serviceWait(CURTAIN_STEP_MS);
  }
  if (pan > 0) {
    serviceWait(TITLE_HOLD_MS / 2);
    for (int p = 1; p <= pan; p++) {
      paintTitle(text, x - p, y);
      matrix.write();
      serviceWait(TITLE_PAN_MS);
    }
    serviceWait(TITLE_HOLD_MS / 2);
  } else {
    serviceWait(TITLE_HOLD_MS);
  }
  for (int b = -3; b <= matrix.width(); b++) {  // out: the band takes it away
    paintTitle(text, x - pan, y);
    matrix.fillRect(0, 0, b + 2, matrix.height(), LOW);
    paintSweepBand(b);
    matrix.write();
    serviceWait(CURTAIN_STEP_MS);
  }
  matrix.fillScreen(LOW);
  matrix.write();
}

// The name at x, on a cleared display, without sending it yet.
void paintTitle(const String& text, int x, int y) {
  matrix.fillScreen(LOW);
  for (unsigned int i = 0; i < text.length(); i++) {
    matrix.drawChar(x + i * width, y, text[i], HIGH, LOW, 1);
  }
}
