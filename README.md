# Marquee Scroller

A WiFi LED clock built on a Wemos D1 Mini (ESP8266) and a MAX7219 dot matrix display.
It shows the time and, every few minutes, scrolls the local weather, your own message,
news headlines and the progress of your 3D printer. Everything is configured from a web
page served by the clock itself at **http://clock.local**.

![Wiring](images/wiring.svg)

## Features

- **Clock** synced over the Internet with NTP. Pick your time zone from a list of cities;
  daylight saving changes are applied automatically. 12 or 24 hour format, optional
  blinking colon and PM indicator.
- **Weather** from OpenWeatherMap: city, temperature, high/low, condition, humidity, wind
  and pressure (each item can be turned on or off).
- **Weather alerts** from [Open-Meteo](https://open-meteo.com/) (free, no API key): "Rain in
  40 minutes, take an umbrella" (next 2 hours), when the rain stops, thunderstorms and strong
  wind gusts (next 12 hours), and in the evening frost or a sudden temperature change for
  tomorrow. Each alert has a small animated icon in the text (rain falling, lightning, sun,
  wind, a turning snowflake, a thermometer going up or down). The first time an alert shows
  up the clock beeps; after that it keeps showing quietly. Plus tomorrow's forecast
  from 22:00 to midnight and today's from 6:00 to 10:00 (at night only the current weather). Every alert, the summaries, the beep, the flash and the animation
  can be turned on or off (menu → Forecast), and a button shows every alert as a test.
- **Animated icons** in the scrolling text: the current weather (sun, moon, clouds, rain,
  storm, snow, fog), a falling drop before the humidity, wind, a newspaper before each
  headline, a beating heart before your message, the OctoPrint head moving, a warning or
  "no WiFi" sign on errors, and a sleeping moon with "Good night" before night mode turns
  the display off.
- **Weather values as pictures**: a thermometer filled up to the current temperature, a drop
  filled up to the humidity and an arrow pointing where the wind blows. With the weather also
  comes the next sunrise or sunset (OpenWeatherMap) and the moon phase drawn as it looks
  tonight (computed, mirrored in the southern hemisphere); both can be turned off.
- **Clock details**: digits roll like an odometer when they change, a band of light sweeps the
  display on the hour (optional), and night mode fades the clock out and in LED by LED.
- **Special dates** (menu → Fechas): Christmas (a tree with blinking lights and snow), New
  Year (fireworks, "Happy 2027"), Pi Day (π drawn stroke by stroke), the solstices (summer
  sun or winter snow, depending on the hemisphere), Halloween (pumpkin and bats) and up to 8
  birthdays with names (a cake whose candles go out, "Happy birthday, Ana!"). At 00:00 of that
  day and before every text all day long, with the greeting first. Each can be turned off or
  tried from the web page.
- **Start-up animation** that shows what the clock is doing: an LED test with the melody
  (every LED lights up, so a dead one shows), the WiFi arcs while it connects and a check
  mark, then the digits roll like an odometer into the current time once NTP answers.
- **Spanish or English**: one setting switches the web interface, the texts on the display
  (days, months, weather labels, messages) and the weather description. The display shows
  letters without accents (á → a, ñ → n).
- **Custom message** of up to 60 characters added to the scrolling text.
- **News headlines** straight from the RSS feed of a newspaper (optional, no API key):
  a list of 29 newspapers from Argentina, Uruguay, Chile, Mexico, Colombia, Spain, the
  United States, the United Kingdom and international outlets, all tested from the clock.
- **OctoPrint**: file name and progress while printing, plus a progress bar under the
  clock (optional).
- **Night mode**: the display turns off and on at the times you choose (the range may
  cross midnight). Turning it on or off by hand from the web lasts until the next switch.
- **Web interface** at http://clock.local (or the IP shown on boot) to change every setting.
- **Firmware updates over WiFi** (OTA) or from the web page.
- **Wide displays**: with 8 or more modules the clock can also show the temperature or
  the seconds.

## Hardware

| Part | Notes |
|---|---|
| Wemos D1 Mini (ESP8266) | Any D1 Mini clone works. USB-serial chip is a CH340. |
| MAX7219 dot matrix, 4-in-1 (FC-16 style) | 32×8 LEDs. Chain more modules for a wider display. |
| Passive buzzer (optional) | Plays the start-up melody and a beep when boot finishes. |
| USB cable and 5V supply | 1A is plenty for 4 modules at low brightness; use 2A for 8+ modules at high brightness. |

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
- The ESP8266 uses 3.3V logic and the MAX7219 runs at 5V. It works without a level
  shifter in practice; if you see garbage on the display, shorten the wires or add a
  74HCT125.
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

- On macOS and Linux the CH340 USB driver is built in. On Windows, install it from the
  [WCH website](https://www.wch-ic.com/downloads/CH341SER_EXE.html) if the board does not show up.
- `.pio/build/d1_mini/firmware.bin` can also be uploaded from the web interface
  (Inicio → Firmware, with a progress bar; settings are kept).
- Settings are stored in the 1MB LittleFS area of the flash. Updating from firmware 2.16
  or older migrates the old SPIFFS settings automatically on the first boot.

### Compile-time options (`marquee/Settings.h`)

Most settings are managed from the web page. These only change when you recompile:

| Setting | Default | |
|---|---|---|
| `numberOfHorizontalDisplays` | 4 | Number of 8×8 modules in a row |
| `ledRotation` | 3 | Rotation of each module (0-3) |
| `pinCS` | D6 | Matrix CS pin |
| `ENABLE_OTA` / `OTA_Password` | on / none | WiFi firmware updates |
| `WEBSERVER_PORT` | 80 | Web interface port |

The values in `Settings.h` are only the defaults for the first boot. After that the
settings live in the clock; use "Reset Settings" in the web page to go back to them.

## First start

1. **WiFi.** If the clock can't join a known network it opens a hotspot named
   `CLOCK-xxxxxx` and scrolls its name. Connect to it with your phone and choose your WiFi
   network. The hotspot stays open for 3 minutes; then the clock restarts and tries again
   (so after a power cut it reconnects on its own once the router is back).
2. **Web page.** Once connected, the clock scrolls its version, IP address and
   `clock.local`, then rolls into the time. Open http://clock.local in a browser.
3. **Configure** (menu → Configure):
   - **Time Zone**: your city.
   - **OpenWeatherMap API key**: free at [openweathermap.org](https://openweathermap.org/).
     Needed for the weather.
   - **Latitude / Longitude** of your location.
   - Which weather items to show, 12/24 hour clock, brightness, scroll speed, how often
     to refresh the data and to scroll, and the night mode on/off times.
4. **Optional:** News (menu → News: newspaper, period, how many headlines) and
   OctoPrint (menu → OctoPrint: address, port and API key of your server).

### About the news download

The ESP8266 has ~80 KB of RAM and an HTTPS connection takes ~31 KB of it while it is open
(no news site accepts BearSSL's small-buffer mode), so the feed is read a few bytes at a
time and never kept in memory, the connection is closed as soon as the newest headlines
are in, and the clock runs at 160 MHz to halve the TLS work. A download takes 0.3 to 5
seconds (the clock pauses meanwhile, never in the middle of a scroll). When there is not
enough free memory the download is skipped and the previous headlines stay; `/api/status`
shows the numbers of the last download and, after a crash, where it happened
(`last_crash`).

## Web interface

A light, mobile-first page served by the clock itself, in Spanish or English (Ajustes →
Idioma / Settings → Language). Light or dark follows your device, and the ☀️/🌙 button in
the top bar switches it. Nothing is downloaded from the Internet: the small style sheet
comes from the clock and is cached. The tab and button names below are the Spanish ones.

| Tab / button | What it does |
|---|---|
| Inicio | Current weather, active alerts with today / tomorrow, OctoPrint status, news and the action buttons below |
| Ajustes | Language, time zone, 12/24 h, weather items, custom message, night mode, brightness, scroll speed and intervals |
| Pronóstico | Alerts (rain, rain stopping, storm, gusts and their threshold, frost, temperature change), morning / evening summaries, beep and a "try the alerts" button |
| Noticias / OctoPrint | Settings for each integration (the saved OctoPrint password is never shown) |
| Reloj ancho | Wide clock format (only with 8 or more modules) |
| Actualizar datos | Downloads weather and news now |
| Apagar / Encender pantalla | Turns the display off or on until the next night mode switch |
| Reiniciar | Restarts the clock; all settings are kept |
| Firmware | Upload a `firmware.bin` (`/update`) |
| Borrar ajustes | **Erases all settings** (API keys included) and restarts |
| Olvidar WiFi | Erases the WiFi credentials and restarts into the setup hotspot |

Forms and actions use POST: opening an action URL (for example `/restart`) in the browser
just goes back home, so a link preview or a bookmark can't restart or reset the clock.
The footer shows the firmware version, the time until the next data refresh, the WiFi
signal and the free memory.

### Status API

`GET http://clock.local/api/status` returns the state of the clock as JSON, handy for
debugging or for Home Assistant: version, uptime, reason of the last restart, free memory,
WiFi signal, local time and time zone, display state, last weather refresh and errors of
each service. It never includes API keys or passwords.

```bash
curl http://clock.local/api/status
```

**The web interface and OTA updates have no password**: anyone on your local network can
change the settings or install firmware. Keep the clock on a network you trust.

## Credits and license

Based on [Marquee Scroller](https://github.com/Qrome/marquee-scroller) by David Payne
(Qrome) and its contributors. MIT License, see [LICENSE.txt](LICENSE.txt).
