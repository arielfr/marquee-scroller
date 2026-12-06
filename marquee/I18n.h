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
#include "Icons.h"

enum Lang : uint8_t { LANG_ES = 0, LANG_EN = 1, LANG_COUNT };
extern uint8_t uiLang;

#define I18N_TEXTS(X) \
  X(T_HTML_LANG, "es", "en") \
  X(T_OWM_LANG, "es", "en") \
  X(T_LANGUAGE, "Idioma", "Language") \
  X(T_NAV_HOME, "Inicio", "Home") \
  X(T_NAV_SETTINGS, "Ajustes", "Settings") \
  X(T_NAV_GENERAL, "General", "General") \
  X(T_NAV_NEWS, "Noticias", "News") \
  X(T_NAV_WIDE, "Reloj ancho", "Wide clock") \
  X(T_NAV_FORECAST, "Pronóstico", "Forecast") \
  X(T_NAV_DATES, "Fechas", "Dates") \
  /* football page (web.ino) */ \
  X(T_NAV_FOOTBALL, "Fútbol", "Football") \
  X(T_FB_ENABLE, "Fútbol en la pantalla", "Football on the display") \
  X(T_FB_NOTE, "Datos de ESPN (API no oficial, sin API key). Si un día deja de funcionar, el reloj simplemente no muestra nada nuevo.", "Data from ESPN (unofficial API, no API key). If it stops working some day, the clock simply shows nothing new.") \
  X(T_FB_TEAM, "Equipo", "Team") \
  X(T_FB_LEAGUE, "Liga", "League") \
  X(T_FB_PICK, "Elegí un equipo", "Choose a team") \
  X(T_FB_TEAM_NOTE, "Se siguen todos sus partidos: liga, copas y amistosos.", "All its matches are followed: league, cups and friendlies.") \
  X(T_FB_TEAMS_FAILED, "No se pudo descargar la lista de equipos: ", "The list of teams could not be downloaded: ") \
  X(T_FB_EVENTS, "Avisos del partido", "Match events") \
  X(T_FB_KICKOFF, "Inicio", "Kick-off") \
  X(T_FB_HALFTIME, "Entretiempo, con el resultado", "Half time, with the score") \
  X(T_FB_FINAL, "Final, con animación si gana", "Full time, with an animation when the team wins") \
  X(T_FB_GOALS, "Goles", "Goals") \
  X(T_FB_BEEP, "Pitido en cada aviso", "Beep on each event") \
  X(T_FB_SCROLL, "En el texto", "In the scrolling text") \
  X(T_FB_NEXT, "Próximos partidos (hoy y mañana)", "Next matches (today and tomorrow)") \
  X(T_FB_RESULT, "Resultado del partido de hoy, el resto del día", "Today's result, for the rest of the day") \
  X(T_FB_NO_TEAM, "Todavía no elegiste un equipo: elegilo en ", "No team chosen yet: choose one in ") \
  /* Formula 1 page (web.ino) */ \
  X(T_NAV_F1, "Fórmula 1", "Formula 1") \
  X(T_F1_ENABLE, "Fórmula 1 en la pantalla", "Formula 1 on the display") \
  X(T_F1_NOTE, "Datos de ESPN (API no oficial, sin API key). Los horarios se muestran en la zona horaria del reloj. Si un día deja de funcionar, el reloj simplemente no muestra nada nuevo.", "Data from ESPN (unofficial API, no API key). Times are shown in the clock's time zone. If it stops working some day, the clock simply shows nothing new.") \
  X(T_F1_DRIVER, "Piloto a seguir", "Driver to follow") \
  X(T_F1_NO_DRIVER, "Ninguno", "None") \
  X(T_F1_DRIVER_NOTE, "Se muestra dónde clasificó y dónde terminó, aunque no esté en el podio.", "Where the driver qualified and finished is shown, even off the podium.") \
  X(T_F1_DRIVERS_FAILED, "No se pudo descargar la lista de pilotos: ", "The list of drivers could not be downloaded: ") \
  X(T_F1_EVENTS, "Avisos", "Events") \
  X(T_F1_START, "Largada (con el semáforo) y comienzo de la clasificación", "Race start (with the start lights) and start of qualifying") \
  X(T_F1_POLE, "Pole position, con el top 3", "Pole position, with the top 3") \
  X(T_F1_WINNER, "Ganador, con el podio y la bandera a cuadros", "Winner, with the podium and the checkered flag") \
  X(T_F1_SPRINT, "Seguir también el sprint y su clasificación", "Follow the sprint and its qualifying too") \
  X(T_F1_BEEP, "Sonido en cada aviso", "Sound on each event") \
  X(T_F1_SCROLL, "En el texto", "In the scrolling text") \
  X(T_F1_NEXT, "Próximo GP y horarios (la semana de la carrera)", "Next GP and times (the week of the race)") \
  X(T_F1_COUNTDOWN, "Cuenta regresiva en la última hora", "Countdown in the last hour") \
  X(T_F1_RESULT, "Pole y ganador del día, hasta la medianoche", "Pole and winner of the day, until midnight") \
  X(T_DATES_TITLE, "Fechas especiales", "Special dates") \
  X(T_DATE_XMAS, "Navidad (25 de diciembre): árbol con luces y nieve", "Christmas (December 25): tree with lights and snow") \
  X(T_DATE_NEW_YEAR, "Año Nuevo (1 de enero): fuegos artificiales", "New Year (January 1): fireworks") \
  X(T_DATE_PI, "Día de Pi (14 de marzo): π que se dibuja", "Pi Day (March 14): π drawn stroke by stroke") \
  X(T_DATE_SOLSTICE, "Solsticios (21 de junio y 21 de diciembre): sol de verano o nevada de invierno, según el hemisferio", "Solstices (June 21 and December 21): summer sun or winter snow, depending on the hemisphere") \
  X(T_DATE_HALLOWEEN, "Halloween (31 de octubre): calabaza y murciélagos", "Halloween (October 31): pumpkin and bats") \
  X(T_DATE_BIRTHDAYS, "Cumpleaños de la lista: torta con velitas", "Birthdays of the list: cake with candles") \
  X(T_BIRTHDAYS, "Cumpleaños", "Birthdays") \
  X(T_BDAY_DATE, "Día/mes", "Day/month") \
  X(T_BDAY_NAME, "Nombre", "Name") \
  X(T_BDAY_DATE_HINT, "dd/mm", "dd/mm") \
  X(T_BDAY_NOTE, "Fecha como día/mes (25/12). Para quitar uno, borrá su fecha.", "Date as day/month (25/12). To remove one, clear its date.") \
  X(T_DATES_NOTE, "A las 00:00 de ese día se muestra la animación con el saludo, y durante todo el día se repite antes de cada pasada del texto.", "At 00:00 of that day the animation plays with the greeting, and all day long it comes back before every text scroll.") \
  X(T_HOUR_SWEEP, "Barrido de luz a la hora en punto", "Sweep of light on the hour") \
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
  X(T_SHOW_SUN, "Mostrar salida y puesta del sol", "Show sunrise and sunset") \
  X(T_SHOW_MOON, "Mostrar fase de la luna", "Show the moon phase") \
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
  X(T_FC_BEEP, "Bip con cada alerta nueva", "Beep on each new alert") \
  X(T_FC_NOTICE_NOTE, "El bip suena solo la primera vez que aparece cada alerta; después se sigue mostrando en silencio en cada pasada del texto.", "The beep only sounds the first time each alert shows up; after that it keeps showing quietly on every text scroll.") \
  X(T_FC_TEST, "Probar todas las alertas", "Try all the alerts") \
  X(T_FC_TRY, "Probar", "Try") \
  X(T_FC_TEST_SENT, "Alertas de prueba en la pantalla.", "Test alerts on the display.") \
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
  X(D_GOOD_NIGHT, "Buenas noches", "Good night") \
  /* titles of the parts of the scrolling text (separator) */ \
  X(D_SEC_WEATHER, "Clima", "Weather") \
  X(D_SEC_NEWS, "Noticias", "News") \
  X(D_SEC_FOOTBALL, "Fútbol", "Football") \
  X(D_SEC_F1, "F1", "") \
  X(D_SEC_PRINTER, "3D", "") \
  X(D_MERRY_XMAS, "¡Feliz Navidad!", "Merry Christmas!") \
  X(D_HAPPY_NEW_YEAR, "¡Feliz {}!", "Happy {}!") \
  X(D_PI_DAY, "¡Feliz Día de π! π = 3,14159265358979", "Happy Pi Day! π = 3.14159265358979") \
  /* football (football.ino): {} = "Boca Juniors 1-0 Rosario Central"; {1} team, {2} score, {3} rival */ \
  X(D_FB_KICKOFF, "Empezó: {}", "Kick-off: {}") \
  X(D_FB_GOAL, "¡Gol de {}!", "Goal for {}!") \
  X(D_FB_GOAL_RIVAL, "Gol de {}:", "Goal for {}:") \
  X(D_FB_PENALTY, " (penal)", " (pen.)") \
  X(D_FB_OWN_GOAL, " (en contra)", " (o.g.)") \
  X(D_FB_HALFTIME, "Entretiempo: {}", "Half time: {}") \
  X(D_FB_HT_CLOCK, "entretiempo", "half time") \
  X(D_FB_FINAL, "Final: {}", "Full time: {}") \
  X(D_FB_AET, " (alargue)", " (a.e.t.)") \
  X(D_FB_PENS, " (penales {})", " ({} on penalties)") \
  X(D_FB_SUSPENDED, "Partido suspendido: {}", "Match suspended: {}") \
  X(D_FB_POSTPONED, "Postergado: {}", "Postponed: {}") \
  X(D_FB_WON, "{1} ganó {2} a {3}", "{1} beat {3} {2}") \
  X(D_FB_LOST, "{1} perdió {2} con {3}", "{1} lost {2} to {3}") \
  X(D_FB_DREW, "{1} empató {2} con {3}", "{1} drew {2} with {3}") \
  X(D_FB_PENS_WON, " y ganó {} por penales", " and won {} on penalties") \
  X(D_FB_PENS_LOST, " y perdió {} por penales", " and lost {} on penalties") \
  X(D_FB_TODAY_AT, "Hoy {}: ", "Today {}: ") \
  X(D_FB_TOMORROW_AT, "Mañana {}: ", "Tomorrow {}: ") \
  X(D_FB_VS, " vs ", "") \
  X(D_FB_RIVAL, "Rival", "") \
  X(D_FB_LIVE, "En vivo: {}", "Live: {}") \
  X(D_FB_NEXT, "Próximo: {}", "Next: {}") \
  X(D_FB_NONE, "No hay partidos próximos", "No upcoming matches") \
  X(D_FB_NO_TEAM, "Elegí un equipo", "Choose a team") \
  X(D_FB_WAITING, "Todavía no se descargaron los partidos", "The matches have not been downloaded yet") \
  /* Formula 1 (f1.ino): {1} session or driver, {2} time or GP */ \
  X(D_F1_GP, "GP de {}", "{} GP") \
  X(D_F1_S_QUALI, "Clasificación", "Qualifying") \
  X(D_F1_S_RACE, "Carrera", "Race") \
  X(D_F1_S_SQ, "Clasificación sprint", "Sprint qualifying") \
  X(D_F1_S_SPRINT, "Sprint", "") \
  X(D_F1_TODAY, "{1} hoy {2}", "{1} today {2}") \
  X(D_F1_TOMORROW, "{1} mañana {2}", "{1} tomorrow {2}") \
  X(D_F1_ON, "{1} el {2}", "{1} on {2}") \
  X(D_F1_IN, "{1} en {2}", "{1} in {2}") \
  X(D_F1_FROM_POLE, ", larga desde la pole {}", ", {} on pole") \
  X(D_F1_LIVE, "{} en curso", "{} live") \
  X(D_F1_LAP, ", vuelta {}", ", lap {}") \
  X(D_F1_POLE, "Pole: {}", "") \
  X(D_F1_SPRINT_POLE, "Pole del sprint: {}", "Sprint pole: {}") \
  X(D_F1_WON, "Ganó {1} el {2}", "{1} won the {2}") \
  X(D_F1_SPRINT_WON, "Ganó {} el sprint", "{} won the sprint") \
  X(D_F1_RACE_START, "¡Largó el {}!", "The {} is under way!") \
  X(D_F1_SPRINT_START, "¡Largó el sprint del {}!", "The {} sprint is under way!") \
  X(D_F1_QUALI_START, "Empezó la clasificación del {}", "{} qualifying has started") \
  X(D_F1_SQ_START, "Empezó la clasificación sprint del {}", "{} sprint qualifying has started") \
  X(D_F1_POLE_FOR, "¡Pole para {}!", "Pole position for {}!") \
  X(D_F1_SPRINT_POLE_FOR, "¡Pole del sprint para {}!", "Sprint pole for {}!") \
  X(D_F1_SEASON_OVER, "Temporada terminada: ESPN todavía no publicó el calendario nuevo", "Season over: ESPN has not published the new calendar yet") \
  X(D_F1_WAITING, "Todavía no se descargó el calendario", "The calendar has not been downloaded yet") \
  X(D_SUMMER, "Hoy empieza el verano: el día más largo del año", "Summer starts today: the longest day of the year") \
  X(D_WINTER, "Hoy empieza el invierno: la noche más larga del año", "Winter starts today: the longest night of the year") \
  X(D_HALLOWEEN, "¡Feliz Halloween!", "Happy Halloween!") \
  X(D_BIRTHDAY, "¡Feliz cumpleaños, {}!", "Happy birthday, {}!") \
  X(D_BIRTHDAY_ANON, "¡Feliz cumpleaños!", "Happy birthday!") \
  X(D_AND, " y ", " and ") \
  X(D_SUNRISE, "Amanecer {}", "Sunrise {}") \
  X(D_SUNSET, "Atardecer {}", "Sunset {}") \
  X(D_MOON_NEW, "Luna nueva", "New moon") \
  X(D_MOON_WAXING_CRESCENT, "Luna creciente", "Waxing crescent") \
  X(D_MOON_FIRST_QUARTER, "Cuarto creciente", "First quarter") \
  X(D_MOON_WAXING_GIBBOUS, "Gibosa creciente", "Waxing gibbous") \
  X(D_MOON_FULL, "Luna llena", "Full moon") \
  X(D_MOON_WANING_GIBBOUS, "Gibosa menguante", "Waning gibbous") \
  X(D_MOON_LAST_QUARTER, "Cuarto menguante", "Last quarter") \
  X(D_MOON_WANING_CRESCENT, "Luna menguante", "Waning crescent") \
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
// Text copied to a String converted for the LED matrix font (UTF-8 -> CP437 bytes).
String forDisplay(const String& utf8);
// Day 1..7 (TimeLib weekday) / month 1..12 names.
inline TextId dayId(int weekday1) { return (TextId)(D_SUN + weekday1 - 1); }
inline TextId monthId(int month1) { return (TextId)(D_JAN + month1 - 1); }
// Language code saved in conf.txt ("es"/"en") <-> Lang
uint8_t langFromCode(const String& code);
