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

#define VERSION "2.17"

#define HOSTNAME "CLOCK-"   // WiFi setup hotspot: CLOCK-<chip id>
#define MDNS_NAME "clock"  // http://clock.local, OTA and DHCP hostname
#define WIFI_PORTAL_TIMEOUT_S 180  // setup hotspot stays open 3 minutes, then restart and retry
#define CONFIG "/conf.txt"
#define BUZZER_PIN  D2

/* Useful Constants */
#define SECS_PER_MIN  (60UL)
#define SECS_PER_HOUR (3600UL)
#define SECS_PER_DAY  (SECS_PER_HOUR * 24L)

/* Useful Macros for getting elapsed time */
#define numberOfSeconds(_time_) (_time_ % SECS_PER_MIN)
#define numberOfMinutes(_time_) ((_time_ / SECS_PER_MIN) % SECS_PER_MIN)
#define numberOfHours(_time_) (( _time_% SECS_PER_DAY) / SECS_PER_HOUR)
#define elapsedDays(_time_) ( _time_ / SECS_PER_DAY)

//declairing prototypes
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

// What the clock currently shows: it is redrawn only when this changes.
String lastClockDrawn = "";

// News Client
NewsApiClient newsClient(NEWS_API_KEY, NEWS_SOURCE);
int newsIndex = 0;

// Weather Client
String weatherLanguage = "sp";
OpenWeatherMapClient weatherClient(APIKEY, LATITUDE, LONGITUDE, 1, IS_METRIC, weatherLanguage);

// (some) Default Weather Settings
boolean SHOW_DATE = false;
boolean SHOW_CITY = true;
boolean SHOW_CONDITION = true;
boolean SHOW_HUMIDITY = true;
boolean SHOW_WIND = true;
boolean SHOW_PRESSURE = false;
boolean SHOW_HIGHLOW = true;

// OctoPrint Client
OctoPrintClient printerClient(OctoPrintApiKey, OctoPrintServer, OctoPrintPort, OctoAuthUser, OctoAuthPass);
int printerCount = 0;

ESP8266WebServer server(WEBSERVER_PORT);
ESP8266HTTPUpdateServer serverUpdater;

static const char WEB_ACTIONS1[] PROGMEM = "<a class='w3-bar-item w3-button' href='/'><i class='fas fa-home'></i> Home</a>"
                        "<a class='w3-bar-item w3-button' href='/configure'><i class='fas fa-cog'></i> Configure</a>"
                        "<a class='w3-bar-item w3-button' href='/configurenews'><i class='far fa-newspaper'></i> News</a>"
                        "<a class='w3-bar-item w3-button' href='/configureoctoprint'><i class='fas fa-cube'></i> OctoPrint</a>";

static const char WEB_ACTIONS2[] PROGMEM = "<a class='w3-bar-item w3-button' href='/pull'><i class='fas fa-cloud-download-alt'></i> Refresh Data</a>"
                        "<a class='w3-bar-item w3-button' href='/display'>";

static const char WEB_ACTION3[] PROGMEM = "</a><a class='w3-bar-item w3-button' href='/restart' onclick='return confirm(\"Restart the clock? Settings are kept.\")'><i class='fas fa-power-off'></i> Restart</a>"
                       "<a class='w3-bar-item w3-button' href='/systemreset' onclick='return confirm(\"Do you want to reset to default weather settings?\")'><i class='fas fa-undo'></i> Reset Settings</a>"
                       "<a class='w3-bar-item w3-button' href='/forgetwifi' onclick='return confirm(\"Do you want to forget to WiFi connection?\")'><i class='fas fa-wifi'></i> Forget WiFi</a>"
                       "<a class='w3-bar-item w3-button' href='/update'><i class='fas fa-wrench'></i> Firmware Update</a>"
                       "<a class='w3-bar-item w3-button' href='https://github.com/Qrome/marquee-scroller' target='_blank'><i class='fas fa-question-circle'></i> About</a>";

static const char CHANGE_FORM1[] PROGMEM = "<form class='w3-container' action='/locations' method='get'><h2>Configure:</h2>"
                      "<p><label>Time Zone (time is synced over the Internet with NTP)</label><br>"
                      "<select class='w3-option w3-padding w3-margin-bottom' name='timezone'>%TZOPTIONS%</select></p>"
                      "<label>OpenWeatherMap API Key (get from <a href='https://openweathermap.org/' target='_BLANK'>here</a>)</label>"
                      "<input class='w3-input w3-border w3-margin-bottom' type='text' name='openWeatherMapApiKey' value='%WEATHERKEY%' maxlength='70'>"
                      "<p><label>%CITYNAME1% (<a href='http://openweathermap.org/find' target='_BLANK'><i class='fas fa-search'></i> Search for Latitude & Longitude</a>)</label>"
                      "<input class='w3-input w3-border w3-margin-bottom' type='text' name='latitude' value='%LATITUDE%'></p>"
                      "<input class='w3-input w3-border w3-margin-bottom' type='text' name='longitude' value='%LONGITUDE%'></p>"
                      "<p><input name='metric' class='w3-check w3-margin-top' type='checkbox' %CHECKED%> Use Metric (Celsius)</p>"
                      "<p><input name='showdate' class='w3-check w3-margin-top' type='checkbox' %DATE_CHECKED%> Display Date</p>"
                      "<p><input name='showcity' class='w3-check w3-margin-top' type='checkbox' %CITY_CHECKED%> Display City Name</p>"
                      "<p><input name='showhighlow' class='w3-check w3-margin-top' type='checkbox' %HIGHLOW_CHECKED%> Display Daily High/Low Temperatures</p>"
                      "<p><input name='showcondition' class='w3-check w3-margin-top' type='checkbox' %CONDITION_CHECKED%> Display Weather Condition</p>"
                      "<p><input name='showhumidity' class='w3-check w3-margin-top' type='checkbox' %HUMIDITY_CHECKED%> Display Humidity</p>"
                      "<p><input name='showwind' class='w3-check w3-margin-top' type='checkbox' %WIND_CHECKED%> Display Wind</p>"
                      "<p><input name='showpressure' class='w3-check w3-margin-top' type='checkbox' %PRESSURE_CHECKED%> Display Barometric Pressure</p>"
                      "<p><input name='is24hour' class='w3-check w3-margin-top' type='checkbox' %IS_24HOUR_CHECKED%> Use 24 Hour Clock (military time)</p>";

static const char CHANGE_FORM2[] PROGMEM = "<p><input name='isPM' class='w3-check w3-margin-top' type='checkbox' %IS_PM_CHECKED%> Show PM indicator (only 12h format)</p>"
                      "<p><input name='flashseconds' class='w3-check w3-margin-top' type='checkbox' %FLASHSECONDS%> Flash : in the time</p>"
                      "<p><label>Marquee Message (up to 60 chars)</label><input class='w3-input w3-border w3-margin-bottom' type='text' name='marqueeMsg' value='%MSG%' maxlength='60'></p>"
                      "<p><label>Start Time </label><input name='startTime' type='time' value='%STARTTIME%'></p>"
                      "<p><label>End Time </label><input name='endTime' type='time' value='%ENDTIME%'></p>"
                      "<p>Display Brightness <input class='w3-border w3-margin-bottom' name='ledintensity' type='number' min='0' max='15' value='%INTENSITYOPTIONS%'></p>"
                      "<p>Display Scroll Speed <select class='w3-option w3-padding' name='scrollspeed'>%SCROLLOPTIONS%</select></p>"
                      "<p>Minutes Between Refresh Data <select class='w3-option w3-padding' name='refresh'>%OPTIONS%</select></p>"
                      "<p>Minutes Between Scrolling Data <input class='w3-border w3-margin-bottom' name='refreshDisplay' type='number' min='1' max='10' value='%REFRESH_DISPLAY%'></p>";

static const char CHANGE_FORM3[] PROGMEM = "<p><button class='w3-button w3-block w3-green w3-section w3-padding' type='submit'>Save</button></p></form>"
                      "<script>function isNumberKey(e){var h=e.which?e.which:event.keyCode;return!(h>31&&(h<48||h>57))}</script>";

static const char WIDECLOCK_FORM[] PROGMEM = "<form class='w3-container' action='/savewideclock' method='get'><h2>Wide Clock Configuration:</h2>"
                          "<p>Wide Clock Display Format <select class='w3-option w3-padding' name='wideclockformat'>%WIDECLOCKOPTIONS%</select></p>"
                          "<button class='w3-button w3-block w3-grey w3-section w3-padding' type='submit'>Save</button></form>";

static const char NEWS_FORM1[] PROGMEM =   "<form class='w3-container' action='/savenews' method='get'><h2>News Configuration:</h2>"
                        "<p><input name='displaynews' class='w3-check w3-margin-top' type='checkbox' %NEWSCHECKED%> Display News Headlines</p>"
                        "<label>News API Key (get from <a href='https://newsapi.org/' target='_BLANK'>here</a>)</label>"
                        "<input class='w3-input w3-border w3-margin-bottom' type='text' name='newsApiKey' value='%NEWSKEY%' maxlength='60'>"
                        "<p>Select News Source <select class='w3-option w3-padding' name='newssource' id='newssource'></select></p>"
                        "<script>var s='%NEWSSOURCE%';var tt;var xmlhttp=new XMLHttpRequest();xmlhttp.open('GET','https://raw.githubusercontent.com/Qrome/marquee-scroller/master/sources.json',!0);"
                        "xmlhttp.onreadystatechange=function(){if(xmlhttp.readyState==4){if(xmlhttp.status==200){var obj=JSON.parse(xmlhttp.responseText);"
                        "obj.sources.forEach(t)}}};xmlhttp.send();function t(it){if(it!=null){if(s==it.id){se=' selected'}else{se=''}tt+='<option'+se+'>'+it.id+'</option>';"
                        "document.getElementById('newssource').innerHTML=tt}}</script>"
                        "<button class='w3-button w3-block w3-grey w3-section w3-padding' type='submit'>Save</button></form>";

static const char OCTO_FORM[] PROGMEM = "<form class='w3-container' action='/saveoctoprint' method='get'><h2>OctoPrint Configuration:</h2>"
                        "<p><input name='displayoctoprint' class='w3-check w3-margin-top' type='checkbox' %OCTOCHECKED%> Show OctoPrint Status</p>"
                        "<p><input name='octoprintprogress' class='w3-check w3-margin-top' type='checkbox' %OCTOPROGRESSCHECKED%> Show OctoPrint progress with clock</p>"
                        "<label>OctoPrint API Key (get from your server)</label><input class='w3-input w3-border w3-margin-bottom' type='text' name='octoPrintApiKey' value='%OCTOKEY%' maxlength='60'>"
                        "<label>OctoPrint Address (do not include http://)</label><input class='w3-input w3-border w3-margin-bottom' type='text' name='octoPrintAddress' value='%OCTOADDRESS%' maxlength='60'>"
                        "<label>OctoPrint Port</label><input class='w3-input w3-border w3-margin-bottom' type='text' name='octoPrintPort' value='%OCTOPORT%' maxlength='5'  onkeypress='return isNumberKey(event)'>"
                        "<label>OctoPrint User (only needed if you have haproxy or basic auth turned on)</label><input class='w3-input w3-border w3-margin-bottom' type='text' name='octoUser' value='%OCTOUSER%' maxlength='30'>"
                        "<label>OctoPrint Password </label><input class='w3-input w3-border w3-margin-bottom' type='password' name='octoPass' value='%OCTOPASS%'>"
                        "<button class='w3-button w3-block w3-green w3-section w3-padding' type='submit'>Save</button></form>"
                        "<script>function isNumberKey(e){var h=e.which?e.which:event.keyCode;return!(h>31&&(h<48||h>57))}</script>";



// Change the externalLight to the pin you wish to use if other than the Built-in LED
int externalLight = LED_BUILTIN; // LED_BUILTIN is is the built in LED on the Wemos

void setup() {
  Serial.begin(115200);
  mountFileSystem();
  delay(10);

  // Initialize digital pin for LED
  pinMode(externalLight, OUTPUT);

  //New Line to clear from start garbage
  Serial.println();

  readCityIds();

  Serial.println(String(F("Numero de LEDS a mostrar: ")) + String(numberOfHorizontalDisplays));
  // initialize dispaly
  matrix.setIntensity(0); // Use a value between 0 and 15 for brightness

  int maxPos = numberOfHorizontalDisplays * numberOfVerticalDisplays;

  for (int i = 0; i < maxPos; i++) {
    matrix.setRotation(i, ledRotation);
    matrix.setPosition(i, maxPos - i - 1, 0);
  }

  Serial.println(F("Matriz creada"));
  matrix.fillScreen(LOW); // show black
  centerPrint("hola");

  tone(BUZZER_PIN, 415, 500);
  delay(500 * 1.3);
  tone(BUZZER_PIN, 466, 500);
  delay(500 * 1.3);
  tone(BUZZER_PIN, 370, 1000);
  delay(1000 * 1.3);
  noTone(BUZZER_PIN);

  for (int inx = 0; inx <= 15; inx++) {
    matrix.setIntensity(inx);
    delay(100);
  }
  for (int inx = 15; inx >= 0; inx--) {
    matrix.setIntensity(inx);
    delay(60);
  }
  delay(1000);
  matrix.setIntensity(displayIntensity);
  //noTone(BUZZER_PIN);

  //WiFiManager
  //Local intialization. Once its business is done, there is no need to keep it around
  WiFiManager wifiManager;

  // Uncomment for testing wifi manager
  //wifiManager.resetSettings();
  wifiManager.setAPCallback(configModeCallback);
  // Without a timeout a power cut leaves the clock stuck in the setup hotspot
  // (the router boots slower than the clock). autoConnect() returns false and we restart.
  wifiManager.setConfigPortalTimeout(WIFI_PORTAL_TIMEOUT_S);
  WiFi.hostname(MDNS_NAME);

  //Custom Station (client) Static IP Configuration - Set custom IP for your Network (IP, Gateway, Subnet mask)
  //wifiManager.setSTAStaticIPConfig(IPAddress(192,168,0,99), IPAddress(192,168,0,1), IPAddress(255,255,255,0));

  String hostname(HOSTNAME);
  hostname += String(ESP.getChipId(), HEX);
  if (!wifiManager.autoConnect((const char *)hostname.c_str())) {// new addition
    delay(3000);
    WiFi.disconnect(true);
    ESP.reset();
    delay(5000);
  }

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
    server.on("/", displayWeatherData);
    server.on("/pull", handlePull);
    server.on("/locations", handleLocations);
    server.on("/savewideclock", handleSaveWideClock);
    server.on("/savenews", handleSaveNews);
    server.on("/saveoctoprint", handleSaveOctoprint);
    server.on("/systemreset", handleSystemReset);
    server.on("/forgetwifi", handleForgetWifi);
    server.on("/configure", handleConfigure);
    server.on("/configurewideclock", handleWideClockConfigure);
    server.on("/configurenews", handleNewsConfigure);
    server.on("/configureoctoprint", handleOctoprintConfigure);
    server.on("/display", handleDisplay);
    server.on("/restart", handleRestart);
    server.on("/api/status", handleApiStatus);
    server.onNotFound(redirectHome);
    serverUpdater.setup(&server, "/update");  // open: no credentials
    // Start the server
    server.begin();
    if (!ENABLE_OTA) {
      MDNS.begin(MDNS_NAME);  // ArduinoOTA starts mDNS when OTA is enabled
    }
    MDNS.addService("http", "tcp", WEBSERVER_PORT);
    Serial.println(F("Servidor iniciado"));
    // Print the IP address
    String webAddress = "http://" + WiFi.localIP().toString() + ":" + String(WEBSERVER_PORT) + "/";
    Serial.println(String(F("Use this URL : ")) + webAddress);
    scrollMessage(" v" + String(VERSION) + "  IP: " + WiFi.localIP().toString() + "  " + String(MDNS_NAME) + ".local  ");
  } else {
    Serial.println(F("La interfaz Web esta desactivada"));
    scrollMessage("La interfaz Web esta desactivada");
  }

  flashLED(1, 500);
}

//************************************************************
// Main Looop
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

  if (scrolling) {
    // The text uses the whole display: advance it and come back on the next pass.
    scrollStep();
    checkDisplay();
    return;
  }

  //Get some Weather Data to serve
  if ((getMinutesFromLastRefresh() >= minutesBetweenDataRefresh) || lastEpoch == 0) {
    getWeatherData();
  }
  checkDisplay(); // this will see if we need to turn it on or off for night mode.

  if (lastMinute != zeroPad(minute())) {
    lastMinute = zeroPad(minute());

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
      if (weatherClient.getError() != "") {
        startScroll(weatherClient.getError());
        return;
      }
      displayRefreshCount--;
      if (displayRefreshCount <= 0) {
        displayRefreshCount = minutesBetweenScrolling;
        startScroll(buildScrollMessage());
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

  if (SHOW_DATE) {
    msg += dayName() + F(", ");
    msg += monthName() + F(" ") + day() + F("  ");
  }

  if (SHOW_CITY) {
    msg += weatherClient.getCity(0) + F("  ");
  }

  msg += temperature + getTempSymbol() + F("  ");

  //show high/low temperature
  if (SHOW_HIGHLOW) {
    msg += String(F("Max/Min:")) + weatherClient.getHigh(0) + F("/") + weatherClient.getLow(0) + "" + getTempSymbol() + F("  ");
  }

  if (SHOW_CONDITION) {
    msg += description + F("  ");
  }
  if (SHOW_HUMIDITY) {
    msg += String(F("Humedad:")) + weatherClient.getHumidityRounded(0) + F("%  ");
  }
  if (SHOW_WIND) {
    msg += String(F("Viento: ")) + weatherClient.getDirectionText(0) + F(" @ ") + weatherClient.getWindRounded(0) + "" + getSpeedSymbol() + F("  ");
  }
  //line to show barometric pressure
  if (SHOW_PRESSURE) {
    msg += String(F("Presion:")) + weatherClient.getPressure(0) + getPressureSymbol() + F("  ");
  }

  msg += marqueeMessage + F(" ");

  if (NEWS_ENABLED) {
    msg += String(F("  ")) + NEWS_SOURCE + F(": ") + newsClient.getTitle(newsIndex) + F("  ");
    newsIndex += 1;
    if (newsIndex > 9) {
      newsIndex = 0;
    }
  }
  if (OCTOPRINT_ENABLED && printerClient.isPrinting()) {
    msg += String(F("  ")) + printerClient.getFileName() + F(" ");
    msg += String(F("(")) + printerClient.getProgressCompletion() + F("%)  ");
  }
  return msg;
}

// Draws the clock, but only when what it shows changed (time, blinking ":", PM dot,
// OctoPrint progress bar). Before, it was redrawn on every pass of loop().
void drawClock() {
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

  String shown = currentTime + "|" + String(IS_PM && isPM());
  if (OCTOPRINT_ENABLED && OCTOPRINT_PROGRESS && printerClient.isPrinting()) {
    shown += "|" + printerClient.getProgressCompletion();
  }
  if (shown == lastClockDrawn) {
    return;
  }
  lastClockDrawn = shown;
  matrix.fillScreen(LOW);
  centerPrint(currentTime, true);
}

// Forces the clock to be redrawn on the next pass (after a scroll or anything else
// that drew on the display).
void invalidateClock() {
  lastClockDrawn = "";
}

String hourMinutes(boolean isRefresh) {
  if (!clockIsSet()) {
    return "--:--";  // NTP has not answered yet: never show a made-up time
  }
  if (IS_24HOUR) {
    return String(hour()) + secondsIndicator(isRefresh) + zeroPad(minute());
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

void handlePull() {
  getWeatherData(); // this will force a data pull for new weather
  displayWeatherData();
}

void handleSaveWideClock() {
  if (numberOfHorizontalDisplays >= 8) {
    Wide_Clock_Style = argText("wideclockformat");
    writeCityIds();
    invalidateClock();
  }
  redirectHome();
}

void handleSaveNews() {
  NEWS_ENABLED = server.hasArg("displaynews");
  NEWS_API_KEY = argText("newsApiKey");
  NEWS_SOURCE = argText("newssource");
  invalidateClock();
  writeCityIds();
  newsClient.updateNews();
  redirectHome();
}

void handleSaveOctoprint() {
  OCTOPRINT_ENABLED = server.hasArg("displayoctoprint");
  OCTOPRINT_PROGRESS = server.hasArg("octoprintprogress");
  OctoPrintApiKey = argText("octoPrintApiKey");
  OctoPrintServer = argText("octoPrintAddress");
  OctoPrintPort = argText("octoPrintPort").toInt();
  OctoAuthUser = argText("octoUser");
  OctoAuthPass = argText("octoPass");
  invalidateClock();
  writeCityIds();
  if (OCTOPRINT_ENABLED) {
    printerClient.getPrinterJobResults();
  }
  redirectHome();
}

void handleLocations() {
  TIME_ZONE = argText("timezone");
  APIKEY = argText("openWeatherMapApiKey");
  LATITUDE = argText("latitude");
  LONGITUDE = argText("longitude");
  flashOnSeconds = server.hasArg("flashseconds");
  IS_24HOUR = server.hasArg("is24hour");
  IS_PM = server.hasArg("isPM");
  SHOW_DATE = server.hasArg("showdate");
  SHOW_CITY = server.hasArg("showcity");
  SHOW_CONDITION = server.hasArg("showcondition");
  SHOW_HUMIDITY = server.hasArg("showhumidity");
  SHOW_WIND = server.hasArg("showwind");
  SHOW_PRESSURE = server.hasArg("showpressure");
  SHOW_HIGHLOW = server.hasArg("showhighlow");
  IS_METRIC = server.hasArg("metric");
  marqueeMessage = decodeHtmlString(argText("marqueeMsg"));
  timeDisplayTurnsOn = decodeHtmlString(argText("startTime"));
  timeDisplayTurnsOff = decodeHtmlString(argText("endTime"));
  scheduledDisplayState = -1;  // apply the new schedule right away
  displayIntensity = argText("ledintensity").toInt();
  minutesBetweenDataRefresh = argText("refresh").toInt();
  minutesBetweenScrolling = argText("refreshDisplay").toInt();
  displayScrollSpeed = argText("scrollspeed").toInt();
  weatherClient.setMetric(IS_METRIC);
  invalidateClock();
  writeCityIds();
  getWeatherData(); // this will force a data pull for new weather
  redirectHome();
}

void handleSystemReset() {
  Serial.println(F("Reiniciando configuracion del sistema"));
  if (LittleFS.remove(CONFIG)) {
    redirectHome();
    delay(500);
    ESP.restart();
  } else {
    displayMessage("Could not reset the settings");
  }
}

void handleForgetWifi() {
  //WiFiManager
  //Local intialization. Once its business is done, there is no need to keep it around
  redirectHome();
  delay(500);
  WiFiManager wifiManager;
  wifiManager.resetSettings();
  ESP.restart();
}

// Restarts the clock without touching any setting. The page goes back home once the
// clock is up again (start-up melody, WiFi and NTP take about 20 seconds).
void handleRestart() {
  displayMessage(F("Restarting the clock... this page goes back home in 25 seconds."
                   "<script>setTimeout(function(){location.href='/'},25000)</script>"));
  delay(500);
  ESP.restart();
}

// State of the clock as JSON, for debugging (and for Home Assistant or scripts).
// It never includes API keys or passwords.
void handleApiStatus() {
  JsonDocument doc;
  doc["version"] = VERSION;
  doc["uptime_s"] = (uint32_t)(micros64() / 1000000ULL);
  doc["reset_reason"] = ESP.getResetReason();

  JsonObject memory = doc["memory"].to<JsonObject>();
  memory["free_heap"] = ESP.getFreeHeap();
  memory["max_free_block"] = ESP.getMaxFreeBlockSize();
  memory["fragmentation_pct"] = ESP.getHeapFragmentation();

  JsonObject wifi = doc["wifi"].to<JsonObject>();
  wifi["ssid"] = WiFi.SSID();
  wifi["ip"] = WiFi.localIP().toString();
  wifi["hostname"] = String(MDNS_NAME) + ".local";
  wifi["rssi_dbm"] = WiFi.RSSI();
  wifi["quality_pct"] = getWifiQuality();

  JsonObject clock = doc["clock"].to<JsonObject>();
  clock["synced"] = clockIsSet();
  if (clockIsSet()) {
    clock["local_time"] = String(year()) + "-" + zeroPad(month()) + "-" + zeroPad(day()) + " " +
                          zeroPad(hour()) + ":" + zeroPad(minute()) + ":" + zeroPad(second());
  }
  clock["time_zone"] = TIME_ZONE;
  clock["format_24h"] = IS_24HOUR;

  JsonObject display = doc["display"].to<JsonObject>();
  display["on"] = displayOn;
  display["brightness"] = displayIntensity;
  display["scrolling"] = scrolling;
  display["night_mode_on"] = timeDisplayTurnsOn;
  display["night_mode_off"] = timeDisplayTurnsOff;
  display["scroll_every_min"] = minutesBetweenScrolling;

  JsonObject weather = doc["weather"].to<JsonObject>();
  weather["city"] = weatherClient.getCity(0);
  weather["temperature"] = weatherClient.getTemp(0);
  weather["description"] = weatherClient.getDescription(0);
  weather["error"] = weatherClient.getError();
  weather["last_refresh_s_ago"] = (long)(now() - lastEpoch);
  weather["refresh_every_min"] = minutesBetweenDataRefresh;

  JsonObject news = doc["news"].to<JsonObject>();
  news["enabled"] = NEWS_ENABLED;
  news["source"] = NEWS_SOURCE;
  news["first_headline"] = newsClient.getTitle(0);

  JsonObject octoprint = doc["octoprint"].to<JsonObject>();
  octoprint["enabled"] = OCTOPRINT_ENABLED;
  octoprint["state"] = printerClient.getState();
  octoprint["printing"] = printerClient.isPrinting();
  octoprint["progress_pct"] = printerClient.getProgressCompletion();
  octoprint["error"] = printerClient.getError();

  String json;
  serializeJson(doc, json);
  server.sendHeader("Cache-Control", "no-cache, no-store");
  server.send(200, "application/json", json);
}

void handleWideClockConfigure() {
  digitalWrite(externalLight, LOW);

  server.sendHeader("Cache-Control", "no-cache, no-store");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "-1");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html", "");

  sendHeader();

  if (numberOfHorizontalDisplays >= 8) {
    // Wide display options
    String form = FPSTR(WIDECLOCK_FORM);
    String clockOptions = F("<option value='1'>HH:MM Temperature</option><option value='2'>HH:MM:SS</option><option value='3'>HH:MM</option>");
    clockOptions.replace(Wide_Clock_Style + "'", Wide_Clock_Style + "' selected");
    form.replace("%WIDECLOCKOPTIONS%", clockOptions);
    server.sendContent(form);
  }

  sendFooter();

  server.sendContent("");
  server.client().stop();
  digitalWrite(externalLight, HIGH);
}

void handleNewsConfigure() {
  digitalWrite(externalLight, LOW);
  
  server.sendHeader("Cache-Control", "no-cache, no-store");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "-1");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html", "");

  sendHeader();

  String form = FPSTR(NEWS_FORM1);
  String isNewsDisplayedChecked = "";
  if (NEWS_ENABLED) {
    isNewsDisplayedChecked = "checked='checked'";
  }
  form.replace("%NEWSCHECKED%", isNewsDisplayedChecked);
  form.replace("%NEWSKEY%", NEWS_API_KEY);
  form.replace("%NEWSSOURCE%", NEWS_SOURCE);
  server.sendContent(form); //Send news form

  sendFooter();

  server.sendContent("");
  server.client().stop();
  digitalWrite(externalLight, HIGH);
}

void handleOctoprintConfigure() {
  digitalWrite(externalLight, LOW);

  server.sendHeader("Cache-Control", "no-cache, no-store");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "-1");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html", "");

  sendHeader();

  String form = FPSTR(OCTO_FORM);
  String isOctoPrintDisplayedChecked = "";
  if (OCTOPRINT_ENABLED) {
    isOctoPrintDisplayedChecked = "checked='checked'";
  }
  form.replace("%OCTOCHECKED%", isOctoPrintDisplayedChecked);
  String isOctoPrintProgressChecked = "";
  if (OCTOPRINT_PROGRESS) {
    isOctoPrintProgressChecked = "checked='checked'";
  }
  form.replace("%OCTOPROGRESSCHECKED%", isOctoPrintProgressChecked);
  form.replace("%OCTOKEY%", OctoPrintApiKey);
  form.replace("%OCTOADDRESS%", OctoPrintServer);
  form.replace("%OCTOPORT%", String(OctoPrintPort));
  form.replace("%OCTOUSER%", OctoAuthUser);
  form.replace("%OCTOPASS%", OctoAuthPass);
  server.sendContent(form);

  sendFooter();

  server.sendContent("");
  server.client().stop();
  digitalWrite(externalLight, HIGH);
}

void handleConfigure() {
  digitalWrite(externalLight, LOW);
  String html = "";

  server.sendHeader("Cache-Control", "no-cache, no-store");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "-1");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html", "");

  sendHeader();

  String form = FPSTR(CHANGE_FORM1);
  // The time zone <option> list is big: send what comes before it, then the list in pieces.
  int tzOptionsAt = form.indexOf("%TZOPTIONS%");
  server.sendContent(form.substring(0, tzOptionsAt));
  writeTimeZoneOptions(TIME_ZONE, sendWebChunk);
  form.remove(0, tzOptionsAt + strlen("%TZOPTIONS%"));
  form.replace("%WEATHERKEY%", APIKEY);


  String cityName = "";
  if (weatherClient.getCity(0) != "") {
    cityName = weatherClient.getCity(0) + ", " + weatherClient.getCountry(0);
  }
  form.replace("%CITYNAME1%", htmlEscape(cityName));

  // Set latitude and longitude
  form.replace("%LATITUDE%", LATITUDE);
  form.replace("%LONGITUDE%", LONGITUDE);

  String isDateChecked = "";
  if (SHOW_DATE) {
    isDateChecked = "checked='checked'";
  }
  form.replace("%DATE_CHECKED%", isDateChecked);
  String isCityChecked = "";
  if (SHOW_CITY) {
    isCityChecked = "checked='checked'";
  }
  form.replace("%CITY_CHECKED%", isCityChecked);
  String isConditionChecked = "";
  if (SHOW_CONDITION) {
    isConditionChecked = "checked='checked'";
  }
  form.replace("%CONDITION_CHECKED%", isConditionChecked);
  String isHumidityChecked = "";
  if (SHOW_HUMIDITY) {
    isHumidityChecked = "checked='checked'";
  }
  form.replace("%HUMIDITY_CHECKED%", isHumidityChecked);
  String isWindChecked = "";
  if (SHOW_WIND) {
    isWindChecked = "checked='checked'";
  }
  form.replace("%WIND_CHECKED%", isWindChecked);
  String isPressureChecked = "";
  if (SHOW_PRESSURE) {
    isPressureChecked = "checked='checked'";
  }
  form.replace("%PRESSURE_CHECKED%", isPressureChecked);

  String isHighlowChecked = "";
  if (SHOW_HIGHLOW) {
    isHighlowChecked = "checked='checked'";
  }
  form.replace("%HIGHLOW_CHECKED%", isHighlowChecked);

  
  String is24hourChecked = "";
  if (IS_24HOUR) {
    is24hourChecked = "checked='checked'";
  }
  form.replace("%IS_24HOUR_CHECKED%", is24hourChecked);
  String checked = "";
  if (IS_METRIC) {
    checked = "checked='checked'";
  }
  form.replace("%CHECKED%", checked);
  server.sendContent(form);

  form = FPSTR(CHANGE_FORM2);
  String isPmChecked = "";
  if (IS_PM) {
    isPmChecked = "checked='checked'";
  }
  form.replace("%IS_PM_CHECKED%", isPmChecked);
  String isFlashSecondsChecked = "";
  if (flashOnSeconds) {
    isFlashSecondsChecked = "checked='checked'";
  }
  form.replace("%FLASHSECONDS%", isFlashSecondsChecked);
  form.replace("%MSG%", marqueeMessage);
  form.replace("%STARTTIME%", timeDisplayTurnsOn);
  form.replace("%ENDTIME%", timeDisplayTurnsOff);
  form.replace("%INTENSITYOPTIONS%", String(displayIntensity));
  String dSpeed = String(displayScrollSpeed);
  String scrollOptions = F("<option value='35'>Slow</option><option value='25'>Normal</option><option value='15'>Fast</option><option value='10'>Very Fast</option>");
  scrollOptions.replace(dSpeed + "'", dSpeed + "' selected" );
  form.replace("%SCROLLOPTIONS%", scrollOptions);
  String minutes = String(minutesBetweenDataRefresh);
  String options = F("<option>5</option><option>10</option><option>15</option><option>20</option><option>30</option><option>60</option>");
  options.replace(">" + minutes + "<", " selected>" + minutes + "<");
  form.replace("%OPTIONS%", options);
  form.replace("%REFRESH_DISPLAY%", String(minutesBetweenScrolling));

  server.sendContent(form); //Send another chunk of the form

  server.sendContent(FPSTR(CHANGE_FORM3)); // Save button

  sendFooter();

  server.sendContent("");
  server.client().stop();
  digitalWrite(externalLight, HIGH);
}

void handleDisplay() {
  enableDisplay(!displayOn);
  String state = "OFF";
  if (displayOn) {
    state = "ON";
  }
  displayMessage("Display is now " + state);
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
      startScroll(weatherClient.getError());
    }
  }

  // The time itself is kept in sync by NTP in the background (see TimeFormat.cpp)
  lastEpoch = now();

  if (NEWS_ENABLED && displayOn) {
    matrix.drawPixel(0, 2, HIGH);
    matrix.drawPixel(0, 1, HIGH);
    matrix.drawPixel(0, 0, HIGH);
    matrix.write();
    Serial.println(String(F("Obteniendo noticias de ")) + NEWS_SOURCE);
    newsClient.updateNews();
  }

  Serial.println(String(F("Version: ")) + String(VERSION));
  Serial.println();
  invalidateClock();  // the loading pixels were drawn over the clock
  digitalWrite(externalLight, HIGH);
}

void displayMessage(String message) {
  digitalWrite(externalLight, LOW);

  server.sendHeader("Cache-Control", "no-cache, no-store");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "-1");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html", "");
  sendHeader();
  server.sendContent(message);
  sendFooter();
  server.sendContent("");
  server.client().stop();

  digitalWrite(externalLight, HIGH);
}

void redirectHome() {
  // Send them back to the Root Directory
  server.sendHeader("Location", String("/"), true);
  server.sendHeader("Cache-Control", "no-cache, no-store");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "-1");
  server.send(302, "text/plain", "");
  server.client().stop();
}

void sendHeader() {
  String html = F("<!DOCTYPE HTML>");
  html += F("<html><head><title>Marquee Scroller</title><link rel='icon' href='data:;base64,='>");
  html += F("<meta http-equiv='Content-Type' content='text/html; charset=UTF-8' />");
  html += F("<meta name='viewport' content='width=device-width, initial-scale=1'>");
  html += F("<link rel='stylesheet' href='https://www.w3schools.com/w3css/4/w3.css'>");
  html += F("<link rel='stylesheet' href='https://www.w3schools.com/lib/w3-theme-blue-grey.css'>");
  html += F("<link rel='stylesheet' href='https://cdnjs.cloudflare.com/ajax/libs/font-awesome/5.8.1/css/all.min.css'>");
  html += F("</head><body>");
  server.sendContent(html);
  html = F("<nav class='w3-sidebar w3-bar-block w3-card' style='margin-top:88px' id='mySidebar'>");
  html += F("<div class='w3-container w3-theme-d2'>");
  html += F("<span onclick='closeSidebar()' class='w3-button w3-display-topright w3-large'><i class='fas fa-times'></i></span>");
  html += String(F("<div class='w3-left'><img src='http://openweathermap.org/img/w/")) + htmlEscape(weatherClient.getIcon(0)) + F(".png' alt='") + htmlEscape(weatherClient.getDescription(0)) + F("'></div>");
  html += F("<div class='w3-padding'>Menu</div></div>");
  server.sendContent(html);

  server.sendContent(FPSTR(WEB_ACTIONS1));
  Serial.println(String(F("Displays: ")) + String(numberOfHorizontalDisplays));
  if (numberOfHorizontalDisplays >= 8) {
    server.sendContent(PSTR("<a class='w3-bar-item w3-button' href='/configurewideclock'><i class='far fa-clock'></i> Wide Clock</a>"));
  }
  server.sendContent(FPSTR(WEB_ACTIONS2));
  if (displayOn) {
    server.sendContent(PSTR("<i class='fas fa-eye-slash'></i> Turn Display OFF"));
  } else {
    server.sendContent(PSTR("<i class='fas fa-eye'></i> Turn Display ON"));
  }
  server.sendContent(FPSTR(WEB_ACTION3));

  html = F("</nav>");
  html += F("<header class='w3-top w3-bar w3-theme'><button class='w3-bar-item w3-button w3-xxxlarge w3-hover-theme' onclick='openSidebar()'><i class='fas fa-bars'></i></button><h2 class='w3-bar-item'>Weather Marquee</h2></header>");
  html += F("<script>");
  html += F("function openSidebar(){document.getElementById('mySidebar').style.display='block'}function closeSidebar(){document.getElementById('mySidebar').style.display='none'}closeSidebar();");
  html += F("</script>");
  html += F("<br><div class='w3-container w3-large' style='margin-top:88px'>");
  server.sendContent(html);
}

void sendFooter() {
  int8_t rssi = getWifiQuality();
  Serial.print(F("Signal Strength (RSSI): "));
  Serial.print(rssi);
  Serial.println(F("%"));
  String html = F("<br><br><br>");
  html += F("</div>");
  html += F("<footer class='w3-container w3-bottom w3-theme w3-margin-top'>");
  html += String(F("<i class='far fa-paper-plane'></i> Version: ")) + String(VERSION) + F("<br>");
  html += String(F("<i class='far fa-clock'></i> Next Update: ")) + getTimeTillUpdate() + F("<br>");
  html += F("<i class='fas fa-rss'></i> Signal Strength: ");
  html += String(rssi) + F("%");
  html += String(F("<br><i class='fas fa-memory'></i> Free memory: ")) + String(ESP.getFreeHeap() / 1024.0, 1) + F(" KB (largest block ") + String(ESP.getMaxFreeBlockSize() / 1024.0, 1) + F(" KB)");
  html += F("</footer>");
  html += F("</body></html>");
  server.sendContent(html);
}

void displayWeatherData() {
  digitalWrite(externalLight, LOW);
  String html = "";

  server.sendHeader("Cache-Control", "no-cache, no-store");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "-1");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html", "");
  sendHeader();

  String temperature = weatherClient.getTemp(0);

  if ((temperature.indexOf(".") != -1) && (temperature.length() >= (temperature.indexOf(".") + 2))) {
    temperature.remove(temperature.indexOf(".") + 2);
  }

  String time = dayName() + ", " + monthName() + " " + day() + ", " + hourFormat12() + ":" + zeroPad(minute()) + " " + amPm();

  Serial.println(weatherClient.getCity(0));
  Serial.println(weatherClient.getCondition(0));
  Serial.println(weatherClient.getDescription(0));
  Serial.println(temperature);
  Serial.println(time);


  if (weatherClient.getCity(0) == "") {
    html += F("<p>Please <a href='/configure'>Configure Weather</a> API</p>");
    if (weatherClient.getError() != "") {
      html += String(F("<p>Weather Error: <strong>")) + htmlEscape(weatherClient.getError()) + F("</strong></p>");
    }
  } else {
    html += String(F("<div class='w3-cell-row' style='width:100%'><h2>")) + htmlEscape(weatherClient.getCity(0)) + F(", ") + htmlEscape(weatherClient.getCountry(0)) + F("</h2></div><div class='w3-cell-row'>");
    html += F("<div class='w3-cell w3-left w3-medium' style='width:120px'>");
    html += String(F("<img src='http://openweathermap.org/img/w/")) + htmlEscape(weatherClient.getIcon(0)) + F(".png' alt='") + htmlEscape(weatherClient.getDescription(0)) + F("'><br>");
    html += weatherClient.getHumidity(0) + F("% Humidity<br>");
    html += weatherClient.getDirectionText(0) + F(" / ") + weatherClient.getWind(0) + F(" <span class='w3-tiny'>") + getSpeedSymbol() + F("</span> Wind<br>");
    html += weatherClient.getPressure(0) + F(" Pressure<br>");
    html += F("</div>");
    html += F("<div class='w3-cell w3-container' style='width:100%'><p>");
    html += htmlEscape(weatherClient.getCondition(0)) + F(" (") + htmlEscape(weatherClient.getDescription(0)) + F(")<br>");
    html += temperature + F(" ") + getTempSymbol() + F("<br>");
    html += weatherClient.getHigh(0) + F("/") + weatherClient.getLow(0) + F(" ") + getTempSymbol() + F("<br>");
    html += time + F("<br>");
    html += String(F("<a href='https://www.google.com/maps/@")) + weatherClient.getLat(0) + F(",") + weatherClient.getLon(0) + F(",10000m/data=!3m1!1e3' target='_BLANK'><i class='fas fa-map-marker' style='color:red'></i> Map It!</a><br>");
    html += F("</p></div></div><hr>");
  }


  server.sendContent(String(html)); // spit out what we got
  html = ""; // fresh start


  if (OCTOPRINT_ENABLED) {
    html = F("<div class='w3-cell-row'>OctoPrint Status: ");
    if (printerClient.isPrinting()) {
      html += htmlEscape(printerClient.getState()) + F(" ") + htmlEscape(printerClient.getFileName()) + F(" (") + printerClient.getProgressCompletion() + F("%)");
    } else if (printerClient.isOperational()) {
      html += htmlEscape(printerClient.getState());
    } else if (printerClient.getError() != "") {
      html += htmlEscape(printerClient.getError());
    } else {
      html += F("Not Connected");
    }
    html += F("</div><br><hr>");
    server.sendContent(String(html));
    html = "";
  }

  if (NEWS_ENABLED) {
    html = String(F("<div class='w3-cell-row' style='width:100%'><h2>News (")) + NEWS_SOURCE + F(")</h2></div>");
    if (newsClient.getTitle(0) == "") {
      html += F("<p>Please <a href='/configurenews'>Configure News</a> API</p>");
      server.sendContent(html);
      html = "";
    } else {
      for (int inx = 0; inx < 10; inx++) {
        html = String(F("<div class='w3-cell-row'><a href='")) + htmlEscape(safeUrl(newsClient.getUrl(inx))) + F("' target='_BLANK'>") + htmlEscape(newsClient.getTitle(inx)) + F("</a></div>");
        html += htmlEscape(newsClient.getDescription(inx)) + F("<br/><br/>");
        server.sendContent(html);
        html = "";
      }
    }
  }

  sendFooter();
  server.sendContent("");
  server.client().stop();
  digitalWrite(externalLight, HIGH);
}

void configModeCallback (WiFiManager *myWiFiManager) {
  Serial.println(F("Modo de Configuracion"));
  Serial.println(WiFi.softAPIP());
  Serial.println(F("Wifi Manager"));
  Serial.println(F("Por favor conectar a AP"));
  Serial.println(myWiFiManager->getConfigPortalSSID());
  Serial.println(F("Para entrar a la configuracion del WIFI"));
  scrollMessage("Por favor conectar a AP: " + String(myWiFiManager->getConfigPortalSSID()));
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

void enableDisplay(boolean enable) {
  displayOn = enable;
  if (enable) {
    if (getMinutesFromLastDisplay() >= minutesBetweenDataRefresh) {
      // The display has been off longer than the minutes between refresh -- need to get fresh data
      lastEpoch = 0; // this should force a data pull of the weather
      displayOffEpoch = 0;  // reset
    }
    matrix.shutdown(false);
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
  if (state == scheduledDisplayState) {
    return; // no switch since the last check: keep any manual change
  }
  scheduledDisplayState = state;
  if (shouldBeOn != displayOn) {
    Serial.println(String("Horario: ") + (shouldBeOn ? "prender" : "apagar") + F(" el display (") + zeroPad(hour()) + F(":") + zeroPad(minute()) + F(")"));
    enableDisplay(shouldBeOn);
  }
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
    f.println("newsApiKey=" + NEWS_API_KEY);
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
    if (line.indexOf("newsApiKey=") >= 0) {
      NEWS_API_KEY = line.substring(line.lastIndexOf("newsApiKey=") + 11);
      NEWS_API_KEY.trim();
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
    
    if (line.indexOf("SHOW_DATE=") >= 0) {
      SHOW_DATE = line.substring(line.lastIndexOf("SHOW_DATE=") + 10).toInt();
    }
  }
  fr.close();
  sanitizeSettings();
  TIME_ZONE = applyTimeZone(TIME_ZONE);  // unknown ids fall back to the default zone
  matrix.setIntensity(displayIntensity);
  newsClient.updateNewsClient(NEWS_API_KEY, NEWS_SOURCE);
  weatherClient.updateWeatherApiKey(APIKEY);
  weatherClient.setMetric(IS_METRIC);
  weatherClient.updateLocation(LATITUDE, LONGITUDE);
  printerClient.updateOctoPrintClient(OctoPrintApiKey, OctoPrintServer, OctoPrintPort, OctoAuthUser, OctoAuthPass);
}

// Starts scrolling a text; loop() advances it with scrollStep().
void startScroll(const String& msg) {
  scrollText = msg + F(" "); // add a space at the end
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
  while (x + width - spacer >= 0 && letter >= 0) {
    if (letter < (int)scrollText.length()) {
      matrix.drawChar(x, y, scrollText[letter], HIGH, LOW, 1);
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

  // Print the static portions of the display before the main Message
  if (extraStuff) {
    if (!IS_24HOUR && IS_PM && isPM()) {
      matrix.drawPixel(matrix.width() - 1, 6, HIGH);
    }

    if (OCTOPRINT_ENABLED && OCTOPRINT_PROGRESS && printerClient.isPrinting()) {
      int numberOfLightPixels = (printerClient.getProgressCompletion().toFloat() / float(100)) * (matrix.width() - 1);
      matrix.drawFastHLine(0, 7, numberOfLightPixels, HIGH);
    }
    
  }
  
  matrix.setCursor(x, 0);
  matrix.print(msg);

  matrix.write();
}

// Text from outside services (weather, news, OctoPrint) is escaped before it goes into
// the web page, so a headline with < or quotes can't break the page or inject code.
String htmlEscape(const String& text) {
  String escaped;
  escaped.reserve(text.length() + 16);
  for (unsigned int i = 0; i < text.length(); i++) {
    char c = text.charAt(i);
    switch (c) {
      case '&': escaped += "&amp;"; break;
      case '<': escaped += "&lt;"; break;
      case '>': escaped += "&gt;"; break;
      case '"': escaped += "&quot;"; break;
      case '\'': escaped += "&#39;"; break;
      default: escaped += c;
    }
  }
  return escaped;
}

// Only http(s) links are used as href; anything else (e.g. "javascript:") becomes "#".
String safeUrl(const String& url) {
  if (url.startsWith("http://") || url.startsWith("https://")) {
    return url;
  }
  return "#";
}

// Sends one piece of an HTML page that is being streamed (chunked response).
void sendWebChunk(const String& html) {
  server.sendContent(html);
}

// Web form value without CR/LF, so a value can never add lines to conf.txt.
String argText(const String& name) {
  String value = server.arg(name);
  value.replace("\r", "");
  value.replace("\n", "");
  return value;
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
  if (OctoPrintPort < 1 || OctoPrintPort > 65535) {
    OctoPrintPort = 80;
  }
}

String decodeHtmlString(String msg) {
  String decodedMsg = msg;
  // Restore special characters that are misformed to %char by the client browser
  decodedMsg.replace("+", " ");
  decodedMsg.replace("%21", "!");
  decodedMsg.replace("%22", "");
  decodedMsg.replace("%23", "#");
  decodedMsg.replace("%24", "$");
  decodedMsg.replace("%25", "%");
  decodedMsg.replace("%26", "&");
  decodedMsg.replace("%27", "'");
  decodedMsg.replace("%28", "(");
  decodedMsg.replace("%29", ")");
  decodedMsg.replace("%2A", "*");
  decodedMsg.replace("%2B", "+");
  decodedMsg.replace("%2C", ",");
  decodedMsg.replace("%2F", "/");
  decodedMsg.replace("%3A", ":");
  decodedMsg.replace("%3B", ";");
  decodedMsg.replace("%3C", "<");
  decodedMsg.replace("%3D", "=");
  decodedMsg.replace("%3E", ">");
  decodedMsg.replace("%3F", "?");
  decodedMsg.replace("%40", "@");
  decodedMsg.toUpperCase();
  decodedMsg.trim();
  return decodedMsg;
}
