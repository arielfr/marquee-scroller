/** The MIT License (MIT)

  Copyright (c) 2018 David Payne

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in all
  copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
  SOFTWARE.
*/

/**********************************************
  Edit Settings.h for personalization
***********************************************/

#include "Settings.h"
#include "I18n.h"
#include "FootballClient.h"
#include "F1Client.h"

#define VERSION "3.0"

#define HOSTNAME "CLOCK-"   // WiFi setup hotspot: CLOCK-<chip id>
#define MDNS_NAME "clock"  // http://clock.local, OTA and DHCP hostname
#define WIFI_PORTAL_TIMEOUT_S 180  // setup hotspot stays open 3 minutes, then restart and retry
#define NIGHT_GRACE_MIN 5  // started during night mode: the display stays on this long first
#define CONFIG "/conf.txt"
#define BUZZER_PIN  D2

// (SECS_PER_MIN, numberOfSeconds()... come from TimeLib)

// prototypes
void configModeCallback (WiFiManager *myWiFiManager);
int8_t getWifiQuality();

// LED Settings
int spacer = 1;  // dots between letters
int width = 5 + spacer; // The font width is 5 pixels + spacer
Max72xxPanel matrix = Max72xxPanel(pinCS, numberOfHorizontalDisplays, numberOfVerticalDisplays);
String Wide_Clock_Style = "1";  //1="hh:mm Temp", 2="hh:mm:ss", 3="hh:mm"

// Time
String lastMinute = "xx";
int displayRefreshCount = 1;
long lastEpoch = 0;
long displayOffEpoch = 0;
int scheduledDisplayState = -1;  // night mode: 1 = on, 0 = off, -1 = not evaluated yet (apply right away)
boolean displayOn = true;

// Scrolling text (non-blocking): loop() draws one column at a time, so the web server,
// OTA and night mode keep running while the text goes by.
String scrollText = "";
int scrollFrame = 0;
int scrollFrames = 0;
unsigned long lastScrollStep = 0;
boolean scrolling = false;
boolean offAfterScroll = false;
boolean bootServicesUp = false;
uint32_t matrixRefreshes = 0;  // times the LED chips were configured again (refreshMatrix())
unsigned long nightGraceUntil = 0;  // millis(): night mode waits until then after a start-up  // web server running: start-up waits answer it (boot.ino)  // night mode: turn the display off when the text ends

// What the clock currently shows: it is redrawn only when this changes.
String lastClockDrawn = "";
String lastFace = "";  // clock text last drawn, for the digit roll

// News Client
NewsClient newsClient;
String newsLabel = "";  // newspaper name from NewsSources.h, shown before the headlines
int newsIndex = 0;

// Forecast for the alerts and summaries (alerts.ino)
ForecastClient forecastClient;

// Weather Client
String weatherLanguage = "es";
OpenWeatherMapClient weatherClient(APIKEY, LATITUDE, LONGITUDE, IS_METRIC, weatherLanguage);

// (some) Default Weather Settings
boolean SHOW_DATE = false;
boolean SHOW_CITY = true;
boolean SHOW_CONDITION = true;
boolean SHOW_HUMIDITY = true;
boolean SHOW_WIND = true;
boolean SHOW_PRESSURE = false;
boolean SHOW_HIGHLOW = true;
boolean SHOW_SUN = true;   // next sunrise / sunset (sky.ino)
boolean SHOW_MOON = true;  // moon phase (sky.ino)
boolean HOUR_SWEEP = true;          // a line of light sweeps the display on the hour

// OctoPrint Client
OctoPrintClient printerClient(OctoPrintApiKey, OctoPrintServer, OctoPrintPort, OctoAuthUser, OctoAuthPass);
int printerCount = 0;

ESP8266WebServer server(WEBSERVER_PORT);



// Change the externalLight to the pin you wish to use if other than the Built-in LED
int externalLight = LED_BUILTIN; // LED_BUILTIN is is the built in LED on the Wemos

// What the clock was doing when it last crashed (kept in RTC memory across the reset),
// shown as "last_crash" in /api/status. news_phase: 1 = TLS connect, 2 = reading, 3 = closing.
String lastCrash = "";

extern "C" void custom_crash_callback(struct rst_info* info, uint32_t stack, uint32_t stackEnd) {
  uint32_t data[6] = { 0xC0FFEE01, info->reason, info->exccause, info->epc1, ESP.getFreeHeap(), 0 };
  uint32_t phase = 0;
  ESP.rtcUserMemoryRead(8, &phase, sizeof(phase));
  data[5] = phase;
  ESP.rtcUserMemoryWrite(0, data, sizeof(data));
}

void readLastCrash() {
  uint32_t data[6] = {0};
  ESP.rtcUserMemoryRead(0, data, sizeof(data));
  if (data[0] == 0xC0FFEE01) {
    lastCrash = String(F("reason=")) + data[1] + F(" exccause=") + data[2] + F(" epc1=0x") + String(data[3], HEX) +
                F(" heap=") + data[4] + F(" news_phase=") + data[5];
    data[0] = 0;
    ESP.rtcUserMemoryWrite(0, data, sizeof(data));
  }
  uint32_t phase = 0;
  ESP.rtcUserMemoryWrite(8, &phase, sizeof(phase));
}

void setup() {
  Serial.begin(115200);
  readLastCrash();
  mountFileSystem();
  delay(10);

  // Initialize digital pin for LED
  pinMode(externalLight, OUTPUT);

  // new line after the boot garbage of the serial port
  Serial.println();

  readCityIds();

  Serial.println(String(F("Numero de LEDS a mostrar: ")) + String(numberOfHorizontalDisplays));
  // initialize display
  matrix.setIntensity(0); // Use a value between 0 and 15 for brightness

  int maxPos = numberOfHorizontalDisplays * numberOfVerticalDisplays;

  for (int i = 0; i < maxPos; i++) {
    matrix.setRotation(i, ledRotation);
    matrix.setPosition(i, maxPos - i - 1, 0);
  }

  Serial.println(F("Matriz creada"));
  matrix.fillScreen(LOW); // show black
  matrix.cp437(true);  // font glyph numbering used by forDisplay() (e.g. the degree sign)
  bootLedTest();  // LED test with the start-up melody, ends on "hola" (boot.ino)

  // WiFiManager: only needed here (setup hotspot when there is no known network)
  WiFiManager wifiManager;
  wifiManager.setAPCallback(configModeCallback);
  // Without a timeout a power cut leaves the clock stuck in the setup hotspot
  // (the router boots slower than the clock). autoConnect() returns false and we restart.
  wifiManager.setConfigPortalTimeout(WIFI_PORTAL_TIMEOUT_S);
  WiFi.hostname(MDNS_NAME);

  String hostname(HOSTNAME);
  hostname += String(ESP.getChipId(), HEX);
  // The saved network first, with the WiFi animation; without one (or if it does not answer)
  // WiFiManager opens the setup hotspot.
  if (!bootConnectWifi(20000) && !wifiManager.autoConnect((const char *)hostname.c_str())) {
    delay(3000);
    WiFi.disconnect(true);
    ESP.reset();
    delay(5000);
  }
  bootShowConnected();  // WiFi icon + check mark (boot.ino)

  // Time comes from NTP; the zone rules (incl. daylight saving) were applied by readCityIds()
  startNtpClock();
  Serial.println(String(F("Hora NTP ")) + String(clockIsSet() ? "sincronizada" : "pendiente") + F(" (") + timeZoneLabel(TIME_ZONE) + F(")"));

  // print the received signal strength:
  Serial.print(F("Signal Strength (RSSI): "));
  Serial.print(getWifiQuality());
  Serial.println(F("%"));

  if (ENABLE_OTA) {
    ArduinoOTA.onStart([]() {
    });
    ArduinoOTA.onEnd([]() {
    });
    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
      Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
    });
    ArduinoOTA.onError([](ota_error_t error) {
      Serial.printf("Error[%u]: ", error);
      if (error == OTA_AUTH_ERROR) Serial.println(F("Fallo Autorizacion"));
      else if (error == OTA_BEGIN_ERROR) Serial.println(F("Fallo al empezar"));
      else if (error == OTA_CONNECT_ERROR) Serial.println(F("Fallo al conectar"));
      else if (error == OTA_RECEIVE_ERROR) Serial.println(F("Fallo al recibir"));
      else if (error == OTA_END_ERROR) Serial.println(F("Fallo al terminar"));
    });
    ArduinoOTA.setHostname(MDNS_NAME);  // also starts mDNS as clock.local
    if (OTA_Password != "") {
      ArduinoOTA.setPassword(((const char *)OTA_Password.c_str()));
    }
    ArduinoOTA.begin();
  }

  if (WEBSERVER_ENABLED) {
    registerWebRoutes();  // pages, forms and actions: see web.ino
    // Start the server
    server.begin();
    if (!ENABLE_OTA) {
      MDNS.begin(MDNS_NAME);  // ArduinoOTA starts mDNS when OTA is enabled
    }
    MDNS.addService("http", "tcp", WEBSERVER_PORT);
    bootServicesUp = true;
    Serial.println(F("Servidor iniciado"));
    // Print the IP address
    String webAddress = "http://" + WiFi.localIP().toString() + ":" + String(WEBSERVER_PORT) + "/";
    Serial.println(String(F("Use this URL : ")) + webAddress);
    scrollMessage(" v" + String(VERSION) + "  " + iconText(ICON_WIFI) + WiFi.localIP().toString() + "  " + iconText(ICON_HOME) + String(MDNS_NAME) + ".local  ");
  } else {
    Serial.println(F("La interfaz Web esta desactivada"));
    scrollMessage(TF(D_WEB_OFF));
  }

  bootRollToTime();  // "--:--" until NTP answers, then the digits roll into the time (boot.ino)
  flashLED(1, 500);
  // Restarted (or plugged in) at night: show the clock a few minutes before night mode turns
  // the display off, so it doesn't go dark right after starting.
  nightGraceUntil = millis() + NIGHT_GRACE_MIN * 60000UL;
}

//************************************************************
// Main loop
//************************************************************
void loop() {
  if (WEBSERVER_ENABLED) {
    server.handleClient();
  }
  if (ENABLE_OTA) {
    ArduinoOTA.handle();
  } else {
    MDNS.update();
  }

  if (runPendingCelebration()) {
    return;  // "Try" of a special date (web)
  }
  if (runPendingFootball()) {
    return;  // match event once the text has gone by, or "Try" (football.ino)
  }
  if (runPendingF1()) {
    return;  // race event once the text has gone by, or "Try" (f1.ino)
  }
  if (scrolling) {
    // The text uses the whole display: advance it and come back on the next pass.
    scrollStep();
    checkDisplay();
    return;
  }

  //Get some Weather Data to serve
  boolean downloaded = false;
  if ((getMinutesFromLastRefresh() >= minutesBetweenDataRefresh) || lastEpoch == 0) {
    getWeatherData();
    downloaded = true;
  }
  checkDisplay(); // this will see if we need to turn it on or off for night mode.
  if (scrolling) {
    return;  // night mode started its "good night": nothing may replace it
  }
  if (!downloaded) {
    // Football and Formula 1: at most one ESPN request per pass, never in the same pass as
    // the weather download
    if (!footballLoop()) {
      f1Loop();
    }
    if (runPendingFootball() || runPendingF1()) {
      return;
    }
  }

  if (lastMinute != zeroPad(minute())) {
    lastMinute = zeroPad(minute());
    if (displayOn) {
      refreshMatrix();  // once a minute, so a glitch of the LED chips never lasts
    }

    if (OCTOPRINT_ENABLED) {
      if (displayOn && ((printerClient.isOperational() || printerClient.isPrinting()) || printerCount == 0)) {
        // This should only get called if the printer is actually running or if it has been 2 minutes since last check
        printerClient.getPrinterJobResults();
      }
      printerCount += 1;
      if (printerCount > 2) {
        printerCount = 0;
      }
    }

    // Nothing to scroll while the display is off (night mode)
    if (displayOn) {
      if (HOUR_SWEEP && minute() == 0 && clockIsSet()) {
        drawClock();   // the new hour rolls in first
        hourSweep();
      }
      if (weatherClient.getError() != "") {
        startScroll(errorText(weatherClient.getError()));
        return;
      }
      // Special date: at 00:00 right away, and its animation before every text of the day
      uint8_t party = celebrationsToday();
      boolean midnight = party != 0 && hour() == 0 && minute() == 0;
      displayRefreshCount--;
      if (displayRefreshCount <= 0 || midnight) {
        displayRefreshCount = minutesBetweenScrolling;
        if (party != 0) {
          playCelebrations(party);
        }
        showScroll(buildScrollMessage());
        return;
      }
    }
  }

  drawClock();
}

// The text that scrolls every "Minutes Between Scrolling": weather, message, news, OctoPrint.
String buildScrollMessage() {
  String temperature = weatherClient.getTempRounded(0);
  String description = weatherClient.getDescription(0);

  String msg;
  msg.reserve(256);
  msg += F(" ");
  msg += celebrationGreetings(celebrationsToday());  // the greeting of the day goes first
  msg += forecastScrollText();  // alerts and the today / tomorrow summary (alerts.ino)
  msg += footballScrollText();  // live score, today's result, next match (football.ino)
  msg += f1ScrollText();        // session being driven, results of the day, next sessions (f1.ino)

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

  if (NEWS_ENABLED && newsClient.count() > 0) {
    // a newspaper before each headline
    msg += F("  ") + iconText(ICON_NEWS);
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
  }
  if (OCTOPRINT_ENABLED && printerClient.isPrinting()) {
    msg += String(F("  ")) + iconText(ICON_PRINTER) + printerClient.getFileName() + F(" ");
    msg += String(F("(")) + printerClient.getProgressCompletion() + F("%)  ");
  }
  return msg;
}

// Draws the clock, but only when what it shows changed (time, blinking ":", PM dot,
// OctoPrint progress bar). Before, it was redrawn on every pass of loop().
void drawClock() {
  String currentTime = clockFace();
  String shown = currentTime + "|" + String(IS_PM && isPM());
  if (OCTOPRINT_ENABLED && OCTOPRINT_PROGRESS && printerClient.isPrinting()) {
    shown += "|" + printerClient.getProgressCompletion();
  }
  if (shown == lastClockDrawn) {
    return;
  }
  lastClockDrawn = shown;
  if (digitsChanged(lastFace, currentTime)) {
    rollClock(lastFace, currentTime);  // a new minute: the digits that change roll up
  } else {
    paintCentered(currentTime, true);
    matrix.write();
  }
  lastFace = currentTime;
}

// What the clock shows: "HH:MM" (blinking colon), plus temperature or seconds on wide displays.
String clockFace() {
  String currentTime = hourMinutes(false);

  if (numberOfHorizontalDisplays >= 8) {
    if (Wide_Clock_Style == "1") {
      // On Wide Display -- show the current temperature as well
      String currentTemp = weatherClient.getTempRounded(0);
      String timeSpacer = "  ";
      if (currentTemp.length() >= 3) {
        timeSpacer = " ";
      }
      currentTime += timeSpacer + currentTemp + getTempSymbol();
    }
    if (Wide_Clock_Style == "2") {
      currentTime += secondsIndicator(false) + zeroPad(second());
    }
  }
  return currentTime;
}

// On the hour: a band of light crosses the display over the clock, left to right (~0.6 s).
void hourSweep() {
  String face = clockFace();
  for (int x = -3; x <= matrix.width(); x++) {
    paintCentered(face, true);
    matrix.fillRect(x, 0, 2, 8, HIGH);   // the band
    for (int r = 0; r < 8; r += 2) {     // a sparkling edge behind it
      matrix.drawPixel(x - 1, r + (x & 1), HIGH);
    }
    matrix.write();
    serviceWait(16);
  }
  paintCentered(face, true);
  matrix.write();
}

// Night mode fade: the clock appears (in) or disappears (out) LED by LED in random order while
// the brightness goes up or down (~1.4 s; the web server keeps answering meanwhile).
void fadeClock(boolean in) {
  const int total = matrix.width() * 8;
  uint8_t hidden[16 * 8];  // one bit per LED (16 modules at most)
  memset(hidden, in ? 0xFF : 0, sizeof(hidden));
  int hiddenCount = in ? total : 0;
  String face = clockFace();
  const int STEPS = 30;
  for (int s = 0; s <= STEPS; s++) {
    int target = in ? total * (STEPS - s) / STEPS : total * s / STEPS;
    while (hiddenCount < target) {
      int i = random(total);
      if (!(hidden[i / 8] & (1 << (i % 8)))) {
        hidden[i / 8] |= 1 << (i % 8);
        hiddenCount++;
      }
    }
    while (hiddenCount > target) {
      int i = random(total);
      if (hidden[i / 8] & (1 << (i % 8))) {
        hidden[i / 8] &= ~(1 << (i % 8));
        hiddenCount--;
      }
    }
    matrix.setIntensity(displayIntensity * (in ? s : STEPS - s) / STEPS);
    paintCentered(face, true);
    for (int i = 0; i < total; i++) {
      if (hidden[i / 8] & (1 << (i % 8))) {
        matrix.drawPixel(i / 8, i % 8, LOW);
      }
    }
    matrix.write();
    serviceWait(45);
  }
  matrix.setIntensity(displayIntensity);
  invalidateClock();
}

// True when some digit differs between two clock faces of the same length.
boolean digitsChanged(const String& before, const String& after) {
  if (before.length() == 0 || before.length() != after.length()) {
    return false;
  }
  for (unsigned int i = 0; i < after.length(); i++) {
    if (isDigit(before[i]) && isDigit(after[i]) && before[i] != after[i]) {
      return true;
    }
  }
  return false;
}

// Odometer: every digit that changes slides up and the new one comes in from below
// (8 frames, ~0.2 s). The rest of the clock stays still.
void rollClock(const String& before, const String& after) {
  int x0 = (matrix.width() - after.length() * width) / 2;
  for (int sub = 1; sub <= 8; sub++) {
    matrix.fillScreen(LOW);
    for (unsigned int i = 0; i < after.length(); i++) {
      int x = x0 + i * width;
      char was = before[i], now = after[i];
      if (isDigit(was) && isDigit(now) && was != now) {
        matrix.drawChar(x, -sub, was, HIGH, HIGH, 1);  // (fg == bg: transparent)
        matrix.drawChar(x, 8 - sub, now, HIGH, HIGH, 1);
      } else {
        matrix.drawChar(x, 0, now, HIGH, HIGH, 1);
      }
    }
    paintClockExtras();
    matrix.write();
    if (sub < 8) {
      serviceWait(22);
    }
  }
}

// Forces the clock to be redrawn on the next pass (after a scroll or anything else
// that drew on the display).
void invalidateClock() {
  lastClockDrawn = "";
  lastFace = "";  // (no roll: whatever is on the display is not the clock)
}

String hourMinutes(boolean isRefresh) {
  if (!clockIsSet()) {
    return "--:--";  // NTP has not answered yet: never show a made-up time
  }
  if (IS_24HOUR) {
    return zeroPad(hour()) + secondsIndicator(isRefresh) + zeroPad(minute());  // "00:15", "07:05"
  } else {
    return String(hourFormat12()) + secondsIndicator(isRefresh) + zeroPad(minute());
  }
}

String secondsIndicator(boolean isRefresh) {
  String rtnValue = F(":");
  if (isRefresh == false && (flashOnSeconds && (second() % 2) == 0)) {
    rtnValue = F(" ");
  }
  return rtnValue;
}

//***********************************************************************
void getWeatherData() //client function to send/receive GET request data.
{
  digitalWrite(externalLight, LOW);
  matrix.fillScreen(LOW); // show black
  Serial.println();

  if (displayOn) {
    // only pull the weather data if display is on
    if (clockIsSet()) {
      centerPrint(hourMinutes(true), true);
    } else {
      centerPrint("...");
    }
    matrix.drawPixel(0, 7, HIGH);
    matrix.drawPixel(0, 6, HIGH);
    matrix.drawPixel(0, 5, HIGH);
    matrix.write();

    weatherClient.updateWeather();
    if (weatherClient.getError() != "") {
      startScroll(errorText(weatherClient.getError()));
    }
  }

  if (FORECAST_ENABLED && displayOn) {
    // loading column on the left: weather rows 7-5, forecast 4-3, news 2-0
    matrix.drawPixel(0, 4, HIGH);
    matrix.drawPixel(0, 3, HIGH);
    matrix.write();
    forecastClient.update();
  }

  // The time itself is kept in sync by NTP in the background (see TimeFormat.cpp)
  lastEpoch = now();

  if (NEWS_ENABLED && displayOn) {
    matrix.drawPixel(0, 2, HIGH);
    matrix.drawPixel(0, 1, HIGH);
    matrix.drawPixel(0, 0, HIGH);
    matrix.write();
    Serial.println(String(F("Obteniendo noticias de ")) + NEWS_SOURCE);
    newsClient.update();
  }

  Serial.println(String(F("Version: ")) + String(VERSION));
  Serial.println();
  invalidateClock();  // the loading pixels were drawn over the clock
  digitalWrite(externalLight, HIGH);
}

void configModeCallback (WiFiManager *myWiFiManager) {
  Serial.println(F("Modo de Configuracion"));
  Serial.println(WiFi.softAPIP());
  Serial.println(F("Wifi Manager"));
  Serial.println(F("Por favor conectar a AP"));
  Serial.println(myWiFiManager->getConfigPortalSSID());
  Serial.println(F("Para entrar a la configuracion del WIFI"));
  scrollMessage(String(F(" ")) + iconText(ICON_PHONE) + TF(D_CONNECT_AP) + String(myWiFiManager->getConfigPortalSSID()));
  centerPrint("wifi");
}

void flashLED(int number, int delayTime) {
  for (int inx = 0; inx < number; inx++) {
    tone(BUZZER_PIN, 440, delayTime);
    delay(delayTime);
    digitalWrite(externalLight, LOW);
    delay(delayTime);
    digitalWrite(externalLight, HIGH);
    delay(delayTime);
  }
  noTone(BUZZER_PIN);
}

String getTempSymbol() {
  String rtnValue = F("F");
  if (IS_METRIC) {
    rtnValue = F("C");
  }
  return rtnValue;
}

String getSpeedSymbol() {
  String rtnValue = F("mph");
  if (IS_METRIC) {
    rtnValue = F("kph");
  }
  return rtnValue;
}

String getPressureSymbol()
{
  String rtnValue = "";
  if (IS_METRIC)
  {
    rtnValue = F("mb");
  }
  return rtnValue;
}

// converts the dBm to a range between 0 and 100%
int8_t getWifiQuality() {
  int32_t dbm = WiFi.RSSI();
  if (dbm <= -100) {
    return 0;
  } else if (dbm >= -50) {
    return 100;
  } else {
    return 2 * (dbm + 100);
  }
}

String getTimeTillUpdate() {
  String rtnValue = "";

  long timeToUpdate = (((minutesBetweenDataRefresh * 60) + lastEpoch) - now());

  int hours = numberOfHours(timeToUpdate);
  int minutes = numberOfMinutes(timeToUpdate);
  int seconds = numberOfSeconds(timeToUpdate);

  rtnValue += String(hours) + ":";
  if (minutes < 10) {
    rtnValue += F("0");
  }
  rtnValue += String(minutes) + ":";
  if (seconds < 10) {
    rtnValue += F("0");
  }
  rtnValue += String(seconds);

  return rtnValue;
}

int getMinutesFromLastRefresh() {
  int minutes = (now() - lastEpoch) / 60;
  return minutes;
}

int getMinutesFromLastDisplay() {
  int minutes = (now() - displayOffEpoch) / 60;
  return minutes;
}

// Sends the whole configuration to the MAX7219 chips again (they can't be read back). A dip
// in the 5 V supply (many LEDs at high brightness, a weak USB charger) resets them to their
// power-on state: off, scanning one row. Without this the display stayed black although the
// clock kept "drawing" on it.
void refreshMatrix() {
  matrix.reset();                       // display test off, all rows, no decoding, on
  matrix.setIntensity(displayIntensity);
  matrix.write();                       // the current picture again
  matrixRefreshes++;
}

void enableDisplay(boolean enable) {
  displayOn = enable;
  offAfterScroll = false;
  if (enable) {
    if (getMinutesFromLastDisplay() >= minutesBetweenDataRefresh) {
      // The display has been off longer than the minutes between refresh -- need to get fresh data
      lastEpoch = 0; // this should force a data pull of the weather
      displayOffEpoch = 0;  // reset
    }
    refreshMatrix();  // (not just shutdown(false): the chips may have reset meanwhile)
    invalidateClock();
    Serial.println(String(F("El display fue prendido: ")) + String(now()));
  } else {
    matrix.shutdown(true);
    scrolling = false;
    Serial.println(String(F("El Display fue apagado: ")) + String(now()));
    displayOffEpoch = lastEpoch;
  }
}

// "HH:MM" -> minutes since midnight, or -1 if empty/invalid.
int minutesOfDay(const String& hhmm) {
  if (hhmm.length() != 5 || hhmm.charAt(2) != ':') {
    return -1;
  }
  int h = hhmm.substring(0, 2).toInt();
  int m = hhmm.substring(3, 5).toInt();
  if (h < 0 || h > 23 || m < 0 || m > 59) {
    return -1;
  }
  return h * 60 + m;
}

// Night mode: the display is on from timeDisplayTurnsOn until timeDisplayTurnsOff
// (the range may cross midnight). The state is checked by range, not by matching the
// exact minute, so a reboot or a long scroll during the switch minute can't skip it.
// It only acts when the scheduled state changes, so turning the display on/off by hand
// from the web lasts until the next switch time.
void checkDisplay() {
  if (!clockIsSet()) {
    return; // without NTP time the schedule would be wrong
  }
  int onAt = minutesOfDay(timeDisplayTurnsOn);
  int offAt = minutesOfDay(timeDisplayTurnsOff);
  if (onAt < 0 || offAt < 0 || onAt == offAt) {
    scheduledDisplayState = -1; // schedule disabled: display stays as it is
    return;
  }
  int nowAt = hour() * 60 + minute();
  boolean shouldBeOn = (onAt < offAt) ? (nowAt >= onAt && nowAt < offAt)
                                      : (nowAt >= onAt || nowAt < offAt);
  int state = shouldBeOn ? 1 : 0;
  if (!shouldBeOn && displayOn && millis() < nightGraceUntil) {
    return;  // just started: night mode waits (the state is not taken, so it applies later)
  }
  if (state == scheduledDisplayState) {
    return; // no switch since the last check: keep any manual change
  }
  scheduledDisplayState = state;
  if (shouldBeOn != displayOn) {
    Serial.println(String("Horario: ") + (shouldBeOn ? "prender" : "apagar") + F(" el display (") + zeroPad(hour()) + F(":") + zeroPad(minute()) + F(")"));
    if (shouldBeOn) {
      matrix.fillScreen(LOW);  // (the chips still hold last night's picture)
      enableDisplay(true);
      fadeClock(true);  // the clock appears LED by LED while the brightness goes up
    } else {
      // "Good night" with the sleeping moon, and off once it has gone by (scrollStep())
      startScroll(String(F(" ")) + iconText(ICON_SLEEP) + TF(D_GOOD_NIGHT) + F("  "));
      offAfterScroll = true;
    }
  }
}

// Error text for the display: a "no WiFi" icon when the WiFi is down, a warning otherwise.
String errorText(const String& error) {
  return String(F(" ")) + iconText(WiFi.status() == WL_CONNECTED ? ICON_WARNING : ICON_NO_WIFI) + error;
}

// Mounts LittleFS. Firmware before 2.17 used SPIFFS on the same flash area: the first time
// this runs, conf.txt is read from SPIFFS, the area is formatted as LittleFS and the file
// is written back, so the settings (API keys, location...) survive the update.
// Auto-format is off for both: a failed mount must never wipe the other format's data.
void mountFileSystem() {
  LittleFSConfig littleFsConfig;
  littleFsConfig.setAutoFormat(false);
  LittleFS.setConfig(littleFsConfig);
  if (LittleFS.begin()) {
    return;
  }

  Serial.println(F("LittleFS no montado: buscando configuracion en SPIFFS"));
  String oldConfig = "";
  SPIFFSConfig spiffsConfig;
  spiffsConfig.setAutoFormat(false);
  SPIFFS.setConfig(spiffsConfig);
  if (SPIFFS.begin()) {
    File old = SPIFFS.open(CONFIG, "r");
    if (old) {
      oldConfig = old.readString();
      old.close();
    }
    SPIFFS.end();
  }

  LittleFS.format();
  if (!LittleFS.begin()) {
    Serial.println(F("No se pudo montar LittleFS"));
    return;
  }
  if (oldConfig.length() > 0) {
    File migrated = LittleFS.open(CONFIG, "w");
    if (migrated) {
      migrated.print(oldConfig);
      migrated.close();
    }
  }
}

void writeCityIds() {
  sanitizeSettings();
  // Save the settings to the file system so they survive a power cut.
  File f = LittleFS.open(CONFIG, "w");
  if (!f) {
    Serial.println(F("Fallo al abrir el archivo"));
  } else {
    Serial.println(F("Guardando configuraciones..."));
    f.println("timeZone=" + TIME_ZONE);
    f.println("APIKEY=" + APIKEY);
    f.println("latitude=" + String(LATITUDE));
    f.println("longitude=" + String(LONGITUDE));
    f.println("marqueeMessage=" + marqueeMessage);
    f.println("newsSource=" + NEWS_SOURCE);
    f.println("timeDisplayTurnsOn=" + timeDisplayTurnsOn);
    f.println("timeDisplayTurnsOff=" + timeDisplayTurnsOff);
    f.println("ledIntensity=" + String(displayIntensity));
    f.println("scrollSpeed=" + String(displayScrollSpeed));
    f.println("isNews=" + String(NEWS_ENABLED));
    f.println("newsHours=" + String(NEWS_HOURS));
    f.println("newsAll=" + String(NEWS_ALL));
    f.println("newsPrefix=" + String(NEWS_PREFIX));
    f.println("newsWiden=" + String(NEWS_WIDEN));
    f.println("newsExclude=" + NEWS_EXCLUDE);
    f.println("isFlash=" + String(flashOnSeconds));
    f.println("is24hour=" + String(IS_24HOUR));
    f.println("isPM=" + String(IS_PM));
    f.println("wideclockformat=" + Wide_Clock_Style);
    f.println("isMetric=" + String(IS_METRIC));
    f.println("refreshRate=" + String(minutesBetweenDataRefresh));
    f.println("minutesBetweenScrolling=" + String(minutesBetweenScrolling));
    f.println("isOctoPrint=" + String(OCTOPRINT_ENABLED));
    f.println("isOctoProgress=" + String(OCTOPRINT_PROGRESS));
    f.println("octoKey=" + OctoPrintApiKey);
    f.println("octoServer=" + OctoPrintServer);
    f.println("octoPort=" + String(OctoPrintPort));
    f.println("octoUser=" + OctoAuthUser);
    f.println("octoPass=" + OctoAuthPass);
    f.println("SHOW_CITY=" + String(SHOW_CITY));
    f.println("SHOW_CONDITION=" + String(SHOW_CONDITION));
    f.println("SHOW_HUMIDITY=" + String(SHOW_HUMIDITY));
    f.println("SHOW_WIND=" + String(SHOW_WIND));
    f.println("SHOW_PRESSURE=" + String(SHOW_PRESSURE));
    f.println("SHOW_HIGHLOW=" + String(SHOW_HIGHLOW));
    f.println("SHOW_DATE=" + String(SHOW_DATE));
    f.print(F("SHOW_SUN=")); f.println(SHOW_SUN);
    f.print(F("partyXmas=")); f.println(CELEBRATE_XMAS);
    f.print(F("partyNewYear=")); f.println(CELEBRATE_NEW_YEAR);
    f.print(F("partyPi=")); f.println(CELEBRATE_PI);
    f.print(F("partySolstice=")); f.println(CELEBRATE_SOLSTICE);
    f.print(F("partyHalloween=")); f.println(CELEBRATE_HALLOWEEN);
    f.print(F("partyBirthdays=")); f.println(CELEBRATE_BIRTHDAYS);
    for (int i = 0; i < birthdayCount; i++) {  // "bday=25/12|Ana"
      f.print(F("bday="));
      f.print(birthdays[i].day);
      f.print('/');
      f.print(birthdays[i].month);
      f.print('|');
      f.println(birthdays[i].name);
    }
    f.print(F("hourSweep=")); f.println(HOUR_SWEEP);
    f.print(F("SHOW_MOON=")); f.println(SHOW_MOON);
    f.println(String(F("language=")) + FPSTR(T(T_HTML_LANG)));
    f.print(F("fcOn=")); f.println(FORECAST_ENABLED);
    f.print(F("fcRain=")); f.println(ALERT_RAIN);
    f.print(F("fcStop=")); f.println(ALERT_RAIN_STOP);
    f.print(F("fcStorm=")); f.println(ALERT_STORM);
    f.print(F("fcWind=")); f.println(ALERT_WIND);
    f.print(F("fcWindKmh=")); f.println(ALERT_WIND_KMH);
    f.print(F("fcFrost=")); f.println(ALERT_FROST);
    f.print(F("fcChange=")); f.println(ALERT_CHANGE);
    f.print(F("fcTomorrow=")); f.println(SUMMARY_TOMORROW);
    f.print(F("fcToday=")); f.println(SUMMARY_TODAY);
    f.print(F("fcBeep=")); f.println(ALERT_BEEP);
    f.print(F("fbOn=")); f.println(FOOTBALL_ENABLED);
    f.print(F("fbLeague=")); f.println(FOOTBALL_LEAGUE);
    f.print(F("fbTeam=")); f.println(FOOTBALL_TEAM_ID);
    f.print(F("fbTeamName=")); f.println(FOOTBALL_TEAM_NAME);
    f.print(F("fbKick=")); f.println(FOOTBALL_KICKOFF);
    f.print(F("fbHalf=")); f.println(FOOTBALL_HALFTIME);
    f.print(F("fbFinal=")); f.println(FOOTBALL_FINAL);
    f.print(F("fbGoals=")); f.println(FOOTBALL_GOALS);
    f.print(F("fbNext=")); f.println(FOOTBALL_NEXT);
    f.print(F("fbResult=")); f.println(FOOTBALL_RESULT);
    f.print(F("fbBeep=")); f.println(FOOTBALL_BEEP);
    f.print(F("f1On=")); f.println(F1_ENABLED);
    f.print(F("f1Driver=")); f.println(F1_DRIVER_ID);
    f.print(F("f1DriverName=")); f.println(F1_DRIVER_NAME);
    f.print(F("f1Start=")); f.println(F1_START);
    f.print(F("f1Pole=")); f.println(F1_POLE);
    f.print(F("f1Winner=")); f.println(F1_WINNER);
    f.print(F("f1Sprint=")); f.println(F1_FOLLOW_SPRINT);
    f.print(F("f1Next=")); f.println(F1_NEXT);
    f.print(F("f1Count=")); f.println(F1_COUNTDOWN);
    f.print(F("f1Result=")); f.println(F1_RESULT);
    f.print(F("f1Beep=")); f.println(F1_BEEP);
  }
  f.close();
  readCityIds();
  weatherClient.updateLocation(LATITUDE, LONGITUDE);
  return;
}

void readCityIds() {
  if (LittleFS.exists(CONFIG) == false) {
    Serial.println(F("El archivo de configuraciones todavia no existe"));
    writeCityIds();
    return;
  }
  birthdayCount = 0;  // the list is read again from conf.txt
  File fr = LittleFS.open(CONFIG, "r");
  String line;
  while (fr.available()) {
    line = fr.readStringUntil('\n');
    if (line.indexOf("timeZone=") >= 0) {
      TIME_ZONE = line.substring(line.lastIndexOf("timeZone=") + 9);
      TIME_ZONE.trim();
    }
    if (line.indexOf("APIKEY=") >= 0) {
      APIKEY = line.substring(line.lastIndexOf("APIKEY=") + 7);
      APIKEY.trim();
    }
    if (line.indexOf("latitude=") >= 0) {
      LATITUDE = line.substring(line.lastIndexOf("latitude=") + 9);
      LATITUDE.trim();
    }
    if (line.indexOf("longitude=") >= 0) {
      LONGITUDE = line.substring(line.lastIndexOf("longitude=") + 10);
      LONGITUDE.trim();
    }
    if (line.indexOf("newsSource=") >= 0) {
      NEWS_SOURCE = line.substring(line.lastIndexOf("newsSource=") + 11);
      NEWS_SOURCE.trim();
    }
    if (line.indexOf("isNews=") >= 0) {
      NEWS_ENABLED = line.substring(line.lastIndexOf("isNews=") + 7).toInt();
    }
    // (newsApiKey= of the old NewsAPI version is ignored: RSS feeds need no key)
    if (line.startsWith(F("newsHours="))) {
      NEWS_HOURS = line.substring(10).toInt();
    }
    // (newsCount= of older versions is ignored: always NEWS_MAX_ITEMS headlines)
    if (line.startsWith(F("newsAll="))) {
      NEWS_ALL = line.substring(8).toInt();
    }
    if (line.startsWith(F("newsPrefix="))) {
      NEWS_PREFIX = line.substring(11).toInt();
    }
    if (line.startsWith(F("newsWiden="))) {
      NEWS_WIDEN = line.substring(10).toInt();
    }
    if (line.startsWith(F("newsExclude="))) {
      NEWS_EXCLUDE = line.substring(12);
      NEWS_EXCLUDE.trim();
    }
    if (line.indexOf("isFlash=") >= 0) {
      flashOnSeconds = line.substring(line.lastIndexOf("isFlash=") + 8).toInt();
    }
    if (line.indexOf("is24hour=") >= 0) {
      IS_24HOUR = line.substring(line.lastIndexOf("is24hour=") + 9).toInt();
    }
    if (line.indexOf("isPM=") >= 0) {
      IS_PM = line.substring(line.lastIndexOf("isPM=") + 5).toInt();
    }
    if (line.indexOf("wideclockformat=") >= 0) {
      Wide_Clock_Style = line.substring(line.lastIndexOf("wideclockformat=") + 16);
      Wide_Clock_Style.trim();
    }
    if (line.indexOf("isMetric=") >= 0) {
      IS_METRIC = line.substring(line.lastIndexOf("isMetric=") + 9).toInt();
    }
    if (line.indexOf("refreshRate=") >= 0) {
      minutesBetweenDataRefresh = line.substring(line.lastIndexOf("refreshRate=") + 12).toInt();
      if (minutesBetweenDataRefresh == 0) {
        minutesBetweenDataRefresh = 15; // can't be zero
      }
    }
    if (line.indexOf("minutesBetweenScrolling=") >= 0) {
      displayRefreshCount = 1;
      minutesBetweenScrolling = line.substring(line.lastIndexOf("minutesBetweenScrolling=") + 24).toInt();
    }
    if (line.indexOf("marqueeMessage=") >= 0) {
      marqueeMessage = line.substring(line.lastIndexOf("marqueeMessage=") + 15);
      marqueeMessage.trim();
    }
    if (line.indexOf("timeDisplayTurnsOn=") >= 0) {
      timeDisplayTurnsOn = line.substring(line.lastIndexOf("timeDisplayTurnsOn=") + 19);
      timeDisplayTurnsOn.trim();
    }
    if (line.indexOf("timeDisplayTurnsOff=") >= 0) {
      timeDisplayTurnsOff = line.substring(line.lastIndexOf("timeDisplayTurnsOff=") + 20);
      timeDisplayTurnsOff.trim();
    }
    if (line.indexOf("ledIntensity=") >= 0) {
      displayIntensity = line.substring(line.lastIndexOf("ledIntensity=") + 13).toInt();
    }
    if (line.indexOf("scrollSpeed=") >= 0) {
      displayScrollSpeed = line.substring(line.lastIndexOf("scrollSpeed=") + 12).toInt();
    }
    if (line.indexOf("isOctoPrint=") >= 0) {
      OCTOPRINT_ENABLED = line.substring(line.lastIndexOf("isOctoPrint=") + 12).toInt();
    }
    if (line.indexOf("isOctoProgress=") >= 0) {
      OCTOPRINT_PROGRESS = line.substring(line.lastIndexOf("isOctoProgress=") + 15).toInt();
    }
    if (line.indexOf("octoKey=") >= 0) {
      OctoPrintApiKey = line.substring(line.lastIndexOf("octoKey=") + 8);
      OctoPrintApiKey.trim();
    }
    if (line.indexOf("octoServer=") >= 0) {
      OctoPrintServer = line.substring(line.lastIndexOf("octoServer=") + 11);
      OctoPrintServer.trim();
    }
    if (line.indexOf("octoPort=") >= 0) {
      OctoPrintPort = line.substring(line.lastIndexOf("octoPort=") + 9).toInt();
    }
    if (line.indexOf("octoUser=") >= 0) {
      OctoAuthUser = line.substring(line.lastIndexOf("octoUser=") + 9);
      OctoAuthUser.trim();
    }
    if (line.indexOf("octoPass=") >= 0) {
      OctoAuthPass = line.substring(line.lastIndexOf("octoPass=") + 9);
      OctoAuthPass.trim();
    }
    if (line.indexOf("SHOW_CITY=") >= 0) {
      SHOW_CITY = line.substring(line.lastIndexOf("SHOW_CITY=") + 10).toInt();
    }
    if (line.indexOf("SHOW_CONDITION=") >= 0) {
      SHOW_CONDITION = line.substring(line.lastIndexOf("SHOW_CONDITION=") + 15).toInt();
    }
    if (line.indexOf("SHOW_HUMIDITY=") >= 0) {
      SHOW_HUMIDITY = line.substring(line.lastIndexOf("SHOW_HUMIDITY=") + 14).toInt();
    }
    if (line.indexOf("SHOW_WIND=") >= 0) {
      SHOW_WIND = line.substring(line.lastIndexOf("SHOW_WIND=") + 10).toInt();
    }
    if (line.indexOf("SHOW_PRESSURE=") >= 0) {
      SHOW_PRESSURE = line.substring(line.lastIndexOf("SHOW_PRESSURE=") + 14).toInt();
    }

    if (line.indexOf("SHOW_HIGHLOW=") >= 0) {
      SHOW_HIGHLOW = line.substring(line.lastIndexOf("SHOW_HIGHLOW=") + 13).toInt();
    }
    
    if (line.startsWith(F("language="))) {
      String code = line.substring(9);
      code.trim();
      uiLang = langFromCode(code);
    }
    readFlag(line, F("SHOW_SUN="), SHOW_SUN);
    readFlag(line, F("partyXmas="), CELEBRATE_XMAS);
    readFlag(line, F("partyNewYear="), CELEBRATE_NEW_YEAR);
    readFlag(line, F("partyPi="), CELEBRATE_PI);
    readFlag(line, F("partySolstice="), CELEBRATE_SOLSTICE);
    readFlag(line, F("partyHalloween="), CELEBRATE_HALLOWEEN);
    readFlag(line, F("partyBirthdays="), CELEBRATE_BIRTHDAYS);
    if (line.startsWith(F("bday="))) {
      int bar = line.indexOf('|');
      if (bar > 0) {
        String name = line.substring(bar + 1);
        name.trim();
        addBirthday(line.substring(5, bar), name);
      }
    }
    readFlag(line, F("hourSweep="), HOUR_SWEEP);
    readFlag(line, F("SHOW_MOON="), SHOW_MOON);
    readFlag(line, F("fcOn="), FORECAST_ENABLED);
    readFlag(line, F("fcRain="), ALERT_RAIN);
    readFlag(line, F("fcStop="), ALERT_RAIN_STOP);
    readFlag(line, F("fcStorm="), ALERT_STORM);
    readFlag(line, F("fcWind="), ALERT_WIND);
    readFlag(line, F("fcFrost="), ALERT_FROST);
    readFlag(line, F("fcChange="), ALERT_CHANGE);
    readFlag(line, F("fcTomorrow="), SUMMARY_TOMORROW);
    readFlag(line, F("fcToday="), SUMMARY_TODAY);
    readFlag(line, F("fcBeep="), ALERT_BEEP);
    if (line.startsWith(F("fcWindKmh="))) {
      ALERT_WIND_KMH = line.substring(10).toInt();
    }
    readFlag(line, F("fbOn="), FOOTBALL_ENABLED);
    if (line.startsWith(F("fbLeague="))) {
      FOOTBALL_LEAGUE = line.substring(9);
      FOOTBALL_LEAGUE.trim();
    }
    if (line.startsWith(F("fbTeam="))) {
      FOOTBALL_TEAM_ID = strtoul(line.c_str() + 7, nullptr, 10);
    }
    if (line.startsWith(F("fbTeamName="))) {
      FOOTBALL_TEAM_NAME = line.substring(11);
      FOOTBALL_TEAM_NAME.trim();
    }
    readFlag(line, F("fbKick="), FOOTBALL_KICKOFF);
    readFlag(line, F("fbHalf="), FOOTBALL_HALFTIME);
    readFlag(line, F("fbFinal="), FOOTBALL_FINAL);
    readFlag(line, F("fbGoals="), FOOTBALL_GOALS);
    readFlag(line, F("fbNext="), FOOTBALL_NEXT);
    readFlag(line, F("fbResult="), FOOTBALL_RESULT);
    readFlag(line, F("fbBeep="), FOOTBALL_BEEP);
    readFlag(line, F("f1On="), F1_ENABLED);
    if (line.startsWith(F("f1Driver="))) {
      F1_DRIVER_ID = strtoul(line.c_str() + 9, nullptr, 10);
    }
    if (line.startsWith(F("f1DriverName="))) {
      F1_DRIVER_NAME = line.substring(13);
      F1_DRIVER_NAME.trim();
    }
    readFlag(line, F("f1Start="), F1_START);
    readFlag(line, F("f1Pole="), F1_POLE);
    readFlag(line, F("f1Winner="), F1_WINNER);
    readFlag(line, F("f1Sprint="), F1_FOLLOW_SPRINT);
    readFlag(line, F("f1Next="), F1_NEXT);
    readFlag(line, F("f1Count="), F1_COUNTDOWN);
    readFlag(line, F("f1Result="), F1_RESULT);
    readFlag(line, F("f1Beep="), F1_BEEP);
    if (line.indexOf("SHOW_DATE=") >= 0) {
      SHOW_DATE = line.substring(line.lastIndexOf("SHOW_DATE=") + 10).toInt();
    }
  }
  fr.close();
  sanitizeSettings();
  TIME_ZONE = applyTimeZone(TIME_ZONE);  // unknown ids fall back to the default zone
  matrix.setIntensity(displayIntensity);
  applyNewsSettings();
  weatherClient.updateWeatherApiKey(APIKEY);
  weatherClient.setMetric(IS_METRIC);
  weatherClient.setLang(FPSTR(T(T_OWM_LANG)));
  weatherClient.updateLocation(LATITUDE, LONGITUDE);
  forecastClient.setLocation(LATITUDE, LONGITUDE);
  printerClient.updateOctoPrintClient(OctoPrintApiKey, OctoPrintServer, OctoPrintPort, OctoAuthUser, OctoAuthPass);
}

// "key=1" / "key=0" line of conf.txt -> flag (other lines leave it as it is).
void readFlag(const String& line, const __FlashStringHelper* key, boolean& flag) {
  if (line.startsWith(key)) {
    flag = line.substring(strlen_P((PGM_P)key)).toInt();
  }
}

// Starts scrolling a text; loop() advances it with scrollStep().
void startScroll(const String& msg) {
  scrollText = forDisplay(msg) + F(" "); // one byte per glyph, plus a space at the end
  scrollFrame = 0;
  scrollFrames = width * scrollText.length() + matrix.width() - 1 - spacer;
  lastScrollStep = 0;
  scrolling = true;
}

// Draws the next column of the scrolling text when it is time (every displayScrollSpeed ms).
// Returns false once the whole text has gone by.
boolean scrollStep() {
  if (!scrolling) {
    return false;
  }
  if (millis() - lastScrollStep < (unsigned long)displayScrollSpeed) {
    return true;
  }
  lastScrollStep = millis();

  matrix.fillScreen(LOW);
  int letter = scrollFrame / width;
  int x = (matrix.width() - 1) - scrollFrame % width;
  int y = (matrix.height() - 8) / 2; // center the text vertically
  boolean iconDrawn = false;  // an icon takes two cells: draw it once
  while (x + width - spacer >= 0 && letter >= 0) {
    if (letter < (int)scrollText.length()) {
      char c = scrollText[letter];
      if (isIconCell(c)) {
        uint8_t cell = (uint8_t)c - ICON_CELL;
        boolean second = cell % 2 == 1;  // right half: the icon starts one cell to the left
        if (!iconDrawn) {
          drawIcon(cell / 2, second ? x - width : x, y, millis() / 120);
        }
        iconDrawn = !iconDrawn && second;
      } else {
        iconDrawn = false;
        matrix.drawChar(x, y, c, HIGH, LOW, 1);
      }
    }
    letter--;
    x -= width;
  }
  matrix.write(); // Send bitmap to display

  scrollFrame++;
  if (scrollFrame >= scrollFrames) {
    scrolling = false;
    scrollText = "";
    matrix.setCursor(0, 0);
    invalidateClock();
    if (offAfterScroll) {
      offAfterScroll = false;
      fadeClock(false);      // the clock comes back and fades away LED by LED
      enableDisplay(false);  // night mode, after the "good night"
    }
  }
  return scrolling;
}

// Scrolls a text and waits until it ends. Only for setup() (boot / WiFi setup messages),
// before loop() runs; the web server and OTA are still answered meanwhile.
void scrollMessage(const String& msg) {
  startScroll(msg);
  while (scrollStep()) {
    if (WEBSERVER_ENABLED) {
      server.handleClient();
    }
    if (ENABLE_OTA) {
      ArduinoOTA.handle();
    }
    delay(1);
  }
}

void centerPrint(String msg) {
  centerPrint(msg, false);
}

void centerPrint(String msg, boolean extraStuff) {
  int x = (matrix.width() - (msg.length() * width)) / 2;
  if (extraStuff) {
    paintClockExtras();
  }
  matrix.setCursor(x, 0);
  matrix.print(msg);
  matrix.write();
}

// The clock centered with its extras, on a cleared display, without sending it yet.
void paintCentered(const String& msg, boolean extraStuff) {
  matrix.fillScreen(LOW);
  if (extraStuff) {
    paintClockExtras();
  }
  matrix.setCursor((matrix.width() - (msg.length() * width)) / 2, 0);
  matrix.print(msg);
}

// PM dot and OctoPrint progress bar under the clock.
void paintClockExtras() {
  if (!IS_24HOUR && IS_PM && isPM()) {
    matrix.drawPixel(matrix.width() - 1, 6, HIGH);
  }
  if (OCTOPRINT_ENABLED && OCTOPRINT_PROGRESS && printerClient.isPrinting()) {
    int numberOfLightPixels = (printerClient.getProgressCompletion().toFloat() / float(100)) * (matrix.width() - 1);
    matrix.drawFastHLine(0, 7, numberOfLightPixels, HIGH);
  }
}

// Keep numeric settings in safe ranges. Called before saving and after loading conf.txt,
// so a bad value (e.g. scrollspeed=-1, which made delay() wait ~49 days) can't hang the clock.
void sanitizeSettings() {
  displayScrollSpeed = constrain(displayScrollSpeed, 5, 100);
  displayIntensity = constrain(displayIntensity, 0, 15);
  if (minutesBetweenDataRefresh <= 0) {
    minutesBetweenDataRefresh = 15;
  }
  minutesBetweenDataRefresh = constrain(minutesBetweenDataRefresh, 5, 60);
  minutesBetweenScrolling = constrain(minutesBetweenScrolling, 1, 10);
  if (NEWS_HOURS != 1 && NEWS_HOURS != 3 && NEWS_HOURS != 6 && NEWS_HOURS != 12 && NEWS_HOURS != 24) {
    NEWS_HOURS = 3;
  }
  ALERT_WIND_KMH = constrain(ALERT_WIND_KMH, 30, 120);
  if (OctoPrintPort < 1 || OctoPrintPort > 65535) {
    OctoPrintPort = 80;
  }
  if (!fbKnownLeague(FOOTBALL_LEAGUE)) {
    FOOTBALL_LEAGUE = F("arg.1");
  }
  confName(FOOTBALL_TEAM_NAME);
  confName(F1_DRIVER_NAME);
}

// A name kept on one line of conf.txt: no line breaks; at most 40 bytes, cut where a UTF-8
// character starts.
void confName(String& name) {
  name.replace(F("\r"), F(" "));
  name.replace(F("\n"), F(" "));
  name.trim();
  if (name.length() > 40) {
    unsigned int len = 40;
    while (len > 0 && ((uint8_t)name[len] & 0xC0) == 0x80) {
      len--;
    }
    name.remove(len);
  }
}
