#pragma once
// User-selectable language for the web interface and the LED display (Spanish, English).
//
// Every text is listed once below as X(id, spanish, english). The X-macro builds:
//   - enum TextId (T_xxx), one entry per text
//   - one PROGMEM string per language and text
//   - one PROGMEM pointer table per language (I18N_ES, I18N_EN)
// T(id) returns a PGM_P for the current language: no RAM, no copy.
// An English entry written as nullptr-like "" falls back to Spanish (shared texts).
// Adding a language: add a column, a table and a LANG_xx value.
#include <Arduino.h>

enum Lang : uint8_t { LANG_ES = 0, LANG_EN = 1, LANG_COUNT };
extern uint8_t uiLang;

#define I18N_TEXTS(X) \
  X(T_HTML_LANG, "es", "en") \
  X(T_OWM_LANG, "es", "en") \
  X(T_LANG_NAME, "Español", "English") \
  X(T_LANGUAGE, "Idioma", "Language") \
  X(T_NAV_HOME, "Inicio", "Home") \
  X(T_NAV_SETTINGS, "Ajustes", "Settings") \
  X(T_NAV_NEWS, "Noticias", "News") \
  X(T_NAV_WIDE, "Reloj ancho", "Wide clock") \
  X(T_NAV_FORECAST, "Pronóstico", "Forecast") \
  X(T_THEME_TOGGLE, "Cambiar tema claro u oscuro", "Switch light or dark theme") \
  X(T_SAVED, "Guardado", "Saved") \
  X(T_FOOT_NEXT, " · próxima actualización en ", " · next update in ") \
  X(T_FOOT_RAM, "% · RAM libre ", "% · free RAM ") \
  X(T_FOOT_BLOCK, " KB (bloque ", " KB (block ") \
  X(T_ABOUT, "Acerca de", "About") \
  X(T_BACK_HOME, "Volver al inicio", "Back to home") \
  X(T_SAVE, "Guardar", "Save") \
  X(T_WEATHER, "Clima", "Weather") \
  X(T_WEATHER_SETUP, "Configurá la API key de OpenWeatherMap y tu ubicación en ", "Set your OpenWeatherMap API key and location in ") \
  X(T_ERROR_PREFIX, "Error: ", "") \
  X(T_HIGH, " · máx ", " · high ") \
  X(T_LOW, "° / mín ", "° / low ") \
  X(T_HUMIDITY, "Humedad", "Humidity") \
  X(T_WIND, "Viento", "Wind") \
  X(T_PRESSURE, "Presión", "Pressure") \
  X(T_VIEW_MAP, "Ver en el mapa", "View on map") \
  X(T_PRINTING, "Imprimiendo ", "Printing ") \
  X(T_NO_CONNECTION, "Sin conexión", "Not connected") \
  X(T_NEWS_EMPTY, "Todavía no hay titulares: se descargan junto con el clima.", "No headlines yet: they are downloaded together with the weather.") \
  X(T_NEWS_NONE, "No hay titulares en el período elegido.", "No headlines in the chosen period.") \
  X(T_NEWS_FAILED, "No se pudieron descargar las noticias: ", "The news could not be downloaded: ") \
  X(T_NEWS_LOW_MEMORY, "no había memoria suficiente, se reintenta en la próxima actualización", "there was not enough free memory, it will try again on the next update") \
  X(T_NEWS_WIDENED, "No hubo titulares en el período elegido: se muestran los más recientes.", "There were no headlines in the chosen period: showing the latest ones.") \
  X(T_AGO_MIN, "hace {} min", "{} min ago") \
  X(T_AGO_HOURS, "hace {} h", "{} h ago") \
  X(T_ACTIONS, "Acciones", "Actions") \
  X(T_FW_TITLE, "Firmware", "") \
  X(T_FW_INSTALLED, "Versión instalada", "Installed version") \
  X(T_FW_SPACE, "Espacio libre", "Free space") \
  X(T_FW_HELP, "Elegí el archivo firmware.bin (con PlatformIO queda en .pio/build/d1_mini/firmware.bin). Los ajustes se mantienen y el reloj se reinicia al terminar.", "Choose the firmware.bin file (PlatformIO leaves it in .pio/build/d1_mini/firmware.bin). Settings are kept and the clock restarts when it is done.") \
  X(T_FW_FILE, "Archivo de firmware (.bin)", "Firmware file (.bin)") \
  X(T_FW_BUTTON, "Actualizar firmware", "Update firmware") \
  X(T_FW_UPLOADING, "Subiendo el firmware: no cierres esta página.", "Uploading the firmware: do not close this page.") \
  X(T_FW_DONE, "Firmware actualizado", "Firmware updated") \
  X(T_FW_DONE_TEXT, "El reloj se reinicia con la versión nueva. Esta página vuelve al inicio en 25 segundos.", "The clock restarts with the new version. This page goes back home in 25 seconds.") \
  X(T_FW_FAILED, "No se pudo actualizar el firmware: ", "The firmware could not be updated: ") \
  X(T_FW_NO_FILE, "no se eligió ningún archivo", "no file was chosen") \
  X(T_REFRESH_DATA, "Actualizar datos", "Refresh data") \
  X(T_DISPLAY_OFF_BTN, "Apagar pantalla", "Turn display off") \
  X(T_DISPLAY_ON_BTN, "Encender pantalla", "Turn display on") \
  X(T_RESTART, "Reiniciar", "Restart") \
  X(T_RESTART_CONFIRM, "¿Reiniciar el reloj? Los ajustes se mantienen.", "Restart the clock? Settings are kept.") \
  X(T_RESET, "Borrar ajustes", "Reset settings") \
  X(T_RESET_CONFIRM, "¿Borrar todos los ajustes (API keys incluidas)? El reloj se reinicia.", "Erase all settings (API keys included)? The clock will restart.") \
  X(T_FORGET_WIFI, "Olvidar WiFi", "Forget WiFi") \
  X(T_FORGET_CONFIRM, "¿Olvidar la red WiFi? Vas a tener que configurarla de nuevo desde el celular.", "Forget the WiFi network? You will need to set it up again from your phone.") \
  X(T_TIME, "Hora", "Time") \
  X(T_TIME_ZONE, "Zona horaria", "Time zone") \
  X(T_24H, "Formato 24 horas", "24-hour format") \
  X(T_PM_IND, "Indicador PM (solo 12 h)", "PM indicator (12 h only)") \
  X(T_FLASH_COLON, "Parpadear los dos puntos", "Blink the colon") \
  X(T_OWM_KEY, "API key de OpenWeatherMap", "OpenWeatherMap API key") \
  X(T_LOCATION, "Ubicación: ", "Location: ") \
  X(T_FIND_COORDS, "buscar coordenadas", "find coordinates") \
  X(T_LATITUDE, "Latitud", "Latitude") \
  X(T_LONGITUDE, "Longitud", "Longitude") \
  X(T_METRIC, "Unidades métricas (°C)", "Metric units (°C)") \
  X(T_SHOW_DATE, "Mostrar fecha", "Show date") \
  X(T_SHOW_CITY, "Mostrar ciudad", "Show city") \
  X(T_SHOW_HIGHLOW, "Mostrar máx/mín", "Show high/low") \
  X(T_SHOW_CONDITION, "Mostrar condición", "Show condition") \
  X(T_SHOW_HUMIDITY, "Mostrar humedad", "Show humidity") \
  X(T_SHOW_WIND, "Mostrar viento", "Show wind") \
  X(T_SHOW_PRESSURE, "Mostrar presión", "Show pressure") \
  X(T_DISPLAY, "Pantalla", "Display") \
  X(T_OWN_MSG, "Mensaje propio", "Custom message") \
  X(T_TURNS_ON, "Se enciende", "Turns on") \
  X(T_TURNS_OFF, "Se apaga", "Turns off") \
  X(T_BRIGHTNESS, "Brillo (0–15)", "Brightness (0–15)") \
  X(T_SPEED, "Velocidad", "Speed") \
  X(T_SLOW, "Lenta", "Slow") \
  X(T_NORMAL, "Normal", "") \
  X(T_FAST, "Rápida", "Fast") \
  X(T_VFAST, "Muy rápida", "Very fast") \
  X(T_DATA_EVERY, "Datos cada (min)", "Data every (min)") \
  X(T_TEXT_EVERY, "Texto cada (min)", "Text every (min)") \
  X(T_SCHEDULE_NOTE, "Si los horarios de encendido y apagado son iguales, la pantalla queda siempre encendida.", "If the on and off times are the same, the display stays always on.") \
  X(T_NEWS_SHOW, "Mostrar titulares", "Show headlines") \
  X(T_NEWS_PAPER, "Diario", "Newspaper") \
  X(T_NEWS_PERIOD, "Titulares de las últimas", "Headlines from the last") \
  X(T_HOUR, "hora", "hour") \
  X(T_HOURS, "horas", "hours") \
  X(T_NEWS_COUNT, "Cantidad de titulares", "Number of headlines") \
  X(T_NEWS_MODE, "En cada pasada del texto", "On each text scroll") \
  X(T_NEWS_ONE, "Uno por vez", "One at a time") \
  X(T_NEWS_ALL, "Todos juntos", "All of them") \
  X(T_NEWS_PREFIX, "Mostrar el nombre del diario", "Show the newspaper name") \
  X(T_NEWS_WIDEN, "Si no hay titulares en el período, mostrar los más recientes", "If there are no headlines in the period, show the latest ones") \
  X(T_NEWS_EXCLUDE, "Ocultar titulares con estas palabras (separadas por coma)", "Hide headlines with these words (comma separated)") \
  X(T_NEWS_NOTE, "Los titulares se descargan del RSS del diario junto con el clima. Todos los diarios de la lista se probaron desde el reloj.", "Headlines are downloaded from the newspaper's RSS feed together with the weather. Every newspaper in the list was tested from the clock.") \
  X(T_FC_ENABLE, "Alertas y pronóstico en la pantalla", "Alerts and forecast on the display") \
  X(T_FC_ALERTS, "Alertas", "Alerts") \
  X(T_FC_RAIN, "Lluvia en las próximas 2 horas", "Rain in the next 2 hours") \
  X(T_FC_STOP, "Cuándo para de llover", "When the rain stops") \
  X(T_FC_STORM, "Tormentas (próximas 12 horas)", "Thunderstorms (next 12 hours)") \
  X(T_FC_WIND, "Ráfagas de viento (próximas 12 horas)", "Wind gusts (next 12 hours)") \
  X(T_FC_WIND_FROM, "Avisar con ráfagas desde", "Warn of gusts from") \
  X(T_FC_FROST, "Helada mañana (desde las 18 h)", "Frost tomorrow (from 6 PM)") \
  X(T_FC_CHANGE, "Cambio brusco de temperatura mañana (desde las 18 h)", "Sudden temperature change tomorrow (from 6 PM)") \
  X(T_FC_SUMMARIES, "Resúmenes", "Summaries") \
  X(T_FC_TODAY, "Pronóstico del día, de 6 a 10 h", "Today's forecast, from 6 to 10 AM") \
  X(T_FC_TOMORROW, "Pronóstico de mañana, desde las 22 h", "Tomorrow's forecast, from 10 PM") \
  X(T_FC_NOTICE, "Aviso de alerta nueva", "New alert notice") \
  X(T_FC_BEEP, "Bip", "Beep") \
  X(T_FC_FLASH, "Destello de la pantalla", "Flash the display") \
  X(T_FC_ANIM, "Animación de lluvia y tormenta", "Rain and storm animation") \
  X(T_FC_NOTICE_NOTE, "El bip y el destello son solo la primera vez que aparece cada alerta (si hay animación de lluvia o tormenta, no destella); después se sigue mostrando en silencio en cada pasada del texto.", "The beep and the flash only happen the first time each alert shows up (no flash when there is a rain or storm animation); after that it keeps showing quietly on every text scroll.") \
  X(T_FC_TEST, "Probar una alerta", "Try an alert") \
  X(T_FC_TEST_SENT, "Alerta de prueba en la pantalla.", "Test alert on the display.") \
  X(T_FC_TEST_OFF, "La pantalla está apagada: encendela para probar.", "The display is off: turn it on to try.") \
  X(T_FC_NOTE, "Datos de Open-Meteo (sin API key) para la latitud y longitud de Ajustes. Se descargan junto con el clima.", "Data from Open-Meteo (no API key) for the latitude and longitude in Settings. Downloaded together with the weather.") \
  X(T_FC_NONE, "Sin alertas por ahora.", "No alerts right now.") \
  X(T_FC_FAILED, "No se pudo descargar el pronóstico: ", "The forecast could not be downloaded: ") \
  X(T_FC_WAITING, "Todavía no hay pronóstico: se descarga junto con el clima.", "No forecast yet: it is downloaded together with the weather.") \
  X(T_TODAY, "Hoy", "Today") \
  X(T_TOMORROW, "Mañana", "Tomorrow") \
  X(T_OP_SHOW, "Mostrar estado", "Show status") \
  X(T_OP_PROGRESS, "Barra de progreso bajo la hora", "Progress bar under the time") \
  X(T_OP_ADDRESS, "Dirección (sin http://)", "Address (without http://)") \
  X(T_PORT, "Puerto", "Port") \
  X(T_OP_AUTH_NOTE, "Usuario y contraseña solo si usás haproxy o basic auth.", "User and password only if you use haproxy or basic auth.") \
  X(T_USER, "Usuario", "User") \
  X(T_PASSWORD, "Contraseña", "Password") \
  X(T_UNCHANGED, "sin cambios", "unchanged") \
  X(T_WIDE_ONLY, "Solo está disponible con 8 o más módulos de LEDs (numberOfHorizontalDisplays en Settings.h).", "Only available with 8 or more LED modules (numberOfHorizontalDisplays in Settings.h).") \
  X(T_FORMAT, "Formato", "Format") \
  X(T_WIDE_TEMP, "HH:MM y temperatura", "HH:MM and temperature") \
  X(T_DISPLAY_ON_TITLE, "Pantalla encendida", "Display on") \
  X(T_DISPLAY_ON_TEXT, "La pantalla queda encendida hasta el próximo apagado programado.", "The display stays on until the next scheduled turn off.") \
  X(T_DISPLAY_OFF_TITLE, "Pantalla apagada", "Display off") \
  X(T_DISPLAY_OFF_TEXT, "La pantalla queda apagada hasta el próximo encendido programado.", "The display stays off until the next scheduled turn on.") \
  X(T_RESTARTING, "Reiniciando", "Restarting") \
  X(T_RESTARTING_TEXT, "El reloj se está reiniciando. Esta página vuelve al inicio en 25 segundos.", "The clock is restarting. This page goes back home in 25 seconds.") \
  X(T_RESET_DONE, "Ajustes borrados", "Settings erased") \
  X(T_RESET_DONE_TEXT, "Se borraron todos los ajustes. El reloj se reinicia con los valores por defecto; esta página vuelve al inicio en 25 segundos.", "All settings were erased. The clock restarts with the default values; this page goes back home in 25 seconds.") \
  X(T_ERROR, "Error", "") \
  X(T_RESET_FAIL, "No se pudieron borrar los ajustes.", "The settings could not be erased.") \
  X(T_WIFI_FORGOTTEN, "WiFi olvidado", "WiFi forgotten") \
  X(T_WIFI_FORGOTTEN_TEXT, "El reloj se reinicia y abre la red WiFi {} durante 3 minutos. Conectate a ella desde el celular para elegir la nueva red.", "The clock restarts and opens the WiFi network {} for 3 minutes. Connect to it from your phone to choose the new network.") \
  /* display (LED matrix) */ \
  X(D_HELLO, "hola", "hello") \
  X(D_MAXMIN, "Máx/Mín:", "High/Low:") \
  X(D_HUMIDITY, "Humedad:", "Humidity:") \
  X(D_WIND, "Viento: ", "Wind: ") \
  X(D_PRESSURE, "Presión:", "Pressure:") \
  X(D_CONNECT_AP, "Por favor conectar a AP: ", "Please connect to AP: ") \
  X(D_WEB_OFF, "La interfaz Web está desactivada", "The web interface is disabled") \
  X(D_E_WEATHER_CONN, "Sin conexión con el servidor del clima", "Connection for weather data failed") \
  X(D_E_WEATHER_TIMEOUT, "El servidor del clima no responde", "Weather server timeout") \
  X(D_E_WEATHER_DATA, "Error en datos del clima: ", "Weather data error: ") \
  X(D_E_WEATHER_PARSE, "No se pudieron leer los datos del clima", "Weather data parsing failed") \
  X(D_E_OP_CONN, "Sin conexión con OctoPrint", "OctoPrint connection failed") \
  X(D_E_OP_PARSE, "No se pudieron leer los datos de OctoPrint", "OctoPrint data parsing failed") \
  X(D_E_OP_NO_SERVER, "Falta la dirección del servidor; ", "Server address is required; ") \
  X(D_E_OP_NO_KEY, "Falta la API key; ", "ApiKey is required; ") \
  X(D_E_INVALID, "Respuesta inválida", "Invalid response") \
  X(D_FC_RAIN, "Lluvia en {}, llevá paraguas", "Rain in {}, take an umbrella") \
  X(D_FC_STOP, "Para de llover en {}", "Rain stops in {}") \
  X(D_FC_STORM_IN, "Tormenta en {}", "Thunderstorm in {}") \
  X(D_FC_STORM_AT, "Tormenta a las {}", "Thunderstorm at {}") \
  X(D_FC_WIND, "Ráfagas de {}", "Wind gusts of {}") \
  X(D_FC_FROM, " desde las {}", " from {}") \
  X(D_FC_FROST, "Mañana helada: mínima {}", "Frost tomorrow: low {}") \
  X(D_FC_COLDER, "Mañana {} más frío, abrigate", "Tomorrow {} colder, dress warmly") \
  X(D_FC_WARMER, "Mañana {} más caluroso", "Tomorrow {} warmer") \
  X(D_FC_TODAY, "Hoy: ", "Today: ") \
  X(D_FC_TOMORROW, "Mañana: ", "Tomorrow: ") \
  X(D_FC_RAIN_PROB, "lluvia {}%", "rain {}%") \
  X(D_FC_MINUTES, "{} minutos", "{} minutes") \
  X(D_FC_HOUR, "1 hora", "1 hour") \
  X(D_FC_HOURS, "{} horas", "{} hours") \
  X(D_W_CLEAR, "despejado", "clear") \
  X(D_W_MOSTLY_CLEAR, "poco nublado", "mostly clear") \
  X(D_W_PARTLY, "parcialmente nublado", "partly cloudy") \
  X(D_W_CLOUDY, "nublado", "cloudy") \
  X(D_W_FOG, "niebla", "fog") \
  X(D_W_DRIZZLE, "llovizna", "drizzle") \
  X(D_W_RAIN, "lluvia", "rain") \
  X(D_W_HEAVY_RAIN, "lluvia fuerte", "heavy rain") \
  X(D_W_SNOW, "nieve", "snow") \
  X(D_W_SHOWERS, "chaparrones", "showers") \
  X(D_W_STORM, "tormenta", "thunderstorm") \
  X(D_SUN, "Domingo", "Sunday") \
  X(D_MON, "Lunes", "Monday") \
  X(D_TUE, "Martes", "Tuesday") \
  X(D_WED, "Miércoles", "Wednesday") \
  X(D_THU, "Jueves", "Thursday") \
  X(D_FRI, "Viernes", "Friday") \
  X(D_SAT, "Sábado", "Saturday") \
  X(D_JAN, "Ene", "Jan") \
  X(D_FEB, "Feb", "") \
  X(D_MAR, "Mar", "") \
  X(D_APR, "Abr", "Apr") \
  X(D_MAY, "May", "") \
  X(D_JUN, "Jun", "") \
  X(D_JUL, "Jul", "") \
  X(D_AUG, "Ago", "Aug") \
  X(D_SEP, "Sep", "") \
  X(D_OCT, "Oct", "") \
  X(D_NOV, "Nov", "") \
  X(D_DEC, "Dic", "Dec") \
  /* news countries (group codes of NewsSources.h) */ \
  X(C_AR, "Argentina", "") \
  X(C_UY, "Uruguay", "") \
  X(C_CL, "Chile", "") \
  X(C_MX, "México", "Mexico") \
  X(C_CO, "Colombia", "") \
  X(C_ES, "España", "Spain") \
  X(C_US, "Estados Unidos", "United States") \
  X(C_GB, "Reino Unido", "United Kingdom") \
  X(C_INT, "Internacional", "International")

#define I18N_ENUM(id, es, en) id,
enum TextId : uint16_t { I18N_TEXTS(I18N_ENUM) T_COUNT };
#undef I18N_ENUM

// Text of the current language, straight from flash.
PGM_P T(TextId id);
// Same, as F() string (for String += / Serial / functions taking __FlashStringHelper*).
inline const __FlashStringHelper* TF(TextId id) { return FPSTR(T(id)); }
// Icons inside a display text: the private-use character ICON_CODEPOINT + n becomes the two
// bytes ICON_CELL + 2n, ICON_CELL + 2n + 1, which scrollStep() draws as an 11x8 icon.
#define ICON_CODEPOINT 0xE000
#define ICON_CELL 0x10
#define ICON_COUNT 6
// Text copied to a String converted for the LED matrix font (UTF-8 -> CP437 bytes).
String forDisplay(const String& utf8);
// Day 1..7 (TimeLib weekday) / month 1..12 names.
inline TextId dayId(int weekday1) { return (TextId)(D_SUN + weekday1 - 1); }
inline TextId monthId(int month1) { return (TextId)(D_JAN + month1 - 1); }
// Language code saved in conf.txt ("es"/"en") <-> Lang
uint8_t langFromCode(const String& code);
