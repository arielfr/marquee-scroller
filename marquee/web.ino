/**********************************************
  Web interface: pages, forms and actions.

  Pages are streamed through HtmlWriter (fixed text from flash, values escaped on the
  fly), so a page never sits in RAM as a whole. The style sheet is served from flash
  at /s.css and cached by the browser. Forms and actions use POST; a plain GET to an
  action URL just goes back home, so a link preview or a bookmark can't restart or
  reset the clock.
***********************************************/

#include "HtmlWriter.h"
#include "WebStyle.h"
#include "I18n.h"
#include "FootballClient.h"
#include "F1Client.h"

#define REPO_URL "https://github.com/arielfr/marquee-scroller"

HtmlWriter html(server);
extern FootballClient footballClient;  // football.ino
extern F1Client f1Client;              // f1.ino
extern F1Weekend f1Wk;

// Which tab is highlighted in the top bar
const uint8_t PAGE_HOME = 0, PAGE_SETTINGS = 1, PAGE_NEWS = 2, PAGE_OCTOPRINT = 3, PAGE_WIDE = 4, PAGE_FORECAST = 5, PAGE_DATES = 6, PAGE_NONE = 7, PAGE_FOOTBALL = 8, PAGE_F1 = 9;

void registerWebRoutes() {
  server.on("/", HTTP_GET, handleHomePage);
  server.on("/s.css", HTTP_GET, handleStyle);
  server.on("/favicon.svg", HTTP_GET, handleFavicon);
  server.on("/configure", HTTP_GET, handleConfigure);
  server.on("/configurenews", HTTP_GET, handleNewsConfigure);
  server.on(F("/configureforecast"), HTTP_GET, handleForecastConfigure);
  server.on(F("/configuredates"), HTTP_GET, handleDatesConfigure);
  server.on(F("/configurefootball"), HTTP_GET, handleFootballConfigure);
  server.on(F("/configuref1"), HTTP_GET, handleF1Configure);
  server.on("/configureoctoprint", HTTP_GET, handleOctoprintConfigure);
  server.on("/configurewideclock", HTTP_GET, handleWideClockConfigure);
  server.on("/api/status", HTTP_GET, handleApiStatus);

  // Forms
  server.on("/locations", HTTP_POST, handleLocations);
  server.on("/savenews", HTTP_POST, handleSaveNews);
  server.on(F("/saveforecast"), HTTP_POST, handleSaveForecast);
  server.on(F("/savedates"), HTTP_POST, handleSaveDates);
  server.on(F("/savefootball"), HTTP_POST, handleSaveFootball);
  server.on(F("/savef1"), HTTP_POST, handleSaveF1);
  server.on("/saveoctoprint", HTTP_POST, handleSaveOctoprint);
  server.on("/savewideclock", HTTP_POST, handleSaveWideClock);

  // Actions
  server.on("/pull", HTTP_POST, handlePull);
  server.on(F("/testalert"), HTTP_POST, handleTestAlert);
  server.on(F("/testdate"), HTTP_POST, handleTestDate);
  server.on(F("/testfootball"), HTTP_POST, handleTestFootball);
  server.on(F("/testf1"), HTTP_POST, handleTestF1);
  server.on("/display", HTTP_POST, handleDisplay);
  server.on("/restart", HTTP_POST, handleRestart);
  server.on("/systemreset", HTTP_POST, handleSystemReset);
  server.on("/forgetwifi", HTTP_POST, handleForgetWifi);

  // Anything else (including a GET to a form or action URL) goes back home
  server.onNotFound(redirectHome);
  // Firmware update from the browser (open: no credentials, like the rest of the page)
  server.on("/update", HTTP_GET, handleUpdatePage);
  server.on("/update", HTTP_POST, handleUpdateDone, handleUpdateUpload);
}

//************************************************************
// Common parts
//************************************************************

void handleStyle() {
  server.sendHeader(F("Cache-Control"), F("public, max-age=31536000, immutable"));
  server.send_P(200, "text/css", WEB_CSS);
}

void handleFavicon() {
  server.sendHeader(F("Cache-Control"), F("public, max-age=31536000, immutable"));
  server.send_P(200, "image/svg+xml", WEB_FAVICON);
}

void redirectTo(const String& location) {
  server.sendHeader(F("Location"), location, true);
  server.sendHeader(F("Cache-Control"), F("no-cache, no-store"));
  server.send(303, "text/plain", "");
}

void redirectHome() {
  redirectTo("/");
}

// Starts a page: <head>, top bar with the tabs, and the opening of <main>.
// refreshSeconds > 0 sends the browser back home after that many seconds.
void pageStart(const __FlashStringHelper* title, uint8_t current, int refreshSeconds) {
  digitalWrite(externalLight, LOW);
  html.begin();
  html.p(PSTR("<!DOCTYPE html><html lang="));
  html.p(T(T_HTML_LANG));
  html.p(PSTR("><head><meta charset=utf-8>"
              "<meta name=viewport content=\"width=device-width,initial-scale=1\">"
              "<link rel=icon type=image/svg+xml href=/favicon.svg><link rel=stylesheet href=\"/s.css?v="));
  html.s(webCssVersion());
  html.p(PSTR("\">"
              // light/dark choice saved in this browser (before drawing, so the page does not flash)
              "<script>try{var t=localStorage.t;if(t)document.documentElement.dataset.t=t}catch(e){}</script>"));
  if (refreshSeconds > 0) {
    html.p(PSTR("<meta http-equiv=refresh content=\""));
    html.n(refreshSeconds);
    html.p(PSTR(";url=/\">"));
  }
  html.p(PSTR("<title>"));
  html.p((PGM_P)title);
  // Top bar: "Inicio" and a "Ajustes" menu (a <details>: it opens without JavaScript; the
  // small script only closes it on a click outside or Escape), then the theme button.
  html.p(PSTR(" · Marquee</title></head><body><header><div class=w><b>Marquee</b><nav>"));
  navLink(PSTR("/"), T(T_NAV_HOME), current == PAGE_HOME);
  html.p(current != PAGE_HOME && current != PAGE_NONE ? PSTR("<details class=mn><summary class=on>")
                                                       : PSTR("<details class=mn><summary>"));
  html.p(T(T_NAV_SETTINGS));
  html.p(PSTR("</summary><div>"));
  menuLink(PSTR("/configure"), PSTR("⚙️"), T(T_NAV_GENERAL), current == PAGE_SETTINGS);
  menuLink(PSTR("/configureforecast"), PSTR("🌦️"), T(T_NAV_FORECAST), current == PAGE_FORECAST);
  menuLink(PSTR("/configuredates"), PSTR("🎂"), T(T_NAV_DATES), current == PAGE_DATES);
  menuLink(PSTR("/configurefootball"), PSTR("⚽"), T(T_NAV_FOOTBALL), current == PAGE_FOOTBALL);
  menuLink(PSTR("/configuref1"), PSTR("🏁"), T(T_NAV_F1), current == PAGE_F1);
  menuLink(PSTR("/configurenews"), PSTR("📰"), T(T_NAV_NEWS), current == PAGE_NEWS);
  menuLink(PSTR("/configureoctoprint"), PSTR("🖨️"), PSTR("OctoPrint"), current == PAGE_OCTOPRINT);
  if (numberOfHorizontalDisplays >= 8) {
    menuLink(PSTR("/configurewideclock"), PSTR("🕰️"), T(T_NAV_WIDE), current == PAGE_WIDE);
  }
  html.p(PSTR("</div></details></nav><button class=tg type=button aria-label=\""));
  html.p(T(T_THEME_TOGGLE));
  html.p(PSTR("\" onclick=\"var d=document.documentElement,"
              "c=d.dataset.t||(matchMedia('(prefers-color-scheme:dark)').matches?'d':'l'),n=c=='d'?'l':'d';"
              "d.dataset.t=n;try{localStorage.t=n}catch(e){}\"></button></div></header>"
              "<script>(function(){var m=document.querySelector('.mn');"
              "document.addEventListener('click',function(e){if(m.open&&!m.contains(e.target))m.open=false});"
              "document.addEventListener('keydown',function(e){if(e.key=='Escape')m.open=false})})()</script>"
              "<main class=w>"));
  if (server.hasArg("ok")) {
    html.p(PSTR("<p class=ok>"));
    html.p(T(T_SAVED));
    html.p(PSTR("</p>"));
  }
}

void navLink(PGM_P href, PGM_P label, boolean active) {
  html.p(PSTR("<a href=\""));
  html.p(href);
  html.p(active ? PSTR("\" aria-current=page>") : PSTR("\">"));
  html.p(label);
  html.p(PSTR("</a>"));
}

// A link of the "Ajustes" menu, with its icon (an emoji).
void menuLink(PGM_P href, PGM_P icon, PGM_P label, boolean active) {
  html.p(PSTR("<a href=\""));
  html.p(href);
  html.p(active ? PSTR("\" aria-current=page><i>") : PSTR("\"><i>"));
  html.p(icon);
  html.p(PSTR("</i>"));
  html.p(label);
  html.p(PSTR("</a>"));
}

// Closes <main> and adds the footer (version, next refresh, WiFi, memory, about).
void pageEnd() {
  html.p(PSTR("</main><footer>v" VERSION));
  html.p(T(T_FOOT_NEXT));
  html.s(getTimeTillUpdate());
  html.p(PSTR(" · WiFi "));
  html.n(getWifiQuality());
  html.p(T(T_FOOT_RAM));
  html.s(String(ESP.getFreeHeap() / 1024.0, 1));
  html.p(T(T_FOOT_BLOCK));
  html.s(String(ESP.getMaxFreeBlockSize() / 1024.0, 1));
  html.p(PSTR(" KB)<br><a href=\"" REPO_URL "\" target=_blank rel=noopener>"));
  html.p(T(T_ABOUT));
  html.p(PSTR("</a></footer></body></html>"));
  html.end();
  digitalWrite(externalLight, HIGH);
}

// A page with only a title, a text and a "back" button.
void messagePage(const __FlashStringHelper* title, const String& text, int refreshSeconds) {
  pageStart(title, PAGE_NONE, refreshSeconds);
  html.p(PSTR("<section class=c><h1>"));
  html.p((PGM_P)title);
  html.p(PSTR("</h1><p>"));
  html.e(text);
  html.p(PSTR("</p><a class=\"b p\" href=\"/\">"));
  html.p(T(T_BACK_HOME));
  html.p(PSTR("</a></section>"));
  pageEnd();
}

// Form building blocks
void checkboxRow(PGM_P name, PGM_P label, boolean checked) {
  html.p(PSTR("<label class=t><span>"));
  html.p(label);
  html.p(PSTR("</span><input type=checkbox name="));
  html.p(name);
  html.p(checked ? PSTR(" checked></label>") : PSTR("></label>"));
}

void textField(PGM_P name, PGM_P label, const String& value, int maxLength, PGM_P extra) {
  html.p(PSTR("<label><span>"));
  html.p(label);
  html.p(PSTR("</span><input name="));
  html.p(name);
  html.p(PSTR(" value=\""));
  html.e(value);
  html.p(PSTR("\" maxlength="));
  html.n(maxLength);
  if (extra != nullptr) {
    html.p(PSTR(" "));
    html.p(extra);
  }
  html.p(PSTR("></label>"));
}

void option(const String& value, const String& label, boolean selected) {
  html.p(PSTR("<option value=\""));
  html.e(value);
  html.p(selected ? PSTR("\" selected>") : PSTR("\">"));
  html.e(label);
}

void saveButton() {
  html.p(PSTR("<div class=sv><button class=\"b p\">"));
  html.p(T(T_SAVE));
  html.p(PSTR("</button></div></form>"));
}

void actionButton(PGM_P action, PGM_P label, PGM_P cssClass, PGM_P confirmText) {
  html.p(PSTR("<form method=post action=\""));
  html.p(action);
  html.p(PSTR("\""));
  if (confirmText != nullptr) {
    html.p(PSTR(" onsubmit=\"return confirm('"));
    html.p(confirmText);
    html.p(PSTR("')\""));
  }
  html.p(PSTR("><button class=\""));
  html.p(cssClass);
  html.p(PSTR("\">"));
  html.p(label);
  html.p(PSTR("</button></form>"));
}

//************************************************************
// Home
//************************************************************

// Weather icon code from OpenWeatherMap (e.g. "10d") -> emoji (no downloads needed).
String weatherEmoji(const String& icon) {
  String code = icon.substring(0, 2);
  if (code == "01") return icon.endsWith("n") ? "🌙" : "☀️";
  if (code == "02") return "⛅";
  if (code == "03" || code == "04") return "☁️";
  if (code == "09" || code == "10") return "🌧️";
  if (code == "11") return "⛈️";
  if (code == "13") return "❄️";
  if (code == "50") return "🌫️";
  return "🌡️";
}

String clockText() {
  if (!clockIsSet()) {
    return "--:--";
  }
  if (IS_24HOUR) {
    return zeroPad(hour()) + ":" + zeroPad(minute());
  }
  return String(hourFormat12()) + ":" + zeroPad(minute()) + " " + amPm();
}

void handleHomePage() {
  pageStart(TF(T_NAV_HOME), PAGE_HOME, 0);

  // Weather
  html.p(PSTR("<section class=c>"));
  if (weatherClient.getCity(0) == "") {
    html.p(PSTR("<h2>"));
    html.p(T(T_WEATHER));
    html.p(PSTR("</h2><p>"));
    html.p(T(T_WEATHER_SETUP));
    html.p(PSTR("<a href=\"/configure\">"));
    html.p(T(T_NAV_GENERAL));
    html.p(PSTR("</a>.</p>"));
    if (weatherClient.getError() != "") {
      html.p(PSTR("<p class=m>"));
      html.p(T(T_ERROR_PREFIX));
      html.e(weatherClient.getError());
      html.p(PSTR("</p>"));
    }
  } else {
    String temperature = weatherClient.getTemp(0);
    int dot = temperature.indexOf('.');
    if (dot != -1 && (int)temperature.length() > dot + 2) {
      temperature.remove(dot + 2);  // one decimal
    }
    html.p(PSTR("<h2>"));
    html.p(T(T_WEATHER));
    html.p(PSTR(" · "));
    html.e(weatherClient.getCity(0));
    html.p(PSTR(", "));
    html.e(weatherClient.getCountry(0));
    html.p(PSTR("</h2><div class=x><i role=img aria-label=\""));
    html.e(weatherClient.getDescription(0));
    html.p(PSTR("\">"));
    html.s(weatherEmoji(weatherClient.getIcon(0)));
    html.p(PSTR("</i><div><b>"));
    html.e(temperature);
    html.p(PSTR("°"));
    html.s(getTempSymbol());
    html.p(PSTR("</b><p class=m>"));
    html.e(weatherClient.getDescription(0));
    html.p(T(T_HIGH));
    html.e(weatherClient.getHigh(0));
    html.p(T(T_LOW));
    html.e(weatherClient.getLow(0));
    html.p(PSTR("°</p></div></div><dl><div><dt>"));
    html.p(T(T_HUMIDITY));
    html.p(PSTR("</dt><dd>"));
    html.e(weatherClient.getHumidityRounded(0));
    html.p(PSTR("%</dd></div><div><dt>"));
    html.p(T(T_WIND));
    html.p(PSTR("</dt><dd>"));
    html.e(weatherClient.getDirectionText(0));
    html.p(PSTR(" "));
    html.e(weatherClient.getWindRounded(0));
    html.p(IS_METRIC ? PSTR(" km/h") : PSTR(" mph"));
    html.p(PSTR("</dd></div><div><dt>"));
    html.p(T(T_PRESSURE));
    html.p(PSTR("</dt><dd>"));
    html.e(weatherClient.getPressure(0));
    html.p(IS_METRIC ? PSTR(" hPa") : PSTR(" inHg"));
    html.p(PSTR("</dd></div></dl><p class=m>"));
    html.p(T(dayId(weekday())));
    html.p(PSTR(" "));
    if (uiLang == LANG_EN) {  // "Wednesday Dec 3"
      html.p(T(monthId(month())));
      html.p(PSTR(" "));
      html.n(day());
    } else {                  // "Miércoles 3 Dic"
      html.n(day());
      html.p(PSTR(" "));
      html.p(T(monthId(month())));
    }
    html.p(PSTR(", "));
    html.s(clockText());
    html.p(PSTR(" · <a href=\"https://www.google.com/maps/@"));
    html.e(weatherClient.getLat(0));
    html.p(PSTR(","));
    html.e(weatherClient.getLon(0));
    html.p(PSTR(",10000m/data=!3m1!1e3\" target=_blank rel=noopener>"));
    html.p(T(T_VIEW_MAP));
    html.p(PSTR("</a></p><p class=m>"));
    // sunrise, sunset and moon (always on the web page, whatever the display settings)
    if (weatherClient.getSunrise() != 0) {
      html.p(PSTR("🌅 "));
      html.e(fillText(D_SUNRISE, timeOfDay(weatherClient.getSunrise())));
      html.p(PSTR(" · 🌇 "));
      html.e(fillText(D_SUNSET, timeOfDay(weatherClient.getSunset())));
      html.p(PSTR(" · "));
    }
    html.s(moonEmoji(time(nullptr)));
    html.p(PSTR(" "));
    html.p(T(moonPhaseText(time(nullptr))));
    html.p(PSTR("</p>"));
    if (weatherClient.getError() != "") {
      html.p(PSTR("<p class=m>"));
      html.p(T(T_ERROR_PREFIX));
      html.e(weatherClient.getError());
      html.p(PSTR("</p>"));
    }
  }
  html.p(PSTR("</section>"));

  if (FORECAST_ENABLED) {
    forecastCard();
  }

  if (FOOTBALL_ENABLED) {
    footballCard();
  }

  if (F1_ENABLED) {
    f1Card();
  }

  // OctoPrint
  if (OCTOPRINT_ENABLED) {
    html.p(PSTR("<section class=c><h2>OctoPrint</h2>"));
    if (printerClient.isPrinting()) {
      html.p(PSTR("<p>"));
      html.p(T(T_PRINTING));
      html.p(PSTR("<b>"));
      html.e(printerClient.getFileName());
      html.p(PSTR("</b></p><progress value=\""));
      html.n(printerClient.getProgressCompletion().toInt());
      html.p(PSTR("\" max=100></progress><p class=m>"));
      html.n(printerClient.getProgressCompletion().toInt());
      html.p(PSTR("% · "));
      html.e(printerClient.getState());
      html.p(PSTR("</p>"));
    } else {
      html.p(PSTR("<p>"));
      if (printerClient.isOperational()) {
        html.e(printerClient.getState());
      } else if (printerClient.getError() != "") {
        html.e(printerClient.getError());
      } else if (printerClient.getState() != "") {
        html.e(printerClient.getState());
      } else {
        html.p(T(T_NO_CONNECTION));
      }
      html.p(PSTR("</p>"));
    }
    html.p(PSTR("</section>"));
  }

  // News
  if (NEWS_ENABLED) {
    html.p(PSTR("<section class=c><h2>"));
    html.p(T(T_NAV_NEWS));
    if (newsLabel != "") {
      html.p(PSTR(" · "));
      html.e(newsLabel);
    }
    html.p(PSTR("</h2>"));
    const NewsClient::Stats& st = newsClient.stats();
    if (st.error != "") {
      html.p(PSTR("<p>"));
      html.p(T(T_NEWS_FAILED));
      if (st.error == "memory") {
        html.p(T(T_NEWS_LOW_MEMORY));
      } else {
        html.e(st.error);
      }
      html.p(PSTR("</p>"));
    }
    if (newsClient.count() == 0) {
      if (st.error == "") {
        html.p(PSTR("<p>"));
        html.p(st.httpCode == 200 ? T(T_NEWS_NONE) : T(T_NEWS_EMPTY));
        html.p(PSTR("</p>"));
      }
    } else {
      html.p(PSTR("<ol>"));
      for (int inx = 0; inx < newsClient.count(); inx++) {
        html.p(PSTR("<li>"));
        html.e(newsClient.getTitle(inx));
        String age = newsAge(newsClient.getPublished(inx));
        if (age != "") {
          html.p(PSTR("<small>"));
          html.e(age);
          html.p(PSTR("</small>"));
        }
        html.p(PSTR("</li>"));
      }
      html.p(PSTR("</ol>"));
      if (st.widened) {
        html.p(PSTR("<p class=m>"));
        html.p(T(T_NEWS_WIDENED));
        html.p(PSTR("</p>"));
      }
    }
    html.p(PSTR("</section>"));
  }

  // Actions
  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_ACTIONS));
  html.p(PSTR("</h2><div class=k>"));
  actionButton(PSTR("/pull"), T(T_REFRESH_DATA), PSTR("b p"), nullptr);
  actionButton(PSTR("/display"), T(displayOn ? T_DISPLAY_OFF_BTN : T_DISPLAY_ON_BTN), PSTR("b"), nullptr);
  actionButton(PSTR("/restart"), T(T_RESTART), PSTR("b"), T(T_RESTART_CONFIRM));
  html.p(PSTR("<a class=b href=\"/update\">"));
  html.p(T(T_FW_TITLE));
  html.p(PSTR("</a>"));
  actionButton(PSTR("/systemreset"), T(T_RESET), PSTR("b d"), T(T_RESET_CONFIRM));
  actionButton(PSTR("/forgetwifi"), T(T_FORGET_WIFI), PSTR("b d"), T(T_FORGET_CONFIRM));
  html.p(PSTR("</div></section>"));

  pageEnd();
}

//************************************************************
// Settings (Ajustes)
//************************************************************

// The time zone list is written by TimeFormat.cpp; it hands the HTML over in pieces.
void writeZoneOption(const String& piece) {
  html.s(piece);
}

void handleConfigure() {
  pageStart(TF(T_NAV_GENERAL), PAGE_SETTINGS, 0);
  html.p(PSTR("<form method=post action=\"/locations\">"));

  // Language
  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_LANGUAGE));
  html.p(PSTR("</h2><label><span>"));
  html.p(T(T_LANGUAGE));
  html.p(PSTR("</span><select name=lang>"));
  option("es", "Español", uiLang == LANG_ES);
  option("en", "English", uiLang == LANG_EN);
  html.p(PSTR("</select></label></section>"));

  // Time
  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_TIME));
  html.p(PSTR("</h2><label><span>"));
  html.p(T(T_TIME_ZONE));
  html.p(PSTR("</span><select name=timezone>"));
  writeTimeZoneOptions(TIME_ZONE, writeZoneOption);
  html.p(PSTR("</select></label>"));
  checkboxRow(PSTR("is24hour"), T(T_24H), IS_24HOUR);
  checkboxRow(PSTR("isPM"), T(T_PM_IND), IS_PM);
  checkboxRow(PSTR("flashseconds"), T(T_FLASH_COLON), flashOnSeconds);
  checkboxRow(PSTR("hoursweep"), T(T_HOUR_SWEEP), HOUR_SWEEP);
  html.p(PSTR("</section>"));

  // Weather
  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_WEATHER));
  html.p(PSTR("</h2>"));
  textField(PSTR("openWeatherMapApiKey"), T(T_OWM_KEY), APIKEY, 70, PSTR("autocomplete=off spellcheck=false"));
  html.p(PSTR("<p class=m>"));
  if (weatherClient.getCity(0) != "") {
    html.p(T(T_LOCATION));
    html.e(weatherClient.getCity(0));
    html.p(PSTR(", "));
    html.e(weatherClient.getCountry(0));
    html.p(PSTR(" · "));
  }
  html.p(PSTR("<a href=\"https://openweathermap.org/find\" target=_blank rel=noopener>"));
  html.p(T(T_FIND_COORDS));
  html.p(PSTR("</a></p><div class=g>"));
  textField(PSTR("latitude"), T(T_LATITUDE), LATITUDE, 20, PSTR("inputmode=decimal"));
  textField(PSTR("longitude"), T(T_LONGITUDE), LONGITUDE, 20, PSTR("inputmode=decimal"));
  html.p(PSTR("</div>"));
  checkboxRow(PSTR("metric"), T(T_METRIC), IS_METRIC);
  checkboxRow(PSTR("showdate"), T(T_SHOW_DATE), SHOW_DATE);
  checkboxRow(PSTR("showcity"), T(T_SHOW_CITY), SHOW_CITY);
  checkboxRow(PSTR("showhighlow"), T(T_SHOW_HIGHLOW), SHOW_HIGHLOW);
  checkboxRow(PSTR("showcondition"), T(T_SHOW_CONDITION), SHOW_CONDITION);
  checkboxRow(PSTR("showhumidity"), T(T_SHOW_HUMIDITY), SHOW_HUMIDITY);
  checkboxRow(PSTR("showwind"), T(T_SHOW_WIND), SHOW_WIND);
  checkboxRow(PSTR("showpressure"), T(T_SHOW_PRESSURE), SHOW_PRESSURE);
  checkboxRow(PSTR("showsun"), T(T_SHOW_SUN), SHOW_SUN);
  checkboxRow(PSTR("showmoon"), T(T_SHOW_MOON), SHOW_MOON);
  html.p(PSTR("</section>"));

  // Display
  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_DISPLAY));
  html.p(PSTR("</h2>"));
  textField(PSTR("marqueeMsg"), T(T_OWN_MSG), marqueeMessage, 60, nullptr);
  html.p(PSTR("<div class=g><label><span>"));
  html.p(T(T_TURNS_ON));
  html.p(PSTR("</span><input type=time name=startTime value=\""));
  html.e(timeDisplayTurnsOn);
  html.p(PSTR("\"></label><label><span>"));
  html.p(T(T_TURNS_OFF));
  html.p(PSTR("</span><input type=time name=endTime value=\""));
  html.e(timeDisplayTurnsOff);
  html.p(PSTR("\"></label><label><span>"));
  html.p(T(T_BRIGHTNESS));
  html.p(PSTR("</span><input type=number name=ledintensity min=0 max=15 value="));
  html.n(displayIntensity);
  html.p(PSTR("></label><label><span>"));
  html.p(T(T_SPEED));
  html.p(PSTR("</span><select name=scrollspeed>"));
  option("35", TF(T_SLOW), displayScrollSpeed == 35);
  option("25", TF(T_NORMAL), displayScrollSpeed == 25);
  option("15", TF(T_FAST), displayScrollSpeed == 15);
  option("10", TF(T_VFAST), displayScrollSpeed == 10);
  html.p(PSTR("</select></label><label><span>"));
  html.p(T(T_DATA_EVERY));
  html.p(PSTR("</span><select name=refresh>"));
  minuteOptions(minutesBetweenDataRefresh);
  html.p(PSTR("</select></label><label><span>"));
  html.p(T(T_TEXT_EVERY));
  html.p(PSTR("</span><select name=refreshDisplay>"));
  minuteOptions(minutesBetweenScrolling);
  html.p(PSTR("</select></label></div><p class=m>"));
  html.p(T(T_SCHEDULE_NOTE));
  html.p(PSTR("</p></section>"));

  saveButton();
  pageEnd();
}

// <option>s of the "every (min)" dropdowns: 10 to 60, every 5 minutes.
void minuteOptions(int selected) {
  for (int minutes = MINUTES_MIN; minutes <= MINUTES_MAX; minutes += MINUTES_STEP) {
    option(String(minutes), String(minutes), selected == minutes);
  }
}

void handleLocations() {
  uiLang = langFromCode(argText("lang"));
  weatherClient.setLang(FPSTR(T(T_OWM_LANG)));
  TIME_ZONE = argText("timezone");
  APIKEY = argText("openWeatherMapApiKey");
  LATITUDE = argText("latitude");
  LONGITUDE = argText("longitude");
  flashOnSeconds = server.hasArg("flashseconds");
  HOUR_SWEEP = server.hasArg(F("hoursweep"));
  IS_24HOUR = server.hasArg("is24hour");
  IS_PM = server.hasArg("isPM");
  SHOW_DATE = server.hasArg("showdate");
  SHOW_CITY = server.hasArg("showcity");
  SHOW_CONDITION = server.hasArg("showcondition");
  SHOW_HUMIDITY = server.hasArg("showhumidity");
  SHOW_WIND = server.hasArg("showwind");
  SHOW_PRESSURE = server.hasArg("showpressure");
  SHOW_HIGHLOW = server.hasArg("showhighlow");
  SHOW_SUN = server.hasArg(F("showsun"));
  SHOW_MOON = server.hasArg(F("showmoon"));
  IS_METRIC = server.hasArg("metric");
  marqueeMessage = argText("marqueeMsg");
  marqueeMessage.trim();
  marqueeMessage.toUpperCase();  // the scrolling text has always been upper case
  timeDisplayTurnsOn = argText("startTime");
  timeDisplayTurnsOff = argText("endTime");
  scheduledDisplayState = -1;  // apply the new schedule right away
  displayIntensity = argText("ledintensity").toInt();
  minutesBetweenDataRefresh = argText("refresh").toInt();
  minutesBetweenScrolling = argText("refreshDisplay").toInt();
  displayScrollSpeed = argText("scrollspeed").toInt();
  weatherClient.setMetric(IS_METRIC);
  invalidateClock();
  writeCityIds();
  getWeatherData(); // this will force a data pull for new weather
  redirectTo("/configure?ok");
}

//************************************************************
// News
//************************************************************

void handleNewsConfigure() {
  pageStart(TF(T_NAV_NEWS), PAGE_NEWS, 0);
  html.p(PSTR("<form method=post action=\"/savenews\"><section class=c><h2>"));
  html.p(T(T_NAV_NEWS));
  html.p(PSTR("</h2>"));
  checkboxRow(PSTR("displaynews"), T(T_NEWS_SHOW), NEWS_ENABLED);

  html.p(PSTR("<label><span>"));
  html.p(T(T_NEWS_PAPER));
  html.p(PSTR("</span><select name=newssource>"));
  writeNewsSourceOptions(NEWS_SOURCE);
  html.p(PSTR("</select></label>"));

  html.p(PSTR("<label><span>"));
  html.p(T(T_NEWS_PERIOD));
  html.p(PSTR("</span><select name=newshours>"));
  static const uint8_t HOURS[] = {1, 3, 6, 12, 24};
  for (uint8_t h : HOURS) {
    option(String(h), String(h) + " " + TF(h == 1 ? T_HOUR : T_HOURS), NEWS_HOURS == h);
  }
  html.p(PSTR("</select></label><label><span>"));
  html.p(T(T_NEWS_MODE));
  html.p(PSTR("</span><select name=newsall>"));
  option("0", TF(T_NEWS_ONE), !NEWS_ALL);
  option("1", TF(T_NEWS_ALL), NEWS_ALL);
  html.p(PSTR("</select></label>"));
  checkboxRow(PSTR("newsprefix"), T(T_NEWS_PREFIX), NEWS_PREFIX);
  checkboxRow(PSTR("newswiden"), T(T_NEWS_WIDEN), NEWS_WIDEN);
  textField(PSTR("newsexclude"), T(T_NEWS_EXCLUDE), NEWS_EXCLUDE, 120, PSTR("spellcheck=false"));
  html.p(PSTR("<p class=m>"));
  html.p(T(T_NEWS_NOTE));
  html.p(PSTR("</p></section>"));
  saveButton();
  pageEnd();
}

// Reads the next record of a PROGMEM list of "a|b|c\n" lines into fields (truncated to
// their size). Returns false at the end of the list.
bool nextRecord(PGM_P list, size_t& pos, char** fields, const size_t* sizes, int count) {
  if (pgm_read_byte(list + pos) == 0) {
    return false;
  }
  for (int f = 0; f < count; f++) {
    size_t n = 0;
    char c;
    while ((c = pgm_read_byte(list + pos)) != 0 && c != '|' && c != '\n') {
      if (n < sizes[f] - 1) {
        fields[f][n++] = c;
      }
      pos++;
    }
    fields[f][n] = 0;
    if (c == '|') {
      pos++;
    }
  }
  while (pgm_read_byte(list + pos) != 0 && pgm_read_byte(list + pos) != '\n') pos++;  // extra fields
  if (pgm_read_byte(list + pos) == '\n') pos++;
  return true;
}

bool nextNewsSource(size_t& pos, NewsSource& src) {
  char* fields[5] = {src.country, src.id, src.flags, src.name, src.url};
  static const size_t sizes[5] = {sizeof(src.country), sizeof(src.id), sizeof(src.flags), sizeof(src.name), sizeof(src.url)};
  return nextRecord(NEWS_SOURCES, pos, fields, sizes, 5);
}

bool findNewsSource(const String& id, NewsSource& src) {
  size_t pos = 0;
  while (nextNewsSource(pos, src)) {
    if (id == src.id) {
      return true;
    }
  }
  return false;
}

// Group code of NewsSources.h ("ar", "int") -> its name in the current language.
TextId countryId(const char* code) {
  static const char CODES[] PROGMEM = "ar|uy|cl|mx|co|es|us|gb|int|";
  static const TextId IDS[] = {C_AR, C_UY, C_CL, C_MX, C_CO, C_ES, C_US, C_GB, C_INT};
  size_t pos = 0;
  for (TextId id : IDS) {
    size_t len = strlen(code);
    if (strncmp_P(code, CODES + pos, len) == 0 && pgm_read_byte(CODES + pos + len) == '|') {
      return id;
    }
    while (pgm_read_byte(CODES + pos) != '|') pos++;
    pos++;
  }
  return C_INT;
}

// <option>s of the newspaper <select>, grouped by country.
void writeNewsSourceOptions(const String& selected) {
  NewsSource src;
  char group[4] = "";
  size_t pos = 0;
  while (nextNewsSource(pos, src)) {
    if (strcmp(src.country, group) != 0) {
      if (group[0] != 0) {
        html.p(PSTR("</optgroup>"));
      }
      html.p(PSTR("<optgroup label=\""));
      html.p(T(countryId(src.country)));
      html.p(PSTR("\">"));
      strcpy(group, src.country);
    }
    option(src.id, src.name, selected == src.id);
  }
  if (group[0] != 0) {
    html.p(PSTR("</optgroup>"));
  }
}

// Applies the news settings to the client. A source that is not in the list (e.g. an id of
// the old NewsAPI version) is renamed, or replaced by the default newspaper.
void applyNewsSettings() {
  NewsClient::Config nc;
  NewsSource src;
  if (!findNewsSource(NEWS_SOURCE, src)) {
    String renamed = DEFAULT_NEWS_SOURCE;
    char oldId[32], newId[24];
    char* fields[2] = {oldId, newId};
    static const size_t sizes[2] = {sizeof(oldId), sizeof(newId)};
    size_t pos = 0;
    while (nextRecord(NEWS_SOURCE_RENAMES, pos, fields, sizes, 2)) {
      if (NEWS_SOURCE == oldId) {
        renamed = newId;
        break;
      }
    }
    NEWS_SOURCE = renamed;
    findNewsSource(NEWS_SOURCE, src);
  }
  nc.url = src.url;
  nc.sorted = src.flags[0] == 's';
  newsLabel = src.name;
  nc.windowHours = NEWS_HOURS;
  nc.widenIfEmpty = NEWS_WIDEN;
  nc.exclude = NEWS_EXCLUDE;
  newsClient.configure(nc);
}

// "hace 12 min" / "hace 3 h" for a headline published at the given UTC time.
String newsAge(uint32_t published) {
  time_t nowUtc = time(nullptr);
  if (published == 0 || nowUtc < (time_t)published) {
    return "";
  }
  long minutes = (nowUtc - published) / 60;
  String text = TF(minutes < 60 ? T_AGO_MIN : T_AGO_HOURS);
  text.replace("{}", String(minutes < 60 ? minutes : minutes / 60));
  return text;
}

void handleSaveNews() {
  NEWS_ENABLED = server.hasArg("displaynews");
  String source = argText("newssource");
  source.trim();
  if (source != "") {
    NEWS_SOURCE = source;  // never save an empty source
  }
  NEWS_HOURS = server.arg("newshours").toInt();
  NEWS_ALL = server.arg("newsall") == "1";
  NEWS_PREFIX = server.hasArg("newsprefix");
  NEWS_WIDEN = server.hasArg("newswiden");
  NEWS_EXCLUDE = argText("newsexclude");
  NEWS_EXCLUDE.trim();
  invalidateClock();
  writeCityIds();  // also sanitizes the numbers
  applyNewsSettings();
  newsIndex = 0;
  if (NEWS_ENABLED) {
    newsClient.update();
  }
  redirectTo("/configurenews?ok");
}

//************************************************************
// Forecast (alerts.ino)
//************************************************************

PGM_P alertEmoji(uint8_t type) {
  switch (type) {
    case AL_RAIN: return PSTR("🌧️");
    case AL_STOP: return PSTR("🌤️");
    case AL_STORM: return PSTR("⛈️");
    case AL_WIND: return PSTR("💨");
    case AL_FROST: return PSTR("❄️");
    default: return PSTR("🌡️");
  }
}

// Home page card: current alerts and today / tomorrow.
void forecastCard() {
  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_NAV_FORECAST));
  html.p(PSTR("</h2>"));
  if (forecastClient.getError() != "") {
    html.p(PSTR("<p>"));
    html.p(T(T_FC_FAILED));
    html.e(forecastClient.getError());
    html.p(PSTR("</p>"));
  }
  if (forecastClient.lastUpdate() == 0) {
    if (forecastClient.getError() == "") {
      html.p(PSTR("<p>"));
      html.p(T(T_FC_WAITING));
      html.p(PSTR("</p>"));
    }
    html.p(PSTR("</section>"));
    return;
  }
  evaluateAlerts();
  html.p(PSTR("<ol>"));
  if (alertCount == 0) {
    html.p(PSTR("<li class=m>"));
    html.p(T(T_FC_NONE));
    html.p(PSTR("</li>"));
  }
  for (int i = 0; i < alertCount; i++) {
    html.p(PSTR("<li>"));
    html.p(alertEmoji(alerts[i].type));
    html.p(PSTR(" "));
    html.e(alerts[i].text);
    html.p(PSTR("</li>"));
  }
  html.p(PSTR("</ol><dl>"));
  for (int offset = 0; offset < 2; offset++) {
    String summary = daySummary(offset);
    if (summary == "") continue;
    html.p(PSTR("<div style=\"grid-column:span 3\"><dt>"));
    html.p(T(offset == 0 ? T_TODAY : T_TOMORROW));
    html.p(PSTR("</dt><dd>"));
    html.e(summary);
    html.p(PSTR("</dd></div>"));
  }
  html.p(PSTR("</dl></section>"));
}

// A switch row with a "Try" button that shows that alert on the display right away
// (without leaving the page, so unsaved switches are kept).
void alertRow(PGM_P name, PGM_P label, boolean checked, uint8_t type) {
  tryRow(name, label, checked, PSTR("/testalert?t="), type);
}

// Switch row with a "Try" button that POSTs tryPath + n in the background (see tryScript()).
void tryRow(PGM_P name, PGM_P label, boolean checked, PGM_P tryPath, int n) {
  html.p(PSTR("<div class=t><label for="));
  html.p(name);
  html.p(PSTR(">"));
  html.p(label);
  html.p(PSTR("</label><button type=button class=tb onclick=\"tryIt(this,'"));
  html.p(tryPath);
  html.n(n);
  html.p(PSTR("')\">"));
  html.p(T(T_FC_TRY));
  html.p(PSTR("</button><input type=checkbox id="));
  html.p(name);
  html.p(PSTR(" name="));
  html.p(name);
  html.p(checked ? PSTR(" checked></div>") : PSTR("></div>"));
}

void handleForecastConfigure() {
  pageStart(TF(T_NAV_FORECAST), PAGE_FORECAST, 0);
  if (server.hasArg("test")) {
    html.p(PSTR("<p class=ok>"));
    html.p(T(displayOn ? T_FC_TEST_SENT : T_FC_TEST_OFF));
    html.p(PSTR("</p>"));
  }
  html.p(PSTR("<form method=post action=\"/saveforecast\"><section class=c><h2>"));
  html.p(T(T_NAV_FORECAST));
  html.p(PSTR("</h2>"));
  // The other sections fade out while the main switch is off (they keep their values).
  html.p(PSTR("<label class=t><span>"));
  html.p(T(T_FC_ENABLE));
  html.p(PSTR("</span><input type=checkbox name=fcon onchange=\"document.getElementById('fx').style.opacity=this.checked?1:.45\""));
  html.p(FORECAST_ENABLED ? PSTR(" checked></label>") : PSTR("></label>"));
  html.p(PSTR("<p class=m>"));
  html.p(T(T_FC_NOTE));
  html.p(PSTR("</p></section><div id=fx"));
  html.p(FORECAST_ENABLED ? PSTR(">") : PSTR(" style=opacity:.45>"));

  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_FC_ALERTS));
  html.p(PSTR("</h2>"));
  alertRow(PSTR("fcrain"), T(T_FC_RAIN), ALERT_RAIN, AL_RAIN);
  alertRow(PSTR("fcstop"), T(T_FC_STOP), ALERT_RAIN_STOP, AL_STOP);
  alertRow(PSTR("fcstorm"), T(T_FC_STORM), ALERT_STORM, AL_STORM);
  alertRow(PSTR("fcwind"), T(T_FC_WIND), ALERT_WIND, AL_WIND);
  html.p(PSTR("<label><span>"));
  html.p(T(T_FC_WIND_FROM));
  html.p(PSTR("</span><select name=fcwindkmh>"));
  static const uint8_t GUSTS[] = {40, 50, 60, 70, 80, 90};
  for (uint8_t kmh : GUSTS) {
    option(String(kmh), windText(kmh), ALERT_WIND_KMH == kmh);
  }
  html.p(PSTR("</select></label>"));
  alertRow(PSTR("fcfrost"), T(T_FC_FROST), ALERT_FROST, AL_FROST);
  alertRow(PSTR("fcchange"), T(T_FC_CHANGE), ALERT_CHANGE, AL_CHANGE);
  html.p(PSTR("</section>"));

  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_FC_SUMMARIES));
  html.p(PSTR("</h2>"));
  checkboxRow(PSTR("fctoday"), T(T_FC_TODAY), SUMMARY_TODAY);
  checkboxRow(PSTR("fctomorrow"), T(T_FC_TOMORROW), SUMMARY_TOMORROW);
  html.p(PSTR("</section>"));

  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_FC_NOTICE));
  html.p(PSTR("</h2>"));
  checkboxRow(PSTR("fcbeep"), T(T_FC_BEEP), ALERT_BEEP);
  html.p(PSTR("<p class=m>"));
  html.p(T(T_FC_NOTICE_NOTE));
  html.p(PSTR("</p></section></div>"));
  saveButton();
  html.p(PSTR("<section class=c><div class=k>"));
  actionButton(PSTR("/testalert"), T(T_FC_TEST), PSTR("b"), nullptr);
  html.p(PSTR("</div></section>"));
  tryScript();
  pageEnd();
}

// "Try" buttons: POST in the background, then a check mark for a moment.
void tryScript() {
  html.p(PSTR("<script>function tryIt(b,u){var l=b.textContent;"
              "fetch(u,{method:'POST'}).then(function(r){"
              "if(r.status==409)alert('"));
  html.p(T(T_FC_TEST_OFF));  // no quotes in this text
  html.p(PSTR("');b.textContent=r.ok?'\u2713':'\u2715';"
              "setTimeout(function(){b.textContent=l},1500)})}</script>"));
}

//************************************************************
// Special dates (celebrations.ino)
//************************************************************

void handleDatesConfigure() {
  pageStart(TF(T_DATES_TITLE), PAGE_DATES, 0);
  html.p(PSTR("<form method=post action=\"/savedates\"><section class=c><h2>"));
  html.p(T(T_DATES_TITLE));
  html.p(PSTR("</h2>"));
  tryRow(PSTR("xmas"), T(T_DATE_XMAS), CELEBRATE_XMAS, PSTR("/testdate?d="), CEL_XMAS);
  tryRow(PSTR("newyear"), T(T_DATE_NEW_YEAR), CELEBRATE_NEW_YEAR, PSTR("/testdate?d="), CEL_NEW_YEAR);
  tryRow(PSTR("pi"), T(T_DATE_PI), CELEBRATE_PI, PSTR("/testdate?d="), CEL_PI);
  tryRow(PSTR("solstice"), T(T_DATE_SOLSTICE), CELEBRATE_SOLSTICE, PSTR("/testdate?d="), CEL_SOLSTICE);
  tryRow(PSTR("halloween"), T(T_DATE_HALLOWEEN), CELEBRATE_HALLOWEEN, PSTR("/testdate?d="), CEL_HALLOWEEN);
  tryRow(PSTR("birthdays"), T(T_DATE_BIRTHDAYS), CELEBRATE_BIRTHDAYS, PSTR("/testdate?d="), CEL_BIRTHDAY);
  html.p(PSTR("<p class=m>"));
  html.p(T(T_DATES_NOTE));
  html.p(PSTR("</p></section>"));

  // Birthdays: the saved ones and empty rows up to BIRTHDAY_MAX
  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_BIRTHDAYS));
  html.p(PSTR("</h2><div class=g style=\"grid-template-columns:5.5em 1fr\">"));
  for (int i = 0; i < BIRTHDAY_MAX; i++) {
    String n = String(i);
    html.p(PSTR("<label>"));
    if (i == 0) {
      html.p(PSTR("<span>"));
      html.p(T(T_BDAY_DATE));
      html.p(PSTR("</span>"));
    }
    html.p(PSTR("<input name=bd"));
    html.s(n);
    html.p(PSTR(" placeholder=\""));
    html.p(T(T_BDAY_DATE_HINT));  // "dd/mm": a hint that can't be taken for a saved date
    html.p(PSTR("\" maxlength=5 inputmode=numeric value=\""));
    if (i < birthdayCount) {
      html.s(zeroPad(birthdays[i].day) + "/" + zeroPad(birthdays[i].month));
    }
    html.p(PSTR("\"></label><label>"));
    if (i == 0) {
      html.p(PSTR("<span>"));
      html.p(T(T_BDAY_NAME));
      html.p(PSTR("</span>"));
    }
    html.p(PSTR("<input name=bn"));
    html.s(n);
    html.p(PSTR(" placeholder=\""));
    html.p(T(T_BDAY_NAME));
    html.p(PSTR("\" maxlength=20 value=\""));
    if (i < birthdayCount) {
      html.e(birthdays[i].name);
    }
    html.p(PSTR("\"></label>"));
  }
  html.p(PSTR("</div><p class=m>"));
  html.p(T(T_BDAY_NOTE));
  html.p(PSTR("</p></section>"));
  saveButton();
  tryScript();
  pageEnd();
}

void handleSaveDates() {
  CELEBRATE_XMAS = server.hasArg(F("xmas"));
  CELEBRATE_NEW_YEAR = server.hasArg(F("newyear"));
  CELEBRATE_PI = server.hasArg(F("pi"));
  CELEBRATE_SOLSTICE = server.hasArg(F("solstice"));
  CELEBRATE_HALLOWEEN = server.hasArg(F("halloween"));
  CELEBRATE_BIRTHDAYS = server.hasArg(F("birthdays"));
  birthdayCount = 0;
  for (int i = 0; i < BIRTHDAY_MAX; i++) {
    String date = argText("bd" + String(i));
    String name = argText("bn" + String(i));
    date.trim();
    name.trim();
    if (date != "") {
      addBirthday(date, name);  // (invalid dates are left out)
    }
  }
  writeCityIds();
  redirectTo(F("/configuredates?ok"));
}

// "Try": loop() plays it as soon as it can (204), or 409 when the display is off.
void handleTestDate() {
  if (displayOn) {
    pendingCelebration = constrain(server.arg("d").toInt(), 0, CEL_COUNT - 1);
  }
  server.send(displayOn ? 204 : 409, "text/plain", "");
}

void handleSaveForecast() {
  FORECAST_ENABLED = server.hasArg(F("fcon"));
  ALERT_RAIN = server.hasArg(F("fcrain"));
  ALERT_RAIN_STOP = server.hasArg(F("fcstop"));
  ALERT_STORM = server.hasArg(F("fcstorm"));
  ALERT_WIND = server.hasArg(F("fcwind"));
  if (server.hasArg(F("fcwindkmh"))) {
    ALERT_WIND_KMH = server.arg(F("fcwindkmh")).toInt();
  }
  ALERT_FROST = server.hasArg(F("fcfrost"));
  ALERT_CHANGE = server.hasArg(F("fcchange"));
  SUMMARY_TODAY = server.hasArg(F("fctoday"));
  SUMMARY_TOMORROW = server.hasArg(F("fctomorrow"));
  ALERT_BEEP = server.hasArg(F("fcbeep"));
  writeCityIds();  // also sanitizes the numbers
  if (FORECAST_ENABLED && forecastClient.lastUpdate() == 0) {
    forecastClient.update();
  }
  redirectTo(F("/configureforecast?ok"));
}

// "Try an alert": the beep, flash, animation and text of a new rain alert, right now.
// "Try the alerts" (form, back to the page) or one "Try" button (?t=type, from JavaScript:
// 204 when shown, 409 when the display is off).
void handleTestAlert() {
  boolean one = server.hasArg("t");
  if (displayOn) {
    showTestAlert(one ? constrain(server.arg("t").toInt(), 0, AL_COUNT - 1) : -1);
  }
  if (one) {
    server.send(displayOn ? 204 : 409, "text/plain", "");
  } else {
    redirectTo(F("/configureforecast?test"));
  }
}

//************************************************************
// Football (football.ino, FootballClient)
//************************************************************

// Home page card: the team and what football.ino has to say about it (one line each).
void footballCard() {
  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_NAV_FOOTBALL));
  if (FOOTBALL_TEAM_ID != 0 && FOOTBALL_TEAM_NAME != "") {
    html.p(PSTR(" · "));
    html.e(FOOTBALL_TEAM_NAME);
  }
  html.p(PSTR("</h2>"));
  if (FOOTBALL_TEAM_ID == 0) {
    html.p(PSTR("<p>"));
    html.p(T(T_FB_NO_TEAM));
    html.p(PSTR("<a href=\"/configurefootball\">"));
    html.p(T(T_NAV_FOOTBALL));
    html.p(PSTR("</a>.</p></section>"));
    return;
  }
  String summary = footballWebSummary();
  if (summary.length() > 0) {
    html.p(PSTR("<ol>"));
    int start = 0;
    while (start < (int)summary.length()) {
      int end = summary.indexOf('\n', start);
      if (end < 0) {
        end = summary.length();
      }
      if (end > start) {
        html.p(PSTR("<li>"));
        html.e(summary.substring(start, end));
        html.p(PSTR("</li>"));
      }
      start = end + 1;
    }
    html.p(PSTR("</ol>"));
  }
  html.p(PSTR("</section>"));
}

// Next "slug|name" line of FB_LEAGUES (the leagues of the team picker).
bool nextFootballLeague(size_t& pos, char* slug, size_t slugSize, char* name, size_t nameSize) {
  char* fields[2] = {slug, name};
  const size_t sizes[2] = {slugSize, nameSize};
  return nextRecord(FB_LEAGUES, pos, fields, sizes, 2);
}

// Only the leagues of the list are accepted (the slug also ends up in an ESPN URL).
bool footballLeagueKnown(const String& league) {
  char slug[FB_LEAGUE_MAX], name[2];
  size_t pos = 0;
  while (nextFootballLeague(pos, slug, sizeof(slug), name, sizeof(name))) {
    if (league == slug) {
      return true;
    }
  }
  return false;
}

// listTeams() hands the teams over one by one while it reads ESPN's answer: each one goes
// straight to the browser as an <option>, so the list never sits in RAM.
struct TeamOptions {
  uint32_t selected;   // FOOTBALL_TEAM_ID
  bool found;          // the selected team was in the list
};

void writeTeamOption(uint32_t id, const char* name, void* context) {
  TeamOptions* options = (TeamOptions*)context;
  boolean selected = id == options->selected;
  if (selected) {
    options->found = true;
  }
  option(String(id), name, selected);
}

// GET /configurefootball[?league=slug]: the league <select> reloads the page with the teams
// of the league chosen (other unsaved changes are lost: choosing the team comes first).
void handleFootballConfigure() {
  String league = argText(F("league"));
  if (!footballLeagueKnown(league)) {
    league = FOOTBALL_LEAGUE;
  }
  pageStart(TF(T_NAV_FOOTBALL), PAGE_FOOTBALL, 0);
  html.p(PSTR("<form id=ff method=post action=\"/savefootball\"><section class=c><h2>"));
  html.p(T(T_NAV_FOOTBALL));
  html.p(PSTR("</h2>"));
  // The other sections fade out while the main switch is off (they keep their values).
  html.p(PSTR("<label class=t><span>"));
  html.p(T(T_FB_ENABLE));
  html.p(PSTR("</span><input type=checkbox name=fbon onchange=\"document.getElementById('fx').style.opacity=this.checked?1:.45\""));
  html.p(FOOTBALL_ENABLED ? PSTR(" checked></label>") : PSTR("></label>"));
  html.p(PSTR("<p class=m>"));
  html.p(T(T_FB_NOTE));
  html.p(PSTR("</p></section><div id=fx"));
  html.p(FOOTBALL_ENABLED ? PSTR(">") : PSTR(" style=opacity:.45>"));

  // Team: the league, then the teams of that league, from ESPN
  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_FB_TEAM));
  html.p(PSTR("</h2><label><span>"));
  html.p(T(T_FB_LEAGUE));
  html.p(PSTR("</span><select name=league onchange=\"location='/configurefootball?league='+this.value\">"));
  {
    char slug[FB_LEAGUE_MAX], name[FB_LEAGUE_NAME_MAX];
    size_t pos = 0;
    while (nextFootballLeague(pos, slug, sizeof(slug), name, sizeof(name))) {
      option(slug, name, league == slug);
    }
  }
  html.p(PSTR("</select></label><label><span>"));
  html.p(T(T_FB_TEAM));
  html.p(PSTR("</span><select name=team>"));
  option("", TF(T_FB_PICK), FOOTBALL_TEAM_ID == 0);
  TeamOptions options = {FOOTBALL_TEAM_ID, false};
  bool listed = footballClient.listTeams(league, writeTeamOption, &options);
  // The saved team stays choosable when ESPN did not answer (or no longer lists it in its
  // league), so saving the page never drops it by accident.
  if (FOOTBALL_TEAM_ID != 0 && !options.found && (!listed || league == FOOTBALL_LEAGUE)) {
    option(String(FOOTBALL_TEAM_ID), FOOTBALL_TEAM_NAME != "" ? FOOTBALL_TEAM_NAME : String(FOOTBALL_TEAM_ID), true);
  }
  html.p(PSTR("</select></label>"));
  if (!listed) {
    html.p(PSTR("<p class=d>"));
    html.p(T(T_FB_TEAMS_FAILED));
    html.e(footballClient.getError());
    html.p(PSTR("</p>"));
  }
  // The name of the team is saved with its id: the script below copies the text of the
  // chosen <option> here when the form is sent.
  html.p(PSTR("<input type=hidden name=teamname value=\""));
  html.e(FOOTBALL_TEAM_NAME);
  html.p(PSTR("\"><p class=m>"));
  html.p(T(T_FB_TEAM_NOTE));
  html.p(PSTR("</p></section>"));

  // Match events, each with a "Try" button (requestFootballTry: 0 kick-off, 1 half time,
  // 2 goal, 3 final won, 4 next match)
  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_FB_EVENTS));
  html.p(PSTR("</h2>"));
  tryRow(PSTR("fbkick"), T(T_FB_KICKOFF), FOOTBALL_KICKOFF, PSTR("/testfootball?n="), 0);
  tryRow(PSTR("fbhalf"), T(T_FB_HALFTIME), FOOTBALL_HALFTIME, PSTR("/testfootball?n="), 1);
  tryRow(PSTR("fbfinal"), T(T_FB_FINAL), FOOTBALL_FINAL, PSTR("/testfootball?n="), 3);
  tryRow(PSTR("fbgoals"), T(T_FB_GOALS), FOOTBALL_GOALS, PSTR("/testfootball?n="), 2);
  checkboxRow(PSTR("fbbeep"), T(T_FB_BEEP), FOOTBALL_BEEP);
  html.p(PSTR("</section>"));

  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_FB_SCROLL));
  html.p(PSTR("</h2>"));
  tryRow(PSTR("fbnext"), T(T_FB_NEXT), FOOTBALL_NEXT, PSTR("/testfootball?n="), 4);
  checkboxRow(PSTR("fbresult"), T(T_FB_RESULT), FOOTBALL_RESULT);
  html.p(PSTR("</section></div>"));
  saveButton();
  html.p(PSTR("<script>document.getElementById('ff').onsubmit=function(){"
              "var s=this.team;this.teamname.value=s.value?s.options[s.selectedIndex].text:''}</script>"));
  tryScript();
  pageEnd();
}

// Keeps at most maxBytes of a UTF-8 text, cut before a character (never inside one).
void cutUtf8(String& text, unsigned int maxBytes) {
  if (text.length() <= maxBytes) {
    return;
  }
  unsigned int end = maxBytes;
  while (end > 0 && ((uint8_t)text.charAt(end) & 0xC0) == 0x80) {
    end--;
  }
  text.remove(end);
}

void handleSaveFootball() {
  FOOTBALL_ENABLED = server.hasArg(F("fbon"));
  String league = argText(F("league"));
  if (footballLeagueKnown(league)) {
    FOOTBALL_LEAGUE = league;  // anything else keeps the saved one
  }
  String team = argText(F("team"));
  team.trim();
  bool digits = team.length() <= 9;  // ESPN ids are short; 9 digits always fit in 32 bits
  for (unsigned int i = 0; i < team.length(); i++) {
    if (!isDigit(team.charAt(i))) {
      digits = false;
    }
  }
  if (digits) {  // (anything else keeps the saved team)
    uint32_t id = strtoul(team.c_str(), nullptr, 10);  // "" -> 0: no team
    String name = argText(F("teamname"));
    name.trim();
    cutUtf8(name, 48);
    if (id == 0) {
      name = "";
    } else if (name == "" && id == FOOTBALL_TEAM_ID) {
      name = FOOTBALL_TEAM_NAME;  // (sent without JavaScript: same team, same name)
    }
    FOOTBALL_TEAM_ID = id;
    FOOTBALL_TEAM_NAME = name;
  }
  FOOTBALL_KICKOFF = server.hasArg(F("fbkick"));
  FOOTBALL_HALFTIME = server.hasArg(F("fbhalf"));
  FOOTBALL_FINAL = server.hasArg(F("fbfinal"));
  FOOTBALL_GOALS = server.hasArg(F("fbgoals"));
  FOOTBALL_NEXT = server.hasArg(F("fbnext"));
  FOOTBALL_RESULT = server.hasArg(F("fbresult"));
  FOOTBALL_BEEP = server.hasArg(F("fbbeep"));
  writeCityIds();
  footballSettingsChanged();
  redirectTo(F("/configurefootball?ok"));
}

// "Try" buttons (?n= 0 kick-off, 1 half time, 2 goal, 3 final won, 4 next match): loop()
// plays it as soon as it can (204), or 409 when the display is off.
void handleTestFootball() {
  String which = server.arg("n");
  if (which.length() != 1 || which.charAt(0) < '0' || which.charAt(0) > '4') {
    server.send(400, "text/plain", "");
    return;
  }
  if (displayOn) {
    requestFootballTry(which.charAt(0) - '0');
  }
  server.send(displayOn ? 204 : 409, "text/plain", "");
}

//************************************************************
// Formula 1 (f1.ino, F1Client)
//************************************************************

// Home page card: the weekend followed, one line per session (f1WebSummary()).
void f1Card() {
  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_NAV_F1));
  String title = f1WebTitle();
  if (title.length()) {
    html.p(PSTR(" · "));
    html.e(title);
  }
  html.p(PSTR("</h2>"));
  String summary = f1WebSummary();
  if (summary.length() > 0) {
    html.p(PSTR("<ol>"));
    int start = 0;
    while (start < (int)summary.length()) {
      int end = summary.indexOf('\n', start);
      if (end < 0) {
        end = summary.length();
      }
      if (end > start) {
        html.p(PSTR("<li>"));
        html.e(summary.substring(start, end));
        html.p(PSTR("</li>"));
      }
      start = end + 1;
    }
    html.p(PSTR("</ol>"));
  }
  html.p(PSTR("</section>"));
}

// listDrivers() hands the drivers over one by one while it reads ESPN's answer: they are
// kept here (~0.8 KB, only while the page is written) to be listed by surname.
#define F1_LIST_MAX 30
struct F1DriverList {
  uint8_t count;
  struct {
    uint32_t id;
    char name[32];
  } item[F1_LIST_MAX];
};

void addF1Driver(uint32_t id, const char* name, void* context) {
  F1DriverList* list = (F1DriverList*)context;
  if (list->count < F1_LIST_MAX) {
    list->item[list->count].id = id;
    strlcpy(list->item[list->count].name, name, sizeof(list->item[0].name));
    list->count++;
  }
}

// "Franco Colapinto" -> "Colapinto" (to sort the list)
const char* f1Surname(const char* name) {
  const char* space = strrchr(name, ' ');
  return space ? space + 1 : name;
}

void handleF1Configure() {
  pageStart(TF(T_NAV_F1), PAGE_F1, 0);
  html.p(PSTR("<form id=ff method=post action=\"/savef1\"><section class=c><h2>"));
  html.p(T(T_NAV_F1));
  html.p(PSTR("</h2>"));
  // The other sections fade out while the main switch is off (they keep their values).
  html.p(PSTR("<label class=t><span>"));
  html.p(T(T_F1_ENABLE));
  html.p(PSTR("</span><input type=checkbox name=f1on onchange=\"document.getElementById('fx').style.opacity=this.checked?1:.45\""));
  html.p(F1_ENABLED ? PSTR(" checked></label>") : PSTR("></label>"));
  html.p(PSTR("<p class=m>"));
  html.p(T(T_F1_NOTE));
  html.p(PSTR("</p></section><div id=fx"));
  html.p(F1_ENABLED ? PSTR(">") : PSTR(" style=opacity:.45>"));

  // Driver: the drivers of the race of the weekend followed (or of ESPN's current one)
  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_F1_DRIVER));
  html.p(PSTR("</h2><label><span>"));
  html.p(T(T_F1_DRIVER));
  html.p(PSTR("</span><select name=driver>"));
  option("", TF(T_F1_NO_DRIVER), F1_DRIVER_ID == 0);
  F1DriverList* list = new (std::nothrow) F1DriverList();
  bool listed = false;
  bool found = false;
  if (list) {
    list->count = 0;
    listed = f1Client.listDrivers(f1Wk.id, addF1Driver, list);
    // by surname (insertion sort: ~22 drivers)
    for (int i = 1; i < list->count; i++) {
      for (int j = i; j > 0 && strcmp(f1Surname(list->item[j].name), f1Surname(list->item[j - 1].name)) < 0; j--) {
        auto t = list->item[j];
        list->item[j] = list->item[j - 1];
        list->item[j - 1] = t;
      }
    }
    for (int i = 0; i < list->count; i++) {
      boolean selected = list->item[i].id == F1_DRIVER_ID;
      found = found || selected;
      option(String(list->item[i].id), list->item[i].name, selected);
    }
    delete list;
  }
  // The saved driver stays choosable when ESPN did not answer (or no longer lists it), so
  // saving the page never drops it by accident.
  if (F1_DRIVER_ID != 0 && !found) {
    option(String(F1_DRIVER_ID), F1_DRIVER_NAME != "" ? F1_DRIVER_NAME : String(F1_DRIVER_ID), true);
  }
  html.p(PSTR("</select></label>"));
  if (!listed) {
    html.p(PSTR("<p class=d>"));
    html.p(T(T_F1_DRIVERS_FAILED));
    html.e(list ? f1Client.getError() : String(F("memory")));
    html.p(PSTR("</p>"));
  }
  // The name of the driver is saved with its id: the script below copies the text of the
  // chosen <option> here when the form is sent.
  html.p(PSTR("<input type=hidden name=drivername value=\""));
  html.e(F1_DRIVER_NAME);
  html.p(PSTR("\"><p class=m>"));
  html.p(T(T_F1_DRIVER_NOTE));
  html.p(PSTR("</p></section>"));

  // Events, each with a "Try" button (requestF1Try: 0 race start, 1 pole, 2 winner, 3 next)
  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_F1_EVENTS));
  html.p(PSTR("</h2>"));
  tryRow(PSTR("f1start"), T(T_F1_START), F1_START, PSTR("/testf1?n="), 0);
  tryRow(PSTR("f1pole"), T(T_F1_POLE), F1_POLE, PSTR("/testf1?n="), 1);
  tryRow(PSTR("f1win"), T(T_F1_WINNER), F1_WINNER, PSTR("/testf1?n="), 2);
  checkboxRow(PSTR("f1sprint"), T(T_F1_SPRINT), F1_FOLLOW_SPRINT);
  checkboxRow(PSTR("f1beep"), T(T_F1_BEEP), F1_BEEP);
  html.p(PSTR("</section>"));

  html.p(PSTR("<section class=c><h2>"));
  html.p(T(T_F1_SCROLL));
  html.p(PSTR("</h2>"));
  tryRow(PSTR("f1next"), T(T_F1_NEXT), F1_NEXT, PSTR("/testf1?n="), 3);
  checkboxRow(PSTR("f1count"), T(T_F1_COUNTDOWN), F1_COUNTDOWN);
  checkboxRow(PSTR("f1result"), T(T_F1_RESULT), F1_RESULT);
  html.p(PSTR("</section></div>"));
  saveButton();
  html.p(PSTR("<script>document.getElementById('ff').onsubmit=function(){"
              "var s=this.driver;this.drivername.value=s.value?s.options[s.selectedIndex].text:''}</script>"));
  tryScript();
  pageEnd();
}

void handleSaveF1() {
  F1_ENABLED = server.hasArg(F("f1on"));
  String driver = argText(F("driver"));
  driver.trim();
  bool digits = driver.length() <= 9;  // ESPN ids are short; 9 digits always fit in 32 bits
  for (unsigned int i = 0; i < driver.length(); i++) {
    if (!isDigit(driver.charAt(i))) {
      digits = false;
    }
  }
  if (digits) {  // (anything else keeps the saved driver)
    uint32_t id = strtoul(driver.c_str(), nullptr, 10);  // "" -> 0: no driver
    String name = argText(F("drivername"));
    name.trim();
    cutUtf8(name, 40);
    if (id == 0) {
      name = "";
    } else if (name == "" && id == F1_DRIVER_ID) {
      name = F1_DRIVER_NAME;  // (sent without JavaScript: same driver, same name)
    }
    F1_DRIVER_ID = id;
    F1_DRIVER_NAME = name;
  }
  F1_START = server.hasArg(F("f1start"));
  F1_POLE = server.hasArg(F("f1pole"));
  F1_WINNER = server.hasArg(F("f1win"));
  F1_FOLLOW_SPRINT = server.hasArg(F("f1sprint"));
  F1_BEEP = server.hasArg(F("f1beep"));
  F1_NEXT = server.hasArg(F("f1next"));
  F1_COUNTDOWN = server.hasArg(F("f1count"));
  F1_RESULT = server.hasArg(F("f1result"));
  writeCityIds();
  f1SettingsChanged();
  redirectTo(F("/configuref1?ok"));
}

// "Try" buttons (?n= 0 race start, 1 pole, 2 winner, 3 next session): loop() plays it as soon
// as it can (204), or 409 when the display is off.
void handleTestF1() {
  String which = server.arg("n");
  if (which.length() != 1 || which.charAt(0) < '0' || which.charAt(0) > '3') {
    server.send(400, "text/plain", "");
    return;
  }
  if (displayOn) {
    requestF1Try(which.charAt(0) - '0');
  }
  server.send(displayOn ? 204 : 409, "text/plain", "");
}

//************************************************************
// Firmware update
//************************************************************

String updateError = "";  // "" while the upload goes well

void handleUpdatePage() {
  pageStart(TF(T_FW_TITLE), PAGE_NONE, 0);
  html.p(PSTR("<section class=c><h1>"));
  html.p(T(T_FW_TITLE));
  html.p(PSTR("</h1><dl><div><dt>"));
  html.p(T(T_FW_INSTALLED));
  html.p(PSTR("</dt><dd>"));
  html.s(String(VERSION));
  html.p(PSTR("</dd></div><div><dt>"));
  html.p(T(T_FW_SPACE));
  html.p(PSTR("</dt><dd>"));
  html.n(ESP.getFreeSketchSpace() / 1024);
  html.p(PSTR(" KB</dd></div></dl><p class=m>"));
  html.p(T(T_FW_HELP));
  html.p(PSTR("</p><form id=fw method=post action=\"/update\" enctype=\"multipart/form-data\"><label><span>"));
  html.p(T(T_FW_FILE));
  html.p(PSTR("</span><input type=file name=firmware accept=\".bin,.bin.gz\" required></label>"
              "<progress id=pg max=100 value=0 hidden></progress><p class=m id=st hidden>"));
  html.p(T(T_FW_UPLOADING));
  html.p(PSTR("</p><div class=sv><button class=\"b p\">"));
  html.p(T(T_FW_BUTTON));
  html.p(PSTR("</button></div></form></section>"
  // Upload with a progress bar; without JavaScript the form is sent as usual.
              "<script>document.getElementById('fw').onsubmit=function(e){"
              "var f=this,x=new XMLHttpRequest(),p=document.getElementById('pg');"
              "if(!f.firmware.files.length)return true;e.preventDefault();"
              "f.querySelector('button').disabled=true;p.hidden=document.getElementById('st').hidden=false;"
              "x.upload.onprogress=function(v){if(v.lengthComputable)p.value=v.loaded*100/v.total};"
              "x.onload=function(){document.open();document.write(x.responseText);document.close()};"
              "x.onerror=function(){f.onsubmit=null;f.submit()};"
              "x.open('POST','/update');x.send(new FormData(f))}</script>"));
  pageEnd();
}

static void setUpdateError() {
  StreamString text;
  Update.printError(text);
  updateError = text;
  updateError.trim();
  if (updateError == "") {
    updateError = F("error");
  }
}

// Receives the file in pieces and writes it to the free half of the flash.
void handleUpdateUpload() {
  HTTPUpload& upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    updateError = "";
    Serial.println(String(F("Actualizando firmware: ")) + upload.filename);
    if (upload.filename == "") {
      updateError = TF(T_FW_NO_FILE);
      return;
    }
    uint32_t maxSketchSpace = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
    if (!Update.begin(maxSketchSpace, U_FLASH)) {
      setUpdateError();
    }
  } else if (upload.status == UPLOAD_FILE_WRITE && updateError == "") {
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      setUpdateError();
    }
  } else if (upload.status == UPLOAD_FILE_END && updateError == "") {
    if (!Update.end(true)) {  // true: the size is what was received
      setUpdateError();
    }
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    Update.end();
    updateError = F("aborted");
  }
  esp_yield();
}

// Called once the upload is over: shows the result and restarts on success.
void handleUpdateDone() {
  if (updateError == "" && !Update.isFinished()) {
    updateError = TF(T_FW_NO_FILE);
  }
  if (updateError != "") {
    messagePage(TF(T_ERROR), String(TF(T_FW_FAILED)) + updateError, 0);
    return;
  }
  messagePage(TF(T_FW_DONE), TF(T_FW_DONE_TEXT), 25);
  delay(500);
  ESP.restart();
}

//************************************************************
// OctoPrint
//************************************************************

void handleOctoprintConfigure() {
  pageStart(F("OctoPrint"), PAGE_OCTOPRINT, 0);
  html.p(PSTR("<form method=post action=\"/saveoctoprint\"><section class=c><h2>OctoPrint</h2>"));
  checkboxRow(PSTR("displayoctoprint"), T(T_OP_SHOW), OCTOPRINT_ENABLED);
  checkboxRow(PSTR("octoprintprogress"), T(T_OP_PROGRESS), OCTOPRINT_PROGRESS);
  textField(PSTR("octoPrintApiKey"), PSTR("API key"), OctoPrintApiKey, 60, PSTR("autocomplete=off spellcheck=false"));
  html.p(PSTR("<div class=g>"));
  textField(PSTR("octoPrintAddress"), T(T_OP_ADDRESS), OctoPrintServer, 60, nullptr);
  html.p(PSTR("<label><span>"));
  html.p(T(T_PORT));
  html.p(PSTR("</span><input type=number name=octoPrintPort min=1 max=65535 value="));
  html.n(OctoPrintPort);
  html.p(PSTR("></label></div><p class=m>"));
  html.p(T(T_OP_AUTH_NOTE));
  html.p(PSTR("</p><div class=g>"));
  textField(PSTR("octoUser"), T(T_USER), OctoAuthUser, 30, PSTR("autocomplete=off"));
  // The saved password is never sent to the browser: an empty field keeps it.
  html.p(PSTR("<label><span>"));
  html.p(T(T_PASSWORD));
  html.p(PSTR("</span><input type=password name=octoPass placeholder=\""));
  html.p(OctoAuthPass != "" ? T(T_UNCHANGED) : PSTR(""));
  html.p(PSTR("\" autocomplete=new-password></label></div></section>"));
  saveButton();
  pageEnd();
}

void handleSaveOctoprint() {
  OCTOPRINT_ENABLED = server.hasArg("displayoctoprint");
  OCTOPRINT_PROGRESS = server.hasArg("octoprintprogress");
  OctoPrintApiKey = argText("octoPrintApiKey");
  OctoPrintServer = argText("octoPrintAddress");
  OctoPrintPort = argText("octoPrintPort").toInt();
  OctoAuthUser = argText("octoUser");
  String password = argText("octoPass");
  if (password != "") {
    OctoAuthPass = password;  // empty means "keep the saved one"
  }
  if (OctoAuthUser == "") {
    OctoAuthPass = "";  // no user, no basic auth
  }
  invalidateClock();
  writeCityIds();
  if (OCTOPRINT_ENABLED) {
    printerClient.getPrinterJobResults();
  }
  redirectTo("/configureoctoprint?ok");
}

//************************************************************
// Wide clock (8 or more modules)
//************************************************************

void handleWideClockConfigure() {
  if (numberOfHorizontalDisplays < 8) {
    messagePage(TF(T_NAV_WIDE), TF(T_WIDE_ONLY), 0);
    return;
  }
  pageStart(TF(T_NAV_WIDE), PAGE_WIDE, 0);
  html.p(PSTR("<form method=post action=\"/savewideclock\"><section class=c><h2>"));
  html.p(T(T_NAV_WIDE));
  html.p(PSTR("</h2><label><span>"));
  html.p(T(T_FORMAT));
  html.p(PSTR("</span><select name=wideclockformat>"));
  option("1", TF(T_WIDE_TEMP), Wide_Clock_Style == "1");
  option("2", "HH:MM:SS", Wide_Clock_Style == "2");
  option("3", "HH:MM", Wide_Clock_Style == "3");
  html.p(PSTR("</select></label></section>"));
  saveButton();
  pageEnd();
}

void handleSaveWideClock() {
  if (numberOfHorizontalDisplays >= 8) {
    Wide_Clock_Style = argText("wideclockformat");
    writeCityIds();
    invalidateClock();
  }
  redirectTo("/configurewideclock?ok");
}

//************************************************************
// Actions
//************************************************************

void handlePull() {
  getWeatherData(); // this will force a data pull for new weather
  redirectHome();
}

void handleDisplay() {
  enableDisplay(!displayOn);
  if (displayOn) {
    messagePage(TF(T_DISPLAY_ON_TITLE), TF(T_DISPLAY_ON_TEXT), 0);
  } else {
    messagePage(TF(T_DISPLAY_OFF_TITLE), TF(T_DISPLAY_OFF_TEXT), 0);
  }
}

// Restarts the clock without touching any setting. The page goes back home once the
// clock is up again (start-up melody, WiFi and NTP take about 20 seconds).
void handleRestart() {
  messagePage(TF(T_RESTARTING), TF(T_RESTARTING_TEXT), 25);
  delay(500);
  ESP.restart();
}

void handleSystemReset() {
  Serial.println(F("Reiniciando configuracion del sistema"));
  if (LittleFS.remove(CONFIG)) {
    messagePage(TF(T_RESET_DONE), TF(T_RESET_DONE_TEXT), 25);
    delay(500);
    ESP.restart();
  } else {
    messagePage(TF(T_ERROR), TF(T_RESET_FAIL), 0);
  }
}

void handleForgetWifi() {
  String hotspot = String(HOSTNAME) + String(ESP.getChipId(), HEX);
  String text = TF(T_WIFI_FORGOTTEN_TEXT);
  text.replace("{}", hotspot);
  messagePage(TF(T_WIFI_FORGOTTEN), text, 0);
  delay(500);
  WiFiManager wifiManager;
  wifiManager.resetSettings();
  ESP.restart();
}

//************************************************************
// Status API
//************************************************************

// State of the clock as JSON, for debugging (and for Home Assistant or scripts).
// It never includes API keys or passwords.
void handleApiStatus() {
  JsonDocument doc;
  doc["version"] = VERSION;
  doc["uptime_s"] = (uint32_t)(micros64() / 1000000ULL);
  doc["reset_reason"] = ESP.getResetReason();
  doc["reset_info"] = ESP.getResetInfo();
  doc["last_crash"] = lastCrash;
  doc["language"] = FPSTR(T(T_HTML_LANG));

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
  display["on"] = displayOn;  // what the clock sends to the LEDs (the chips can't be read back)
  display[F("night_mode_now")] = scheduledDisplayState == 0;
  display[F("matrix_refreshes")] = matrixRefreshes;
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
  news["name"] = newsLabel;
  news["url"] = newsClient.config().url;
  news["hours"] = NEWS_HOURS;
  news["count"] = newsClient.count();
  {
    const NewsClient::Stats& st = newsClient.stats();
    JsonObject fetch = news["last_fetch"].to<JsonObject>();
    fetch["http_code"] = st.httpCode;
    fetch["error"] = st.error;
    fetch["stop"] = st.stop;
    fetch["bytes"] = st.bytes;
    fetch["items_seen"] = st.itemsSeen;
    fetch["items_in_window"] = st.itemsInWindow;
    fetch["widened"] = st.widened;
    fetch["connect_ms"] = st.connectMs;
    fetch["total_ms"] = st.totalMs;
    fetch["tls_resumed"] = st.resumed;
    fetch["heap_before"] = st.heapBefore;
    fetch["block_before"] = st.blockBefore;
    fetch["heap_min"] = st.heapMin;
    fetch["failed_allocs"] = st.oom;
  }
  JsonArray headlines = news["headlines"].to<JsonArray>();
  for (int i = 0; i < newsClient.count(); i++) {
    JsonObject it = headlines.add<JsonObject>();
    it["title"] = newsClient.getTitle(i);
    it["age_min"] = newsClient.getPublished(i) ? (long)(time(nullptr) - newsClient.getPublished(i)) / 60 : -1;
  }

  JsonObject forecast = doc["forecast"].to<JsonObject>();
  forecast["enabled"] = FORECAST_ENABLED;
  forecast["error"] = forecastClient.getError();
  forecast[F("last_update_s_ago")] = forecastClient.lastUpdate() ? (long)(time(nullptr) - forecastClient.lastUpdate()) : -1;
  evaluateAlerts();
  JsonArray alertList = forecast["alerts"].to<JsonArray>();
  for (int i = 0; i < alertCount; i++) {
    alertList.add(alerts[i].text);
  }
  forecast["today"] = daySummary(0);
  forecast["tomorrow"] = daySummary(1);
  JsonArray rain = forecast[F("rain_15min")].to<JsonArray>();
  for (int i = 0; i < forecastClient.slotCount(); i++) {
    JsonObject slot = rain.add<JsonObject>();
    slot["end"] = forecastClient.slotTime(i);
    slot["mm"] = forecastClient.slotRain(i);
  }

  JsonObject fb = doc["football"].to<JsonObject>();
  footballStatusJson(fb);

  JsonObject f1 = doc["f1"].to<JsonObject>();
  f1StatusJson(f1);

  JsonObject octoprint = doc["octoprint"].to<JsonObject>();
  octoprint["enabled"] = OCTOPRINT_ENABLED;
  octoprint["state"] = printerClient.getState();
  octoprint["printing"] = printerClient.isPrinting();
  octoprint["progress_pct"] = printerClient.getProgressCompletion();
  octoprint["error"] = printerClient.getError();

  String json;
  serializeJson(doc, json);
  server.sendHeader(F("Cache-Control"), F("no-cache, no-store"));
  server.send(200, "application/json", json);
}

//************************************************************
// Helpers
//************************************************************

// Web form value without CR/LF, so a value can never add lines to conf.txt.
String argText(const String& name) {
  String value = server.arg(name);
  value.replace("\r", "");
  value.replace("\n", "");
  return value;
}
