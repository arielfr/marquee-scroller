# Marquee Scroller

A WiFi LED clock built on a Wemos D1 Mini (ESP8266) and a MAX7219 dot matrix display.
It shows the time and, every few minutes, scrolls the weather, forecast alerts, the
matches of your football team, the Formula 1 weekends, news headlines, your own message and the progress of your 3D printer, with small animated icons.
Everything is configured from a web page served by the clock itself at
**http://clock.local**, in Spanish or English.

![Wiring](images/wiring.svg)

## What it does

### The clock

- **Time from the Internet** (NTP). Pick your city from a list of time zones; daylight saving
  changes are applied automatically. 12 or 24 hour format (`07:05`), optional blinking colon
  and PM dot.
- **Digits roll like an odometer** when they change.
- **A band of light sweeps the display on the hour** (can be turned off).
- **Night mode**: the display turns off and on at the times you choose (the range may cross
  midnight). It says "Good night" with a sleeping moon and fades the clock out LED by LED;
  in the morning the clock fades in. Turning it on or off by hand from the web lasts until
  the next switch. If the clock starts during night mode it stays on 5 minutes first.
- **Wide displays**: with 8 or more modules the clock can also show the temperature or the
  seconds.

### The scrolling text

Every few minutes ("Text every (min)": 10 to 60) a text goes by in five parts, always in
this order: **Clima → Noticias → Fútbol → F1 → 3D** (OctoPrint). Two sweeps of light
over the clock announce it (on the hour, the hour's sweep is one of them). Before each part, the line of light crosses the display and
leaves the part's name behind; the name stays a moment (a name wider than the display
slides to show its end) and a second sweep takes it away. A part with nothing to say is skipped, name and all.

After the clock starts, the first text waits until every source had its first download:
weather, forecast and news, football, Formula 1 and OctoPrint. A source that failed is left
out of that text and tried again later; without WiFi or NTP the text goes anyway after 3
minutes. From then on "Text every (min)" decides when the text goes by, and "Data every
(min)" (also 10 to 60) when the weather, forecast and news are downloaded again.

Each item can be turned on or off, and most have an animated icon. Items without a part in
brackets are weather (Clima):

| Item (part) | Example | Icon |
|---|---|---|
| Special date, that day only (Clima) | "¡Feliz Navidad!" | Tree, fireworks, π, sun / snow, pumpkin, cake |
| Forecast alerts (Clima) | "Lluvia en 40 minutos, llevá paraguas" | Rain, sun, storm, wind, snowflake, thermometer |
| Today / tomorrow (Clima) | "Mañana: nublado, 16/29°C" (22:00 to midnight; today's from 6 to 10) | — |
| Date | "Viernes 4 Dic" | — |
| City | "Montevideo" | — |
| Temperature | "17C" | Thermometer filled up to the temperature |
| High / low | "Máx/Mín:25/13C" | — |
| Condition | "cielo claro" | Sun, moon, clouds, rain, storm, snow or fog, as it is now |
| Humidity | "Humedad: 44%" | Drop filled up to the humidity |
| Wind | "Viento: SE @ 15 kph" | Arrow pointing where the wind blows |
| Pressure | "Presión: 1022mb" | — |
| Sunrise or sunset | "Atardecer 19:45" (only the next one) | Sun rising or setting over the horizon |
| Moon phase | "Luna menguante" | The moon as it looks tonight (mirrored in the southern hemisphere) |
| Your message (Clima) | up to 60 characters | Beating heart |
| News (Noticias) | "Infobae: …" | Newspaper being written |
| Football (Fútbol) | "Rosario Central 0-1 Boca 23'", "Boca ganó 2-1 a Rosario Central", "Hoy 22:00: Rosario Central vs Boca" | Rolling ball |
| Formula 1 (F1) | "Pole: Hadjar (2° Antonelli, 3° Russell) - Colapinto 13°", "GP de Abu Dabi: Carrera mañana 10:00, larga desde la pole Hadjar", "Carrera en curso, vuelta 34: 1° Norris…", "Ganó Norris el GP de Abu Dabi (2° Verstappen, 3° Hadjar)" | Waving checkered flag |
| OctoPrint (3D), while printing | "benchy.gcode (42%)" | Print head moving |

The display shows letters without accents (á → a, ñ → n). Errors scroll with a warning
sign, or a "no WiFi" sign when the connection is down.

### Forecast alerts

From [Open-Meteo](https://open-meteo.com/) (free, no API key), for the latitude and longitude
in the settings, downloaded together with the weather:

- **Rain** in the next 2 hours: "Rain in 40 minutes, take an umbrella" (counts down between
  downloads; only when the rain probability of that hour is 40% or more).
- **Rain stopping**: "Rain stops in 30 minutes".
- **Thunderstorm** and **wind gusts** (threshold 40 to 90 km/h) in the next 12 hours.
- From 18:00: **frost** tomorrow (low of 2°C or less) or a **sudden temperature change**
  (6°C or more).

The first time an alert shows up the clock beeps; after that it keeps showing quietly on
every scroll. It counts as new again once it has been gone for an hour.

### Football

Follows one team of Argentina, Spain or England (first and second division), in every
competition it plays: league, cups and friendlies. The data comes from ESPN's public site
API (`site.api.espn.com`): no API key, plain HTTP. It is not an official API: if ESPN changes
it, the clock simply shows nothing new and the Fútbol page shows the error.

- **Match events**, each with its own switch: kick-off, goals ("¡Gol de Boca! Merentiel 23'
  - Rosario Central 0-1 Boca", with a goal animation for your team's goals), half time with
  the score, and the final score (with extra time or penalties when there were any). When
  your team wins, a victory animation plays first. A suspended match is said too. Each event
  beeps (two short notes) and plays as soon as no text is scrolling.
- **In the scrolling text:** the live score with the minute, the next match when it is today
  or tomorrow ("Hoy 22:00: Rosario Central vs Boca (Argentine LPF)"), and today's result
  until midnight ("Boca ganó 2-1 a Rosario Central").

How it works: the next matches of the team are downloaded at start, every 3 hours, when the
team changes and after each match (only the first two are read: ~20-30 KB of an answer that
can be 250 KB). From 5 minutes before kick-off the match is asked about every minute (~8 KB)
until it ends; each answer is compared with the previous one to find what is new. ESPN is
never asked while a text is scrolling, so an event can show up to a scroll later. After a
restart the first answer is only the starting point, so nothing old is announced; the id of
today's match is kept in `/fb.txt` so its result comes back after a power cut. At night the
match is followed quietly.

### Formula 1

Follows the race weekends of the season: qualifying and the race, and the sprint and its
qualifying on the weekends that have one (a switch turns those off). Optionally one driver too,
so you see where they qualified and finished even off the podium. The data comes from the same
ESPN API as the football: no API key, plain HTTP, not official. Times are shown in the
clock's time zone.

- **Events**, each with its own switch: the start of the race and of the sprint (the five
  start lights come on and go out, and a car races across the display: "¡Largó el GP de Abu
  Dabi!"), the start of qualifying, pole position with the top 3 ("¡Pole para Hadjar! 2°
  Antonelli, 3° Russell - Colapinto 13°"), and the winner with the podium, after a waving
  checkered flag. When your driver takes pole the flag waves for the pole too. Each event
  beeps (three short notes) and plays as soon as no text is scrolling.
- **In the scrolling text:** the session being driven with the lap, the top 3 and your driver;
  the pole and the winners of the day, until midnight (like a football result); and, in the
  week of the race, the next session and the race ("GP de Abu Dabi: Clasificación hoy 11:00 -
  Carrera mañana 10:00"; on race day "Carrera hoy 10:00, larga desde la pole Hadjar"), with a
  countdown in the last hour ("Carrera en 25 minutos").

How it works: the season's calendar (~6 KB, the start of ESPN's scoreboard) is downloaded at
start and every 12 hours; it says which Grand Prix comes next. That weekend (~40 KB, read as
it streams in, ~0.5 KB kept) is downloaded every 3 hours, and from 5 minutes before each
session every 90 seconds until the session is over (given up after 4 hours). ESPN gives no end
time: a session ends when the clock sees it over (after a restart the end is guessed from the
start). Each answer is compared with the previous one, so after a restart nothing old is
announced. The weekend stays until midnight of race day, then the next one is followed; when
the season is over ESPN keeps the old calendar until it publishes the new one, and the clock
shows nothing until then. The lap comes from ESPN's `status.period`: after a race it is the
number of laps driven, so during the race it should be the current lap (not checked during a
live race yet; the lap is left out when ESPN sends none).

### Special dates

| Date | Animation | Greeting |
|---|---|---|
| December 25 | A tree that grows, blinking lights, a star and snow | "¡Feliz Navidad!" |
| January 1 | Fireworks | "¡Feliz 2027!" |
| March 14 | π drawn stroke by stroke | "¡Feliz Día de π! π = 3,14159265358979" |
| June 21 / December 21 | A big summer sun or a winter snowfall, depending on the hemisphere | "Hoy empieza el verano: el día más largo del año" |
| October 31 | A pumpkin with blinking eyes and bats | "¡Feliz Halloween!" |
| Birthdays (up to 8, with names) | A cake whose candles go out | "¡Feliz cumpleaños, Ana!" |

At 00:00 of that day the animation plays with the greeting, and all day long it comes back
before every text. Two dates on one day play both.

### Start-up

The start-up shows what the clock is doing: an LED test with the melody (a line sweeps the
display and every LED lights up, so a dead one shows), the WiFi arcs while it connects and a
check mark, the version, IP address and `clock.local`, then "--:--" until the time arrives
from the Internet and the digits roll into the current time.

## Hardware

| Part | Notes |
|---|---|
| Wemos D1 Mini (ESP8266) | Any D1 Mini clone works. USB-serial chip is a CH340. |
| MAX7219 dot matrix, 4-in-1 (FC-16 style) | 32×8 LEDs. Chain more modules for a wider display. |
| Passive buzzer (optional) | Start-up melody, the beep of new alerts and of the end of the start-up. |
| USB cable and 5V supply | 2A recommended. A weak supply makes the 5V sag with many LEDs on and the MAX7219 chips reset (black display); the clock reconfigures them every minute, but a good supply avoids it. |

## Wiring

| Matrix (IN side) | D1 Mini | ESP8266 GPIO | Notes |
|---|---|---|---|
| VCC | 5V | — | Comes straight from USB |
| GND | G | — | |
| DIN | D7 | GPIO13 | Hardware SPI MOSI |
| CS | D6 | GPIO12 | `pinCS` in `Settings.h` |
| CLK | D5 | GPIO14 | Hardware SPI SCK |

| Buzzer (optional) | D1 Mini |
|---|---|
| + | D2 (GPIO4) |
| − | G |

- Connect to the **IN** end of the matrix. To make it wider, connect the OUT pins of the
  last module to the IN pins of the next one and set `numberOfHorizontalDisplays` in
  `Settings.h`.
- The buzzer must be **passive** (the firmware drives it with `tone()`).
- The ESP8266 uses 3.3V logic and the MAX7219 runs at 5V. It works without a level shifter
  in practice; if you see garbage on the display, shorten the wires or add a 74HCT125.
- If the text is rotated or mirrored, change `ledRotation` in `Settings.h`.

## Building and flashing

The project uses [PlatformIO](https://platformio.org/). `platformio.ini` pins the ESP8266
core (3.1.2) and every library, so builds are reproducible. Firmware binaries are not
committed: build them from source.

```bash
pio run                     # compile (output: .pio/build/d1_mini/firmware.bin)
pio run -t upload           # flash over USB
pio run -e ota -t upload    # flash over WiFi (OTA) to clock.local
pio device monitor          # serial monitor at 115200
```

- If `clock.local` does not resolve on your computer, flash by IP:
  `pio run -e ota -t upload --upload-port 192.168.x.x`.
- On macOS and Linux the CH340 USB driver is built in. On Windows, install it from the
  [WCH website](https://www.wch-ic.com/downloads/CH341SER_EXE.html) if the board does not show up.
- `.pio/build/d1_mini/firmware.bin` can also be uploaded from the web page (Inicio →
  Firmware, with a progress bar). Settings are kept.
- Settings are stored in the 1MB LittleFS area of the flash. Updating from firmware 2.16 or
  older migrates the old SPIFFS settings automatically on the first boot.

### Compile-time options (`marquee/Settings.h`)

Most settings are managed from the web page. These only change when you recompile:

| Setting | Default | |
|---|---|---|
| `numberOfHorizontalDisplays` | 4 | Number of 8×8 modules in a row |
| `ledRotation` | 3 | Rotation of each module (0-3) |
| `pinCS` | D6 | Matrix CS pin |
| `ENABLE_OTA` / `OTA_Password` | on / none | WiFi firmware updates |
| `WEBSERVER_PORT` | 80 | Web interface port |

The other values in `Settings.h` are only the defaults for the first boot. After that the
settings live in the clock; "Borrar ajustes" in the web page goes back to them.

## First start

1. **WiFi.** If the clock can't join a known network it opens a hotspot named
   `CLOCK-xxxxxx` and scrolls its name. Connect to it with your phone and choose your WiFi
   network. The hotspot stays open for 3 minutes; then the clock restarts and tries again
   (so after a power cut it reconnects on its own once the router is back).
2. **Web page.** Once connected, the clock scrolls its IP address and `clock.local`. Open
   http://clock.local in a browser.
3. **Ajustes → General (Settings → General):** language, time zone, the
   [OpenWeatherMap](https://openweathermap.org/) API key (free; needed for the weather),
   latitude and longitude, and what to show.
4. **Optional:** forecast alerts (Pronóstico), special dates and birthdays (Fechas), your
   football team (Fútbol), Formula 1 and a driver to follow (Fórmula 1), a newspaper
   (Noticias) and your OctoPrint server.

## Web interface

A light, mobile-first page served by the clock itself, in Spanish or English. Light or dark
follows your device, and the ☀️/🌙 button in the top bar switches it. Nothing is downloaded
from the Internet: the small style sheet comes from the clock and is cached. The names below
are the Spanish ones.

The top bar has **Inicio** and an **Ajustes** menu with one entry per settings page, each with
its icon (⚙️ General, 🌦️ Pronóstico, 🎂 Fechas, ⚽ Fútbol, 🏁 Fórmula 1, 📰 Noticias, 🖨️ OctoPrint, and
🕰️ Reloj ancho on wide displays). The menu works without JavaScript; a click outside or Esc
closes it.

| Page | What it has |
|---|---|
| Inicio | Current weather with sunrise, sunset and moon; forecast alerts with today / tomorrow; your football team (next match, live score, today's result); the Formula 1 weekend (one line per session: time, live positions or result); OctoPrint status; news; and the buttons below |
| General | Language; time zone, 12/24 h, blinking colon, sweep on the hour; OpenWeatherMap key, location, units and which weather items to show (sun and moon included); custom message, night mode times, brightness, scroll speed and how often to refresh and to scroll |
| Pronóstico | A main switch, one switch and a "Probar" (try) button for each alert, the gust threshold, the today / tomorrow summaries, the beep, and "Probar todas las alertas" |
| Fechas | One switch and a "Probar" button for each special date, and the birthday list (day/month and name) |
| Fútbol | A main switch; the league and the team (the list of teams comes from ESPN); a switch and a "Probar" button for each match event (kick-off, half time, final, goals); next matches and today's result in the text; the beep |
| Fórmula 1 | A main switch; the driver to follow (the drivers of the next race, from ESPN); a switch and a "Probar" button for the start, the pole and the winner; the sprint; the beep; next sessions, countdown and the results of the day in the text |
| Noticias | Newspaper, period, one headline per scroll or all of them, words to hide (the 5 newest headlines are kept) |
| OctoPrint | Address, port and API key of your server (the saved password is never shown) |
| Reloj ancho | Wide clock format (only with 8 or more modules) |

| Button (Inicio) | What it does |
|---|---|
| Actualizar datos | Downloads weather, forecast and news now |
| Apagar / Encender pantalla | Turns the display off or on until the next night mode switch |
| Reiniciar | Restarts the clock; all settings are kept |
| Firmware | Upload a `firmware.bin` (`/update`) |
| Borrar ajustes | **Erases all settings** (API keys and birthdays included) and restarts |
| Olvidar WiFi | Erases the WiFi credentials and restarts into the setup hotspot |

Forms and actions use POST: opening an action URL (for example `/restart`) in the browser
just goes back home, so a link preview or a bookmark can't restart or reset the clock. The
footer shows the firmware version, the time until the next data refresh, the WiFi signal and
the free memory.

### Status API

`GET http://clock.local/api/status` returns the state of the clock as JSON, handy for
debugging or for Home Assistant. It never includes API keys or passwords.

| Key | What it has |
|---|---|
| `version`, `uptime_s`, `reset_reason`, `last_crash` | Firmware and restarts (after a crash, where it happened) |
| `memory` | Free heap, largest free block, fragmentation |
| `wifi` | Network, IP, signal |
| `clock` | Synced or not, local time, time zone |
| `display` | `on` (what the clock sends to the LEDs: the chips can't be read back), `night_mode_now`, `matrix_refreshes`, brightness, scrolling, night mode times |
| `weather` | City, temperature, description, last refresh, error |
| `forecast` | Active alerts, today / tomorrow, the rain of the next 2.5 hours, error |
| `news` | Newspaper, headlines and the numbers of the last download |
| `football` | Team, the followed match (state, minute, score, goals), the next matches, today's result, next request, error |
| `f1` | Driver, the next Grands Prix of the calendar, the weekend followed (each session: start, state, lap, top 3, your driver's position, when it ended), next request, error |
| `octoprint` | State and progress |

```bash
curl http://clock.local/api/status
```

**The web interface and OTA updates have no password**: anyone on your local network can
change the settings or install firmware. Keep the clock on a network you trust.

## How it works

### Memory

The ESP8266 has ~80 KB of RAM and the clock keeps about 32 KB free. Texts, icons and the
web page live in flash and pages are sent in small pieces, never whole. The news is the
tight part: an HTTPS connection takes ~31 KB while it is open (no news site accepts
BearSSL's small-buffer mode), so the feed is read a few bytes at a time and never kept in
memory, the connection is closed as soon as the newest headlines are in, and the clock runs
at 160 MHz to halve the TLS work. A download takes 0.3 to 5 seconds (never in the middle of
a scroll). When there is not enough free memory it is skipped and the previous headlines
stay. Weather, forecast, football and Formula 1 use plain HTTP and take little (a football or
Formula 1 request needs ~2.5 KB while it runs).

### Source files (`marquee/`)

| File | |
|---|---|
| `marquee.ino` | Setup, main loop, clock drawing, the scroll engine, night mode, settings file |
| `text.ino`, `ScrollText.h` | The scrolling text: its parts and their order (the `SOURCES` table), the separator, the first text after boot. To add a source: a text function, a first-load function, a title (`D_SEC_xxx`) and one row in `SOURCES` |
| `boot.ino` | Start-up animation |
| `web.ino` | Web pages, forms, actions and the status API |
| `alerts.ino` | Forecast alerts and summaries, the beep of new alerts |
| `sky.ino` | Sunrise / sunset and the moon phase |
| `celebrations.ino` | Special dates, their animations and the birthdays |
| `football.ino`, `footballfx.ino` | Football: when to ask ESPN, match events, texts; the goal and victory animations |
| `f1.ino`, `f1fx.ino` | Formula 1: which weekend, when to ask ESPN, events, texts; the start lights and checkered flag animations |
| `icons.ino`, `Icons.h` | The animated 11×8 icons of the scrolling text |
| `OpenWeatherMapClient`, `ForecastClient`, `FootballClient`, `F1Client`, `NewsClient`, `OctoPrintClient` | One client per service |
| `EspnJson`, `EspnFetch.cpp` | Reading ESPN's answers as they stream in (shared by football and Formula 1) |
| `TimeFormat` | NTP time and the time zone list |
| `I18n` | Every text in Spanish and English; the conversion of text for the LED font |
| `HtmlWriter.h`, `WebStyle.h` | Page streaming and the style sheet |
| `NewsSources.h` | The newspapers and their RSS feeds |
| `Settings.h` | Defaults and compile-time options |

## Credits and license

Based on [Marquee Scroller](https://github.com/Qrome/marquee-scroller) by David Payne
(Qrome) and its contributors. MIT License, see [LICENSE.txt](LICENSE.txt).
