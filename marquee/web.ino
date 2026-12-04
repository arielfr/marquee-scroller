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
#include "NewsSources.h"

#define REPO_URL "https://github.com/arielfr/marquee-scroller"

HtmlWriter html(server);

// Which tab is highlighted in the top bar
const uint8_t PAGE_HOME = 0, PAGE_SETTINGS = 1, PAGE_NEWS = 2, PAGE_OCTOPRINT = 3, PAGE_WIDE = 4, PAGE_NONE = 5;

void registerWebRoutes() {
  server.on("/", HTTP_GET, handleHomePage);
  server.on("/s.css", HTTP_GET, handleStyle);
  server.on("/configure", HTTP_GET, handleConfigure);
  server.on("/configurenews", HTTP_GET, handleNewsConfigure);
  server.on("/configureoctoprint", HTTP_GET, handleOctoprintConfigure);
  server.on("/configurewideclock", HTTP_GET, handleWideClockConfigure);
  server.on("/api/status", HTTP_GET, handleApiStatus);

  // Forms
  server.on("/locations", HTTP_POST, handleLocations);
  server.on("/savenews", HTTP_POST, handleSaveNews);
  server.on("/saveoctoprint", HTTP_POST, handleSaveOctoprint);
  server.on("/savewideclock", HTTP_POST, handleSaveWideClock);

  // Actions
  server.on("/pull", HTTP_POST, handlePull);
  server.on("/display", HTTP_POST, handleDisplay);
  server.on("/restart", HTTP_POST, handleRestart);
  server.on("/systemreset", HTTP_POST, handleSystemReset);
  server.on("/forgetwifi", HTTP_POST, handleForgetWifi);

  // Anything else (including a GET to a form or action URL) goes back home
  server.onNotFound(redirectHome);
  serverUpdater.setup(&server, "/update");  // open: no credentials
}

//************************************************************
// Common parts
//************************************************************

void handleStyle() {
  server.sendHeader(F("Cache-Control"), F("public, max-age=31536000, immutable"));
  server.send_P(200, "text/css", WEB_CSS);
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
  html.p(PSTR("<!DOCTYPE html><html lang=es><head><meta charset=utf-8>"
              "<meta name=viewport content=\"width=device-width,initial-scale=1\">"
              "<link rel=icon href=\"data:,\"><link rel=stylesheet href=\"/s.css?v="));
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
  html.p(PSTR(" · Marquee</title></head><body><header><div class=w><b>Marquee</b>"
              // ☀️/🌙 button: switches between light and dark and remembers it in this browser
              "<button class=tg type=button aria-label=\"Cambiar tema claro u oscuro\" onclick=\"var d=document.documentElement,"
              "c=d.dataset.t||(matchMedia('(prefers-color-scheme:dark)').matches?'d':'l'),n=c=='d'?'l':'d';"
              "d.dataset.t=n;try{localStorage.t=n}catch(e){}\"></button><nav>"));
  navLink(PSTR("/"), PSTR("Inicio"), current == PAGE_HOME);
  navLink(PSTR("/configure"), PSTR("Ajustes"), current == PAGE_SETTINGS);
  navLink(PSTR("/configurenews"), PSTR("Noticias"), current == PAGE_NEWS);
  navLink(PSTR("/configureoctoprint"), PSTR("OctoPrint"), current == PAGE_OCTOPRINT);
  if (numberOfHorizontalDisplays >= 8) {
    navLink(PSTR("/configurewideclock"), PSTR("Reloj ancho"), current == PAGE_WIDE);
  }
  html.p(PSTR("</nav></div></header><main class=w>"));
  if (server.hasArg("ok")) {
    html.p(PSTR("<p class=ok>Guardado</p>"));
  }
}

void navLink(PGM_P href, PGM_P label, boolean active) {
  html.p(PSTR("<a href=\""));
  html.p(href);
  html.p(active ? PSTR("\" aria-current=page>") : PSTR("\">"));
  html.p(label);
  html.p(PSTR("</a>"));
}

// Closes <main> and adds the footer (version, next refresh, WiFi, memory, about).
void pageEnd() {
  html.p(PSTR("</main><footer>v" VERSION " · próxima actualización en "));
  html.s(getTimeTillUpdate());
  html.p(PSTR(" · WiFi "));
  html.n(getWifiQuality());
  html.p(PSTR("% · RAM libre "));
  html.s(String(ESP.getFreeHeap() / 1024.0, 1));
  html.p(PSTR(" KB (bloque "));
  html.s(String(ESP.getMaxFreeBlockSize() / 1024.0, 1));
  html.p(PSTR(" KB)<br><a href=\"" REPO_URL "\" target=_blank rel=noopener>Acerca de</a></footer></body></html>"));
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
  html.p(PSTR("</p><a class=\"b p\" href=\"/\">Volver al inicio</a></section>"));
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
  html.p(PSTR("<div class=sv><button class=\"b p\">Guardar</button></div></form>"));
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
    return String(hour()) + ":" + zeroPad(minute());
  }
  return String(hourFormat12()) + ":" + zeroPad(minute()) + " " + amPm();
}

void handleHomePage() {
  pageStart(F("Inicio"), PAGE_HOME, 0);

  // Weather
  html.p(PSTR("<section class=c>"));
  if (weatherClient.getCity(0) == "") {
    html.p(PSTR("<h2>Clima</h2><p>Configurá la API key de OpenWeatherMap y tu ubicación en <a href=\"/configure\">Ajustes</a>.</p>"));
    if (weatherClient.getError() != "") {
      html.p(PSTR("<p class=m>Error: "));
      html.e(weatherClient.getError());
      html.p(PSTR("</p>"));
    }
  } else {
    String temperature = weatherClient.getTemp(0);
    int dot = temperature.indexOf('.');
    if (dot != -1 && (int)temperature.length() > dot + 2) {
      temperature.remove(dot + 2);  // one decimal
    }
    html.p(PSTR("<h2>Clima · "));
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
    html.p(PSTR(" · máx "));
    html.e(weatherClient.getHigh(0));
    html.p(PSTR("° / mín "));
    html.e(weatherClient.getLow(0));
    html.p(PSTR("°</p></div></div><dl><div><dt>Humedad</dt><dd>"));
    html.e(weatherClient.getHumidityRounded(0));
    html.p(PSTR("%</dd></div><div><dt>Viento</dt><dd>"));
    html.e(weatherClient.getDirectionText(0));
    html.p(PSTR(" "));
    html.e(weatherClient.getWindRounded(0));
    html.p(IS_METRIC ? PSTR(" km/h") : PSTR(" mph"));
    html.p(PSTR("</dd></div><div><dt>Presión</dt><dd>"));
    html.e(weatherClient.getPressure(0));
    html.p(IS_METRIC ? PSTR(" hPa") : PSTR(" inHg"));
    html.p(PSTR("</dd></div></dl><p class=m>"));
    html.s(dayName());
    html.p(PSTR(" "));
    html.n(day());
    html.p(PSTR(" "));
    String month = monthName();
    month.toLowerCase();
    html.s(month);
    html.p(PSTR(", "));
    html.s(clockText());
    html.p(PSTR(" · <a href=\"https://www.google.com/maps/@"));
    html.e(weatherClient.getLat(0));
    html.p(PSTR(","));
    html.e(weatherClient.getLon(0));
    html.p(PSTR(",10000m/data=!3m1!1e3\" target=_blank rel=noopener>Ver en el mapa</a></p>"));
    if (weatherClient.getError() != "") {
      html.p(PSTR("<p class=m>Error: "));
      html.e(weatherClient.getError());
      html.p(PSTR("</p>"));
    }
  }
  html.p(PSTR("</section>"));

  // OctoPrint
  if (OCTOPRINT_ENABLED) {
    html.p(PSTR("<section class=c><h2>OctoPrint</h2>"));
    if (printerClient.isPrinting()) {
      html.p(PSTR("<p>Imprimiendo <b>"));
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
        html.p(PSTR("Sin conexión"));
      }
      html.p(PSTR("</p>"));
    }
    html.p(PSTR("</section>"));
  }

  // News
  if (NEWS_ENABLED) {
    html.p(PSTR("<section class=c><h2>Noticias · "));
    html.e(NEWS_SOURCE);
    html.p(PSTR("</h2>"));
    if (newsClient.getTitle(0) == "") {
      html.p(PSTR("<p>Configurá la API key de NewsAPI en <a href=\"/configurenews\">Noticias</a>.</p>"));
    } else {
      html.p(PSTR("<ol>"));
      for (int inx = 0; inx < 10; inx++) {
        if (newsClient.getTitle(inx) == "") {
          continue;
        }
        html.p(PSTR("<li><a href=\""));
        html.e(safeUrl(newsClient.getUrl(inx)));
        html.p(PSTR("\" target=_blank rel=noopener>"));
        html.e(newsClient.getTitle(inx));
        html.p(PSTR("</a><small>"));
        html.e(newsClient.getDescription(inx));
        html.p(PSTR("</small></li>"));
      }
      html.p(PSTR("</ol>"));
    }
    html.p(PSTR("</section>"));
  }

  // Actions
  html.p(PSTR("<section class=c><h2>Acciones</h2><div class=k>"));
  actionButton(PSTR("/pull"), PSTR("Actualizar datos"), PSTR("b p"), nullptr);
  actionButton(PSTR("/display"), displayOn ? PSTR("Apagar pantalla") : PSTR("Encender pantalla"), PSTR("b"), nullptr);
  actionButton(PSTR("/restart"), PSTR("Reiniciar"), PSTR("b"), PSTR("¿Reiniciar el reloj? Los ajustes se mantienen."));
  html.p(PSTR("<a class=b href=\"/update\">Firmware</a>"));
  actionButton(PSTR("/systemreset"), PSTR("Borrar ajustes"), PSTR("b d"), PSTR("¿Borrar todos los ajustes (API keys incluidas)? El reloj se reinicia."));
  actionButton(PSTR("/forgetwifi"), PSTR("Olvidar WiFi"), PSTR("b d"), PSTR("¿Olvidar la red WiFi? Vas a tener que configurarla de nuevo desde el celular."));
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
  pageStart(F("Ajustes"), PAGE_SETTINGS, 0);
  html.p(PSTR("<form method=post action=\"/locations\">"));

  // Time
  html.p(PSTR("<section class=c><h2>Hora</h2><label><span>Zona horaria</span><select name=timezone>"));
  writeTimeZoneOptions(TIME_ZONE, writeZoneOption);
  html.p(PSTR("</select></label>"));
  checkboxRow(PSTR("is24hour"), PSTR("Formato 24 horas"), IS_24HOUR);
  checkboxRow(PSTR("isPM"), PSTR("Indicador PM (solo 12 h)"), IS_PM);
  checkboxRow(PSTR("flashseconds"), PSTR("Parpadear los dos puntos"), flashOnSeconds);
  html.p(PSTR("</section>"));

  // Weather
  html.p(PSTR("<section class=c><h2>Clima</h2>"));
  textField(PSTR("openWeatherMapApiKey"), PSTR("API key de OpenWeatherMap"), APIKEY, 70, PSTR("autocomplete=off spellcheck=false"));
  html.p(PSTR("<p class=m>"));
  if (weatherClient.getCity(0) != "") {
    html.p(PSTR("Ubicación: "));
    html.e(weatherClient.getCity(0));
    html.p(PSTR(", "));
    html.e(weatherClient.getCountry(0));
    html.p(PSTR(" · "));
  }
  html.p(PSTR("<a href=\"https://openweathermap.org/find\" target=_blank rel=noopener>buscar coordenadas</a></p><div class=g>"));
  textField(PSTR("latitude"), PSTR("Latitud"), LATITUDE, 20, PSTR("inputmode=decimal"));
  textField(PSTR("longitude"), PSTR("Longitud"), LONGITUDE, 20, PSTR("inputmode=decimal"));
  html.p(PSTR("</div>"));
  checkboxRow(PSTR("metric"), PSTR("Unidades métricas (°C)"), IS_METRIC);
  checkboxRow(PSTR("showdate"), PSTR("Mostrar fecha"), SHOW_DATE);
  checkboxRow(PSTR("showcity"), PSTR("Mostrar ciudad"), SHOW_CITY);
  checkboxRow(PSTR("showhighlow"), PSTR("Mostrar máx/mín"), SHOW_HIGHLOW);
  checkboxRow(PSTR("showcondition"), PSTR("Mostrar condición"), SHOW_CONDITION);
  checkboxRow(PSTR("showhumidity"), PSTR("Mostrar humedad"), SHOW_HUMIDITY);
  checkboxRow(PSTR("showwind"), PSTR("Mostrar viento"), SHOW_WIND);
  checkboxRow(PSTR("showpressure"), PSTR("Mostrar presión"), SHOW_PRESSURE);
  html.p(PSTR("</section>"));

  // Display
  html.p(PSTR("<section class=c><h2>Pantalla</h2>"));
  textField(PSTR("marqueeMsg"), PSTR("Mensaje propio"), marqueeMessage, 60, nullptr);
  html.p(PSTR("<div class=g><label><span>Se enciende</span><input type=time name=startTime value=\""));
  html.e(timeDisplayTurnsOn);
  html.p(PSTR("\"></label><label><span>Se apaga</span><input type=time name=endTime value=\""));
  html.e(timeDisplayTurnsOff);
  html.p(PSTR("\"></label><label><span>Brillo (0–15)</span><input type=number name=ledintensity min=0 max=15 value="));
  html.n(displayIntensity);
  html.p(PSTR("></label><label><span>Velocidad</span><select name=scrollspeed>"));
  option("35", "Lenta", displayScrollSpeed == 35);
  option("25", "Normal", displayScrollSpeed == 25);
  option("15", "Rápida", displayScrollSpeed == 15);
  option("10", "Muy rápida", displayScrollSpeed == 10);
  html.p(PSTR("</select></label><label><span>Datos cada (min)</span><select name=refresh>"));
  const int refreshOptions[] = {5, 10, 15, 20, 30, 60};
  for (int minutes : refreshOptions) {
    option(String(minutes), String(minutes), minutesBetweenDataRefresh == minutes);
  }
  html.p(PSTR("</select></label><label><span>Texto cada (min)</span><input type=number name=refreshDisplay min=1 max=10 value="));
  html.n(minutesBetweenScrolling);
  html.p(PSTR("></label></div><p class=m>Si los horarios de encendido y apagado son iguales, la pantalla queda siempre encendida.</p></section>"));

  saveButton();
  pageEnd();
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
  pageStart(F("Noticias"), PAGE_NEWS, 0);
  html.p(PSTR("<form method=post action=\"/savenews\"><section class=c><h2>Noticias</h2>"));
  checkboxRow(PSTR("displaynews"), PSTR("Mostrar titulares"), NEWS_ENABLED);
  textField(PSTR("newsApiKey"), PSTR("API key de NewsAPI"), NEWS_API_KEY, 60, PSTR("autocomplete=off spellcheck=false"));
  html.p(PSTR("<label><span>Fuente</span><select name=newssource>"));
  writeNewsSourceOptions(NEWS_SOURCE);
  html.p(PSTR("</select></label><p class=m><a href=\"https://newsapi.org/\" target=_blank rel=noopener>Obtener API key</a></p></section>"));
  saveButton();
  pageEnd();
}

// Reads the next "Country|id|Name" record of NEWS_SOURCES (flash) starting at pos.
bool nextNewsSource(size_t& pos, char* country, char* id, char* name) {
  char* fields[3] = {country, id, name};
  const size_t sizes[3] = {24, 32, 40};
  if (pgm_read_byte(NEWS_SOURCES + pos) == 0) {
    return false;
  }
  for (int f = 0; f < 3; f++) {
    size_t n = 0;
    char c;
    while ((c = pgm_read_byte(NEWS_SOURCES + pos)) != 0 && c != '|' && c != '\n') {
      if (n < sizes[f] - 1) {
        fields[f][n++] = c;
      }
      pos++;
    }
    fields[f][n] = 0;
    if (c != 0) {
      pos++;
    }
  }
  return true;
}

// <option>s of the news source <select>, grouped by country. A saved source that is not
// in the list is kept as the first option, so saving the page never loses it.
void writeNewsSourceOptions(const String& selected) {
  char country[24], id[32], name[40], group[24] = "";
  size_t pos = 0;
  boolean known = false;
  while (nextNewsSource(pos, country, id, name)) {
    if (selected == id) {
      known = true;
      break;
    }
  }
  if (!known && selected != "") {
    option(selected, selected + " (personalizada)", true);
  }
  pos = 0;
  while (nextNewsSource(pos, country, id, name)) {
    if (strcmp(country, group) != 0) {
      if (group[0] != 0) {
        html.p(PSTR("</optgroup>"));
      }
      html.p(PSTR("<optgroup label=\""));
      html.e(country);
      html.p(PSTR("\">"));
      strcpy(group, country);
    }
    option(id, name, selected == id);
  }
  if (group[0] != 0) {
    html.p(PSTR("</optgroup>"));
  }
}

void handleSaveNews() {
  NEWS_ENABLED = server.hasArg("displaynews");
  NEWS_API_KEY = argText("newsApiKey");
  NEWS_API_KEY.trim();
  String source = argText("newssource");
  source.trim();
  if (source != "") {
    NEWS_SOURCE = source;  // never save an empty source
  }
  invalidateClock();
  writeCityIds();
  newsClient.updateNews();
  redirectTo("/configurenews?ok");
}

//************************************************************
// OctoPrint
//************************************************************

void handleOctoprintConfigure() {
  pageStart(F("OctoPrint"), PAGE_OCTOPRINT, 0);
  html.p(PSTR("<form method=post action=\"/saveoctoprint\"><section class=c><h2>OctoPrint</h2>"));
  checkboxRow(PSTR("displayoctoprint"), PSTR("Mostrar estado"), OCTOPRINT_ENABLED);
  checkboxRow(PSTR("octoprintprogress"), PSTR("Barra de progreso bajo la hora"), OCTOPRINT_PROGRESS);
  textField(PSTR("octoPrintApiKey"), PSTR("API key"), OctoPrintApiKey, 60, PSTR("autocomplete=off spellcheck=false"));
  html.p(PSTR("<div class=g>"));
  textField(PSTR("octoPrintAddress"), PSTR("Dirección (sin http://)"), OctoPrintServer, 60, nullptr);
  html.p(PSTR("<label><span>Puerto</span><input type=number name=octoPrintPort min=1 max=65535 value="));
  html.n(OctoPrintPort);
  html.p(PSTR("></label></div><p class=m>Usuario y contraseña solo si usás haproxy o basic auth.</p><div class=g>"));
  textField(PSTR("octoUser"), PSTR("Usuario"), OctoAuthUser, 30, PSTR("autocomplete=off"));
  // The saved password is never sent to the browser: an empty field keeps it.
  html.p(PSTR("<label><span>Contraseña</span><input type=password name=octoPass placeholder=\""));
  html.p(OctoAuthPass != "" ? PSTR("sin cambios") : PSTR(""));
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
    messagePage(F("Reloj ancho"), F("Solo está disponible con 8 o más módulos de LEDs (numberOfHorizontalDisplays en Settings.h)."), 0);
    return;
  }
  pageStart(F("Reloj ancho"), PAGE_WIDE, 0);
  html.p(PSTR("<form method=post action=\"/savewideclock\"><section class=c><h2>Reloj ancho</h2><label><span>Formato</span><select name=wideclockformat>"));
  option("1", "HH:MM y temperatura", Wide_Clock_Style == "1");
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
    messagePage(F("Pantalla encendida"), F("La pantalla queda encendida hasta el próximo apagado programado."), 0);
  } else {
    messagePage(F("Pantalla apagada"), F("La pantalla queda apagada hasta el próximo encendido programado."), 0);
  }
}

// Restarts the clock without touching any setting. The page goes back home once the
// clock is up again (start-up melody, WiFi and NTP take about 20 seconds).
void handleRestart() {
  messagePage(F("Reiniciando"), F("El reloj se está reiniciando. Esta página vuelve al inicio en 25 segundos."), 25);
  delay(500);
  ESP.restart();
}

void handleSystemReset() {
  Serial.println(F("Reiniciando configuracion del sistema"));
  if (LittleFS.remove(CONFIG)) {
    messagePage(F("Ajustes borrados"), F("Se borraron todos los ajustes. El reloj se reinicia con los valores por defecto; esta página vuelve al inicio en 25 segundos."), 25);
    delay(500);
    ESP.restart();
  } else {
    messagePage(F("Error"), F("No se pudieron borrar los ajustes."), 0);
  }
}

void handleForgetWifi() {
  String hotspot = String(HOSTNAME) + String(ESP.getChipId(), HEX);
  messagePage(F("WiFi olvidado"), "El reloj se reinicia y abre la red WiFi " + hotspot + " durante 3 minutos. Conectate a ella desde el celular para elegir la nueva red.", 0);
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
  server.sendHeader(F("Cache-Control"), F("no-cache, no-store"));
  server.send(200, "application/json", json);
}

//************************************************************
// Helpers
//************************************************************

// Only http(s) links are used as href; anything else (e.g. "javascript:") becomes "#".
String safeUrl(const String& url) {
  if (url.startsWith("http://") || url.startsWith("https://")) {
    return url;
  }
  return "#";
}

// Web form value without CR/LF, so a value can never add lines to conf.txt.
String argText(const String& name) {
  String value = server.arg(name);
  value.replace("\r", "");
  value.replace("\n", "");
  return value;
}
