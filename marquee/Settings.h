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

/******************************************************************************
 * Wemos D1 Mini (ESP8266) + MAX7219 4-in-1 dot matrix: parts and wiring in README.md
 ******************************************************************************/
/******************************************************************************
 * NOTE: The settings here are the default settings for the first loading.  
 * After loading you will manage changes to the settings via the Web Interface.  
 * If you want to change settings again in the settings.h, you will need to 
 * erase the file system on the Wemos or use the “Reset Settings” option in 
 * the Web Interface.
 ******************************************************************************/
 
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Updater.h>
#include <StreamString.h>
#include <WiFiManager.h> // --> https://github.com/tzapu/WiFiManager
#include <ESP8266mDNS.h>
#include <ArduinoOTA.h>
#include <LittleFS.h>
#include <SPI.h>
#include <Adafruit_GFX.h> // --> https://github.com/adafruit/Adafruit-GFX-Library
#include <Max72xxPanel.h> // --> https://github.com/markruys/arduino-Max72xxPanel
#include <pgmspace.h>
#include "OpenWeatherMapClient.h"
#include "TimeFormat.h"
#include "NewsClient.h"
#include "NewsSources.h"
#include "OctoPrintClient.h"
#include "ForecastClient.h"

//******************************
// Start Settings
//******************************

String TIME_ZONE = DEFAULT_TIME_ZONE; // Time zone id from TimeFormat.cpp (time comes from NTP) -- managed in the Web Interface
String APIKEY = ""; // Your API Key from http://openweathermap.org/
// Default City Location (use http://openweathermap.org/find to find city ID)
String LATITUDE = "-34.8335";
String LONGITUDE = "-56.1674";
String marqueeMessage = "";
boolean IS_METRIC = true; // false = Imperial and true = Metric
boolean IS_24HOUR = true; // 23:00 millitary 24 hour clock
boolean IS_PM = false; // Show PM indicator on Clock when in AM/PM mode
const int WEBSERVER_PORT = 80; // The port you can access this device on over HTTP
const boolean WEBSERVER_ENABLED = true;  // Device will provide a web interface via http://[ip]:[port]/
int minutesBetweenDataRefresh = 15;  // Time in minutes between data refresh (10 to 60, every 5)
int minutesBetweenScrolling = 15; // Time in minutes between scrolling texts (10 to 60, every 5)
const int MINUTES_MIN = 10, MINUTES_MAX = 60, MINUTES_STEP = 5;  // range of both settings
int displayScrollSpeed = 25; // In milliseconds -- Configurable by the web UI (slow = 35, normal = 25, fast = 15, very fast = 5)
boolean flashOnSeconds = true; // when true the : character in the time will flash on and off as a seconds indicator

// News: headlines from a newspaper's RSS feed (NewsSources.h) -- managed in the Web Interface
boolean NEWS_ENABLED = true;
String NEWS_SOURCE = DEFAULT_NEWS_SOURCE;  // newspaper id from NewsSources.h
int NEWS_HOURS = 3;             // headlines from the last 1, 3, 6, 12 or 24 hours
boolean NEWS_ALL = false;       // false = one headline per scroll, true = all of them in each scroll
boolean NEWS_PREFIX = true;     // show the newspaper name before the headline
boolean NEWS_WIDEN = true;      // nothing in the period: show the latest headlines anyway
String NEWS_EXCLUDE = "";       // comma separated words: headlines containing them are hidden

// Display Settings
// CLK -> D5 (SCK)  
// CS  -> D6 
// DIN -> D7 (MOSI)
const int pinCS = D6; // Attach CS to this pin, DIN to MOSI and CLK to SCK (cf http://arduino.cc/en/Reference/SPI )
int displayIntensity = 1;  //(This can be set from 0 - 15)
const int numberOfHorizontalDisplays = 4; // default 4 for standard 4 x 1 display Max size of 16
const int numberOfVerticalDisplays = 1; // default 1 for a single row height
/* set ledRotation for LED Display panels (3 is default)
0: no rotation
1: 90 degrees clockwise
2: 180 degrees
3: 90 degrees counter clockwise (default)
*/
int ledRotation = 3;

String timeDisplayTurnsOn = "07:30";  // 24 Hour Format HH:MM -- Leave blank for always on. (ie 05:30)
String timeDisplayTurnsOff = "01:30"; // 24 Hour Format HH:MM -- Leave blank for always on. Both must be set to work.

// Forecast alerts and summaries (Open-Meteo, no API key) -- managed in the Web Interface
boolean FORECAST_ENABLED = true;  // turns all of them on or off
boolean ALERT_RAIN = true;        // "Rain in 40 minutes, take an umbrella" (next 2 hours)
boolean ALERT_RAIN_STOP = true;   // "Rain stops in 30 minutes"
boolean ALERT_STORM = true;       // thunderstorm in the next 12 hours
boolean ALERT_WIND = true;        // gusts of at least ALERT_WIND_KMH in the next 12 hours
int ALERT_WIND_KMH = 60;
boolean ALERT_FROST = true;       // tomorrow's low at or below 2°C (from 18:00)
boolean ALERT_CHANGE = true;      // tomorrow 6°C colder or warmer than today (from 18:00)
boolean SUMMARY_TOMORROW = true;  // tomorrow's forecast from 22:00
boolean SUMMARY_TODAY = true;     // today's forecast from 6:00 to 10:00
boolean ALERT_BEEP = true;        // beep the first time an alert shows up

// Special dates (celebrations.ino) -- turned on/off in the Web Interface
const uint8_t CEL_XMAS = 0, CEL_NEW_YEAR = 1, CEL_PI = 2, CEL_SOLSTICE = 3, CEL_HALLOWEEN = 4, CEL_BIRTHDAY = 5, CEL_COUNT = 6;
boolean CELEBRATE_XMAS = true;       // December 25: tree with lights and snow
boolean CELEBRATE_NEW_YEAR = true;   // January 1: fireworks
boolean CELEBRATE_PI = true;         // March 14: π
boolean CELEBRATE_SOLSTICE = true;   // June 21 / December 21: start of summer or winter
boolean CELEBRATE_HALLOWEEN = true;  // October 31: pumpkin and bats
boolean CELEBRATE_BIRTHDAYS = true;  // the birthdays of the list below
// Birthdays (web: Fechas): day, month and name
#define BIRTHDAY_MAX 8
struct Birthday {
  uint8_t day;
  uint8_t month;
  String name;
};
Birthday birthdays[BIRTHDAY_MAX];
uint8_t birthdayCount = 0;

// Football: the matches of one team, from ESPN (football.ino, FootballClient) -- managed in the Web Interface
boolean FOOTBALL_ENABLED = false;    // turns everything about football on or off
String FOOTBALL_LEAGUE = "arg.1";    // league of the team picker (FB_LEAGUES in FootballClient.h)
uint32_t FOOTBALL_TEAM_ID = 0;       // ESPN team id (5 = Boca Juniors); 0 = none chosen
String FOOTBALL_TEAM_NAME = "";      // its name, as ESPN gives it ("Boca Juniors")
boolean FOOTBALL_KICKOFF = true;     // match event: kick-off
boolean FOOTBALL_HALFTIME = true;    // match event: half time, with the score
boolean FOOTBALL_FINAL = true;       // match event: final score (and the animation when the team won)
boolean FOOTBALL_GOALS = true;       // match event: goals (animation for the team's own goals)
boolean FOOTBALL_NEXT = true;        // next match (today / tomorrow) in the scrolling text
boolean FOOTBALL_RESULT = true;      // result of today's match in the scrolling text, the rest of the day
boolean FOOTBALL_BEEP = true;        // beep with each match event

// Formula 1: the race weekends, from ESPN (f1.ino, F1Client) -- managed in the Web Interface
boolean F1_ENABLED = false;      // turns everything about Formula 1 on or off
uint32_t F1_DRIVER_ID = 0;       // ESPN id of the driver followed (5823 = Franco Colapinto); 0 = none
String F1_DRIVER_NAME = "";      // its name, as ESPN gives it ("Franco Colapinto")
boolean F1_START = true;         // event: the start of the race and the sprint (lights) and of qualifying
boolean F1_POLE = true;          // event: pole position, with the top 3
boolean F1_WINNER = true;        // event: the winner, with the podium and the checkered flag
boolean F1_FOLLOW_SPRINT = true;       // the sprint and its qualifying are followed too
boolean F1_NEXT = true;          // next sessions (the week of the race) in the scrolling text
boolean F1_COUNTDOWN = true;     // "Race in 25 minutes" in the last hour
boolean F1_RESULT = true;        // pole and winners of the day in the scrolling text, until midnight
boolean F1_BEEP = true;          // beep with each event

// OctoPrint Monitoring -- Monitor your 3D printer OctoPrint Server
boolean OCTOPRINT_ENABLED = false;
boolean OCTOPRINT_PROGRESS = true;
String OctoPrintApiKey = "";  // ApiKey from your User Account on OctoPrint
String OctoPrintServer = "";  // IP or Address of your OctoPrint Server (DO NOT include http://)
int OctoPrintPort = 80;       // the port you are running your OctoPrint server on (usually 80);
String OctoAuthUser = "";     // only used if you have haproxy or basic athentintication turned on (not default)
String OctoAuthPass = "";     // only used with haproxy or basic auth (only needed if you must authenticate)


boolean ENABLE_OTA = true;    // this will allow you to load firmware to the device over WiFi (see OTA for ESP8266)
String OTA_Password = "";     // Set an OTA password here -- leave blank if you don't want to be prompted for password

//******************************
// End Settings
//******************************
