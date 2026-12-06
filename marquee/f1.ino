/**********************************************
  Formula 1: the race weekends (ESPN, see F1Client.h) on the display.

  - The calendar is downloaded once the clock is set, when the settings change and every
    12 hours. The weekend followed is the first GP of the calendar that is not over; a GP
    whose race was today stays until midnight, so its results keep showing.
  - The weekend (its sessions: sprint qualifying, sprint, qualifying and race) is downloaded
    every 3 hours, and from 5 minutes before each session every 90 s until it is over (given
    up 4 hours after its start). ESPN gives no end time: a session ends when it is seen over.
  - Each answer is compared with the previous one: a session starting (lights for the race and
    the sprint) and ending (pole, winner with the checkered flag) are announced, each behind
    its switch, only while the display is on. The first answer after a start-up or a change
    of settings is only the starting point: nothing old is announced.
  - The scrolling text gets: the session being driven (leader, lap, the followed driver), the
    pole and the winners of the day until midnight, and the next sessions in the week of the
    race (today / tomorrow / the day, a countdown in the last hour).
  - The sprint (and its qualifying) is followed only when F1_FOLLOW_SPRINT is on.
  Requests happen one per pass of loop(), never in the same pass as another download, never
  while a text scrolls, and at least 5 s apart. Nothing is saved: after a restart the weekend
  is downloaded again (times of the sessions that already ended are guessed).
***********************************************/

const uint32_t F1_CALENDAR_EVERY_S = 12 * 3600UL;  // calendar again after a good download
const uint32_t F1_WEEKEND_EVERY_S = 3 * 3600UL;    // weekend again (the times may change)
const uint32_t F1_RETRY_S = 15 * 60UL;             // ... after a failed download
const uint32_t F1_POLL_EVERY_S = 90;               // weekend while a session may be driven
const uint32_t F1_EARLY_S = 5 * 60UL;              // polling starts this long before a session
const uint32_t F1_GIVE_UP_S = 4 * 3600UL;          // still not over this long after its start: stop
const uint32_t F1_LIVE_STALE_S = 10 * 60UL;        // live positions older than this are not shown
const uint32_t F1_WEEK_S = 7 * 86400UL;            // next GP shown when its race is this close
const uint32_t F1_COUNTDOWN_S = 3600;              // "Race in 25 minutes" in the last hour
const unsigned long F1_GAP_MS = 5000;              // at least this long between two requests
// How long a session lasts, to guess when it ended when nobody saw it (after a restart)
static const uint16_t F1_LENGTH_MIN[F1_KINDS] = {45, 60, 60, 120};

// What plays before the text of an announcement
const uint8_t F1_ANIM_NONE = 0, F1_ANIM_LIGHTS = 1, F1_ANIM_FLAG = 2;
#define F1_QUEUE 3  // announcements waiting for the end of a scroll (the oldest is dropped)

F1Client f1Client;

F1Weekend f1Wk;                  // the weekend followed (~0.4 KB); id 0 = none
uint32_t f1Ended[F1_KINDS];      // UTC epoch each session was seen over (or guessed); 0 = not over
boolean f1Baseline = false;      // f1Wk holds the last state seen: the next answer is compared with it
uint32_t f1WkAt = 0;             // UTC epoch of the last good download of the weekend
uint32_t f1WkDue = 0;            // next download of the weekend (0 = right away)
uint32_t f1CalendarDue = 0;      // next download of the calendar (0 = right away)
uint32_t f1Driver = 0;           // driver the positions of f1Wk belong to
uint32_t f1DoneGp = 0;           // GP whose race day is over: the calendar may still list it
unsigned long f1LastRequestMs = 0;
boolean f1Requested = false;

uint8_t f1QueueAnim[F1_QUEUE];
String f1QueueText[F1_QUEUE];
uint8_t f1QueueCount = 0;
int8_t f1Try = -1;  // "Try" button of the web page (0..3), played as soon as possible

//************************************************************
// Names
//************************************************************

// Names of the Grands Prix by ESPN circuit id: "id|Spanish|English" (the country or the city,
// as each GP is called). A circuit that is not listed is named after its city.
static const char F1_GP_NAMES[] PROGMEM =
  "601|Australia|Australian\n"
  "619|China|Chinese\n"
  "618|Japón|Japanese\n"
  "603|Baréin|Bahrain\n"
  "4069|Arabia Saudita|Saudi Arabian\n"
  "4243|Miami|Miami\n"
  "608|Canadá|Canadian\n"
  "606|Mónaco|Monaco\n"
  "5826|Barcelona|Barcelona\n"
  "779|Austria|Austrian\n"
  "611|Gran Bretaña|British\n"
  "616|Bélgica|Belgian\n"
  "613|Hungría|Hungarian\n"
  "1102|Países Bajos|Dutch\n"
  "615|Italia|Italian\n"
  "605|España|Spanish\n"
  "607|Azerbaiyán|Azerbaijan\n"
  "602|Malasia|Malaysian\n"
  "740|Singapur|Singapore\n"
  "609|Estados Unidos|United States\n"
  "782|Ciudad de México|Mexico City\n"
  "617|São Paulo|São Paulo\n"
  "4250|Las Vegas|Las Vegas\n"
  "4211|Qatar|Qatar\n"
  "744|Abu Dabi|Abu Dhabi\n";

// "GP de Abu Dabi" / "Abu Dhabi GP"
String f1GpName() {
  String place;
  char id[8];
  snprintf_P(id, sizeof(id), PSTR("%u|"), f1Wk.circuitId);
  size_t idLen = strlen(id);
  PGM_P line = F1_GP_NAMES;
  while (f1Wk.circuitId != 0 && pgm_read_byte(line)) {
    if (strncmp_P(id, line, idLen) == 0) {
      PGM_P p = line + idLen;
      if (uiLang == LANG_EN) {  // the second name
        while (pgm_read_byte(p) != '|') p++;
        p++;
      }
      while (pgm_read_byte(p) && pgm_read_byte(p) != '|' && pgm_read_byte(p) != '\n') {
        place += (char)pgm_read_byte(p++);
      }
      break;
    }
    while (pgm_read_byte(line) && pgm_read_byte(line) != '\n') line++;
    if (pgm_read_byte(line)) line++;
  }
  if (place == "") {
    place = f1Wk.city[0] ? f1Wk.city : f1Wk.espnName;
  }
  return fillText(D_F1_GP, place);
}

// "Clasificación", "Carrera", "Clasificación sprint", "Sprint"
const __FlashStringHelper* f1SessionName(uint8_t kind) {
  static const TextId NAMES[F1_KINDS] = {D_F1_S_SQ, D_F1_S_SPRINT, D_F1_S_QUALI, D_F1_S_RACE};
  return TF(NAMES[kind]);
}

// "1°" / "P1"
String f1Pos(uint8_t pos) {
  return uiLang == LANG_EN ? String(F("P")) + pos : String(pos) + F("°");
}

// "1° Norris, 2° Verstappen, 3° Hadjar" (from P1, or from P2: first = 1)
String f1Podium(const F1Session& s, int first) {
  String text;
  for (int i = first; i < F1_TOP; i++) {
    if (!s.top[i][0]) {
      continue;
    }
    if (text.length()) {
      text += F(", ");
    }
    text += f1Pos(i + 1);
    text += ' ';
    text += s.top[i];
  }
  return text;
}

// Surname of the followed driver ("" = none): ESPN's when it is in the weekend, else the
// last word of the name saved with the settings.
String f1DriverSurname() {
  if (F1_DRIVER_ID == 0) {
    return "";
  }
  if (f1Wk.driverName[0] && f1Driver == F1_DRIVER_ID) {
    return f1Wk.driverName;
  }
  int space = F1_DRIVER_NAME.lastIndexOf(' ');
  return space >= 0 ? F1_DRIVER_NAME.substring(space + 1) : F1_DRIVER_NAME;
}

// " - Colapinto 9°" after a session with the followed driver in it ("" when it is not, or
// when it is on the podium already shown).
String f1DriverPart(const F1Session& s, int shownTop) {
  if (F1_DRIVER_ID == 0 || f1Driver != F1_DRIVER_ID || s.driverPos == 0 || s.driverPos <= shownTop) {
    return "";
  }
  String text = F(" - ");
  text += f1DriverSurname();
  text += ' ';
  text += f1Pos(s.driverPos);
  return text;
}

// "6/12" or "12/6"
String f1DayMonth(const struct tm& local) {
  String s;
  s += uiLang == LANG_EN ? local.tm_mon + 1 : local.tm_mday;
  s += '/';
  s += uiLang == LANG_EN ? local.tm_mday : local.tm_mon + 1;
  return s;
}

// "domingo 6/12 10:00" / "Sunday 12/6 10 AM"
String f1DateText(uint32_t utc) {
  time_t t = utc;
  struct tm local;
  localtime_r(&t, &local);
  String s = TF(dayId(local.tm_wday + 1));
  if (uiLang == LANG_ES && s.length() > 0) {
    s.setCharAt(0, tolower(s.charAt(0)));  // the day names are ASCII at their start
  }
  s += ' ';
  s += f1DayMonth(local);
  s += ' ';
  s += timeOfDay(utc);
  return s;
}

//************************************************************
// State
//************************************************************

// The session is followed: present in the weekend and, for the sprint ones, F1_SPRINT on.
boolean f1Followed(uint8_t kind) {
  if (f1Wk.id == 0 || f1Wk.session[kind].state == F1_ABSENT) {
    return false;
  }
  return F1_FOLLOW_SPRINT || (kind != F1_SPRINT && kind != F1_SPRINT_QUALI);
}

boolean f1Over(uint8_t kind) {
  return f1Wk.session[kind].state == F1_POST;
}

// The session ended today (local day) with a result: what the text tells until midnight.
boolean f1EndedToday(uint8_t kind, uint32_t now) {
  const F1Session& s = f1Wk.session[kind];
  return f1Followed(kind) && s.state == F1_POST && s.completed && s.top[0][0] && f1Ended[kind] != 0 &&
         fbDayKey(f1Ended[kind]) == fbDayKey(now);
}

// The live positions can be shown: the session is being driven and the last answer is recent.
boolean f1Live(uint8_t kind, uint32_t now) {
  return f1Followed(kind) && f1Wk.session[kind].state == F1_IN && f1WkAt != 0 && now - f1WkAt < F1_LIVE_STALE_S;
}

// A session that has not started and still may: one that ESPN leaves "scheduled" for hours
// after its time (cancelled) is not waited for any more.
boolean f1Pending(uint8_t kind, uint32_t now) {
  const F1Session& s = f1Wk.session[kind];
  return s.state == F1_PRE && now <= s.start + F1_GIVE_UP_S;
}

// The next session to be driven (F1_KINDS = none): the first one by start time that has not
// started.
uint8_t f1NextSession(uint32_t now) {
  uint8_t next = F1_KINDS;
  for (uint8_t k = 0; k < F1_KINDS; k++) {
    if (f1Followed(k) && f1Pending(k, now) &&
        (next == F1_KINDS || f1Wk.session[k].start < f1Wk.session[next].start)) {
      next = k;
    }
  }
  return next;
}

void f1ClearQueue() {
  for (int i = 0; i < F1_QUEUE; i++) {
    f1QueueText[i] = String();
  }
  f1QueueCount = 0;
}

// Starts again with another weekend (or none: eventId 0).
void f1SetWeekend(uint32_t eventId) {
  memset((void*)&f1Wk, 0, sizeof(f1Wk));
  f1Wk.id = eventId;
  for (int k = 0; k < F1_KINDS; k++) {
    f1Ended[k] = 0;
  }
  f1Baseline = false;
  f1WkAt = 0;
  f1WkDue = 0;
  Serial.printf_P(PSTR("[f1] following GP %u\n"), eventId);
}

// Picks the weekend to follow from the calendar kept by the client (no request): the first
// GP that is not over, where a GP whose race ended today stays until midnight.
void f1SelectWeekend(uint32_t now) {
  if (f1Client.calendarUpdated() == 0) {
    return;  // no calendar yet
  }
  uint32_t target = 0;
  for (int i = 0; i < f1Client.calendarCount(); i++) {
    const F1CalendarGp& gp = f1Client.calendarGp(i);
    if (gp.end + 24 * 3600UL <= now) {
      continue;  // (the calendar is downloaded twice a day: it may still list it)
    }
    if (gp.id == f1Wk.id && f1Wk.race().state == F1_POST && f1Ended[F1_RACE] != 0 &&
        fbDayKey(f1Ended[F1_RACE]) != fbDayKey(now)) {
      f1DoneGp = gp.id;  // its race was before today
    }
    if (gp.id == f1DoneGp) {
      continue;
    }
    target = gp.id;
    break;
  }
  if (target != f1Wk.id) {
    f1SetWeekend(target);
  }
}

// After a download of the weekend: when each session ended. seen = it was being followed (the
// answer is compared with the previous one), so a session over now ended just now.
void f1NoteEnds(uint32_t now, const uint8_t* prevState, boolean seen) {
  for (int k = 0; k < F1_KINDS; k++) {
    const F1Session& s = f1Wk.session[k];
    if (s.state != F1_POST) {
      f1Ended[k] = 0;  // (a session started again after a red flag that ESPN called over)
      continue;
    }
    if (f1Ended[k] != 0) {
      continue;
    }
    uint32_t guess = s.start + F1_LENGTH_MIN[k] * 60UL;
    f1Ended[k] = (seen && prevState[k] != F1_POST) || guess > now ? now : guess;
  }
}

//************************************************************
// Announcements
//************************************************************

void f1Enqueue(uint8_t anim, const String& text) {
  if (!displayOn) {
    return;  // night: followed quietly
  }
  if (f1QueueCount == F1_QUEUE) {  // full: the oldest goes
    for (int i = 1; i < F1_QUEUE; i++) {
      f1QueueAnim[i - 1] = f1QueueAnim[i];
      f1QueueText[i - 1] = f1QueueText[i];
    }
    f1QueueCount--;
  }
  f1QueueAnim[f1QueueCount] = anim;
  f1QueueText[f1QueueCount] = text;
  f1QueueCount++;
  Serial.print(F("[f1] announce: "));
  Serial.println(text);
}

// "¡Largó el GP de Abu Dabi!", "Empezó la clasificación del GP de Abu Dabi"
String f1StartText(uint8_t kind) {
  static const TextId TEXTS[F1_KINDS] = {D_F1_SQ_START, D_F1_SPRINT_START, D_F1_QUALI_START, D_F1_RACE_START};
  return fillText(TEXTS[kind], f1GpName());
}

// "¡Pole para Hadjar! 2° Antonelli, 3° Russell - Colapinto 13°" (qualifying), "¡Ganó Norris el
// GP de Abu Dabi! 2° Verstappen, 3° Hadjar" (race); the sprint ones alike.
String f1EndText(uint8_t kind, const F1Session& s) {
  String text;
  if (kind == F1_RACE || kind == F1_SPRINT) {
    String won = kind == F1_RACE ? fbFill3(D_F1_WON, s.top[0], f1GpName(), "") : fillText(D_F1_SPRINT_WON, s.top[0]);
    text = uiLang == LANG_EN ? won + F("!") : String(F("¡")) + won + F("!");
  } else {
    text = fillText(kind == F1_QUALI ? D_F1_POLE_FOR : D_F1_SPRINT_POLE_FOR, s.top[0]);
  }
  String rest = f1Podium(s, 1);
  if (rest.length()) {
    text += ' ';
    text += rest;
  }
  text += f1DriverPart(s, F1_TOP);
  return text;
}

// Compares the new answer (f1Wk) with the previous states and queues what changed.
void f1AnnounceChanges(const uint8_t* prevState, uint32_t now) {
  for (uint8_t k = 0; k < F1_KINDS; k++) {
    const F1Session& s = f1Wk.session[k];
    if (!f1Followed(k) || prevState[k] == F1_ABSENT || now > s.start + F1_GIVE_UP_S) {
      continue;  // (a change seen hours later is not news)
    }
    boolean race = k == F1_RACE || k == F1_SPRINT;
    if (F1_START && prevState[k] == F1_PRE && s.state == F1_IN) {
      f1Enqueue(race ? F1_ANIM_LIGHTS : F1_ANIM_NONE, f1StartText(k));
    }
    if (prevState[k] != F1_POST && s.state == F1_POST && s.completed && s.top[0][0]) {
      boolean ours = F1_DRIVER_ID != 0 && f1Driver == F1_DRIVER_ID && s.driverPos == 1;
      if (race && F1_WINNER) {
        f1Enqueue(F1_ANIM_FLAG, f1EndText(k, s));
      } else if (!race && F1_POLE) {
        f1Enqueue(ours ? F1_ANIM_FLAG : F1_ANIM_NONE, f1EndText(k, s));
      }
    }
  }
}

// Three short rising notes: not the two of the football or the one of the forecast alerts.
void f1Beep() {
  tone(BUZZER_PIN, 1319, 60);  // E6
  serviceWait(90);
  tone(BUZZER_PIN, 1760, 60);  // A6
  serviceWait(90);
  tone(BUZZER_PIN, 2637, 110);  // E7
}

void f1Show(uint8_t anim, const String& text) {
  if (F1_BEEP) {
    f1Beep();
  }
  if (anim == F1_ANIM_LIGHTS) {
    playF1LightsOut();
  } else if (anim == F1_ANIM_FLAG) {
    playF1Checkered();
  }
  startScroll(String(F(" ")) + iconText(ICON_FLAG) + text + F("  "));
}

// Made-up announcement (web page "Try" buttons): 0 race start, 1 pole, 2 winner, 3 next session.
void f1PlayTry(int which) {
  F1Weekend saved;  // the made-up weekend replaces f1Wk only while the text is built
  memcpy((void*)&saved, (const void*)&f1Wk, sizeof(f1Wk));
  uint32_t savedDriver = f1Driver;
  if (f1Wk.id == 0) {
    f1Wk.circuitId = 744;  // Abu Dhabi
  }
  // The followed driver wins (or "Norris" when none is followed), ahead of two others
  String driver = f1DriverSurname();
  if (driver == "") {
    driver = F("Norris");
  }
  String second = driver != "Verstappen" ? F("Verstappen") : F("Norris");
  F1Session s;
  memset((void*)&s, 0, sizeof(s));
  strlcpy(s.top[0], driver.c_str(), F1_NAME_MAX);
  strlcpy(s.top[1], second.c_str(), F1_NAME_MAX);
  strlcpy(s.top[2], "Leclerc", F1_NAME_MAX);
  s.driverPos = 1;
  f1Driver = F1_DRIVER_ID;
  switch (which) {
    case 0:
      f1Show(F1_ANIM_LIGHTS, f1StartText(F1_RACE));
      break;
    case 1:
      f1Show(F1_ANIM_NONE, f1EndText(F1_QUALI, s));
      break;
    case 2:
      f1Show(F1_ANIM_FLAG, f1EndText(F1_RACE, s));
      break;
    default: {
      uint32_t at = (time(nullptr) / 3600 + 1) * 3600;  // the next o'clock
      String text = f1GpName();
      text += F(": ");
      text += fbFill3(D_F1_TODAY, f1SessionName(F1_RACE), timeOfDay(at), "");
      f1Show(F1_ANIM_NONE, text);
    }
  }
  memcpy((void*)&f1Wk, (const void*)&saved, sizeof(f1Wk));
  f1Driver = savedDriver;
}

// Called by loop(): plays a "Try" right away (cutting the text, but not the "good night"),
// or the oldest waiting announcement once no text is scrolling. True when it did.
boolean runPendingF1() {
  if (f1Try >= 0) {
    if (scrolling && offAfterScroll) {
      return false;  // the display is turning off: after that, nothing is shown
    }
    int which = f1Try;
    f1Try = -1;
    if (!displayOn) {
      return false;
    }
    scrolling = false;
    f1PlayTry(which);
    return true;
  }
  if (f1QueueCount == 0 || scrolling) {
    return false;
  }
  if (!displayOn || !F1_ENABLED) {
    f1ClearQueue();
    return false;
  }
  uint8_t anim = f1QueueAnim[0];
  String text = f1QueueText[0];
  for (int i = 1; i < f1QueueCount; i++) {
    f1QueueAnim[i - 1] = f1QueueAnim[i];
    f1QueueText[i - 1] = f1QueueText[i];
  }
  f1QueueCount--;
  f1QueueText[f1QueueCount] = String();
  f1Show(anim, text);
  return true;
}

void requestF1Try(int which) {
  f1Try = constrain(which, 0, 3);
}

//************************************************************
// Requests
//************************************************************

void f1Stamp() {
  f1LastRequestMs = millis();
  f1Requested = true;
}

// A session may be driven now: polling time.
boolean f1SessionWindow(uint32_t now) {
  for (uint8_t k = 0; k < F1_KINDS; k++) {
    const F1Session& s = f1Wk.session[k];
    if (s.state != F1_ABSENT && s.state != F1_POST && now + F1_EARLY_S >= s.start && now <= s.start + F1_GIVE_UP_S) {
      return true;
    }
  }
  return false;
}

void f1DownloadCalendar(uint32_t now) {
  f1Stamp();
  boolean ok = f1Client.updateCalendar(now);
  f1CalendarDue = now + (ok ? F1_CALENDAR_EVERY_S : F1_RETRY_S);
}

void f1DownloadWeekend(uint32_t now) {
  uint8_t prevState[F1_KINDS];
  for (int k = 0; k < F1_KINDS; k++) {
    prevState[k] = f1Wk.session[k].state;
  }
  boolean seen = f1Baseline && f1Driver == F1_DRIVER_ID;
  f1Stamp();
  if (!f1Client.updateWeekend(f1Wk.id, F1_DRIVER_ID, f1Wk)) {
    f1WkDue = now + (f1SessionWindow(now) ? F1_POLL_EVERY_S : F1_RETRY_S);
    return;
  }
  f1WkAt = now;
  f1Driver = F1_DRIVER_ID;
  if (seen) {
    f1AnnounceChanges(prevState, now);
  }
  f1NoteEnds(now, prevState, seen);
  f1Baseline = true;
  f1WkDue = now + (f1SessionWindow(now) ? F1_POLL_EVERY_S : F1_WEEKEND_EVERY_S);
}

// Next download of the weekend: never later than 5 minutes before the next session.
uint32_t f1WeekendDueAt(uint32_t now) {
  uint32_t at = f1WkDue;
  for (uint8_t k = 0; k < F1_KINDS; k++) {
    const F1Session& s = f1Wk.session[k];
    if (f1Pending(k, now) && s.start > F1_EARLY_S) {
      at = min(at, max(f1WkAt + F1_POLL_EVERY_S, s.start - F1_EARLY_S));
    }
  }
  return at;
}

// Called by loop() on the passes without a text scrolling: at most one request. True when it
// made one.
boolean f1Loop() {
  if (!F1_ENABLED) {
    return false;
  }
  if (!clockIsSet() || WiFi.status() != WL_CONNECTED || f1QueueCount > 0 || f1Try >= 0) {
    return false;  // (announcements are played first)
  }
  if (f1Requested && millis() - f1LastRequestMs < F1_GAP_MS) {
    return false;
  }
  uint32_t now = time(nullptr);
  if (now >= f1CalendarDue) {
    f1DownloadCalendar(now);
    f1SelectWeekend(now);
    return true;
  }
  f1SelectWeekend(now);
  if (f1Wk.id != 0 && now >= f1WeekendDueAt(now)) {
    f1DownloadWeekend(now);
    return true;
  }
  return false;
}

// True once the first downloads after boot were done (calendar, and the weekend when there
// is one; answered or failed: a failure schedules the retry later), or when F1 is off.
boolean f1FirstLoadDone() {
  if (!F1_ENABLED) {
    return true;
  }
  uint32_t now = time(nullptr);
  if (now >= f1CalendarDue) {
    return false;
  }
  return f1Wk.id == 0 || now < f1WeekendDueAt(now);  // (f1Loop() picks the weekend)
}

// The web page saved the settings: everything is downloaded again. Another driver: the next
// answer is only the starting point (its positions belong to the driver chosen before).
void f1SettingsChanged() {
  f1CalendarDue = 0;
  f1WkDue = 0;
  if (!F1_ENABLED) {
    f1ClearQueue();
  }
}

// Next request (UTC epoch), for /api/status.
uint32_t f1NextRequestAt() {
  uint32_t at = f1CalendarDue;
  if (f1Wk.id != 0) {
    at = min(at, f1WeekendDueAt(time(nullptr)));
  }
  return at;
}

//************************************************************
// Display, web page and status
//************************************************************

// "Carrera en curso, vuelta 34: 1° Norris, 2° Verstappen, 3° Hadjar - Colapinto 9°"
String f1LiveText(uint8_t kind) {
  const F1Session& s = f1Wk.session[kind];
  String text = fillText(D_F1_LIVE, f1SessionName(kind));
  if ((kind == F1_RACE || kind == F1_SPRINT) && s.lap > 0) {
    text += fillText(D_F1_LAP, String(s.lap));
  }
  String podium = f1Podium(s, 0);
  if (podium.length()) {
    text += F(": ");
    text += podium;
  }
  text += f1DriverPart(s, F1_TOP);
  return text;
}

// "Pole: Hadjar (2° Antonelli, 3° Russell) - Colapinto 13°", "Ganó Norris el GP de Abu Dabi
// (2° Verstappen, 3° Hadjar)", "Pole del sprint: ...", "Ganó Norris el sprint (...)"
String f1ResultText(uint8_t kind) {
  const F1Session& s = f1Wk.session[kind];
  String text;
  switch (kind) {
    case F1_RACE:
      text = fbFill3(D_F1_WON, s.top[0], f1GpName(), "");
      break;
    case F1_SPRINT:
      text = fillText(D_F1_SPRINT_WON, s.top[0]);
      break;
    case F1_QUALI:
      text = fillText(D_F1_POLE, s.top[0]);
      break;
    default:
      text = fillText(D_F1_SPRINT_POLE, s.top[0]);
  }
  String rest = f1Podium(s, 1);
  if (rest.length()) {
    text += F(" (");
    text += rest;
    text += ')';
  }
  text += f1DriverPart(s, F1_TOP);
  return text;
}

// When a session is: "Carrera hoy 10:00", "Carrera en 25 minutos", "Carrera mañana 10:00",
// "Carrera el domingo 6/12 10:00".
String f1WhenText(uint8_t kind, uint32_t now) {
  uint32_t start = f1Wk.session[kind].start;
  uint32_t day = fbDayKey(start);
  if (F1_COUNTDOWN && start > now && start - now <= F1_COUNTDOWN_S) {
    return fbFill3(D_F1_IN, f1SessionName(kind), durationText(start - now), "");
  }
  if (day == fbDayKey(now)) {
    return fbFill3(D_F1_TODAY, f1SessionName(kind), timeOfDay(start), "");
  }
  if (day == fbDayKey(now + 86400)) {
    return fbFill3(D_F1_TOMORROW, f1SessionName(kind), timeOfDay(start), "");
  }
  return fbFill3(D_F1_ON, f1SessionName(kind), f1DateText(start), "");
}

// "GP de Abu Dabi: Clasificación hoy 11:00 - Carrera mañana 10:00", "GP de Abu Dabi: Carrera
// hoy 10:00, larga desde la pole Hadjar": the next session and the race, in the week of the
// race. "" when there is nothing to tell.
String f1UpcomingText(uint32_t now) {
  uint8_t next = f1NextSession(now);
  if (next == F1_KINDS || !f1Pending(F1_RACE, now) || f1Wk.race().start > now + F1_WEEK_S) {
    return "";
  }
  String text = f1GpName();
  text += F(": ");
  text += f1WhenText(next, now);
  if (next != F1_RACE) {
    text += F(" - ");
    text += f1WhenText(F1_RACE, now);
  } else if (f1Over(F1_QUALI) && f1Wk.session[F1_QUALI].top[0][0]) {
    text += fillText(D_F1_FROM_POLE, f1Wk.session[F1_QUALI].top[0]);
  }
  return text;
}

// Part of the scrolling text: the session being driven, the results of the day and the next
// sessions.
String f1ScrollText() {
  if (!F1_ENABLED || f1Wk.id == 0 || f1WkAt == 0 || !clockIsSet()) {
    return "";
  }
  uint32_t now = time(nullptr);
  String text;
  for (uint8_t k = 0; k < F1_KINDS; k++) {
    if (f1Live(k, now)) {
      text += iconText(ICON_FLAG);
      text += f1LiveText(k);
      text += F("   ");
    }
  }
  if (F1_RESULT) {
    for (uint8_t k = 0; k < F1_KINDS; k++) {
      if (f1EndedToday(k, now)) {
        text += iconText(ICON_FLAG);
        text += f1ResultText(k);
        text += F("   ");
      }
    }
  }
  if (F1_NEXT) {
    String next = f1UpcomingText(now);
    if (next.length()) {
      text += iconText(ICON_FLAG);
      text += next;
      text += F("   ");
    }
  }
  return text;
}

// Lines ("\n" between them) for the card of the home page, in UTF-8: one per session.
String f1WebSummary() {
  String out;
  if (f1Client.calendarUpdated() == 0) {
    out += TF(D_F1_WAITING);
    out += '\n';
  } else if (f1Wk.id == 0) {
    out += TF(D_F1_SEASON_OVER);
    out += '\n';
  } else if (f1WkAt != 0) {
    // sessions in the order they are driven
    uint8_t order[F1_KINDS] = {F1_SPRINT_QUALI, F1_SPRINT, F1_QUALI, F1_RACE};
    for (int i = 1; i < F1_KINDS; i++) {  // (sorted by start: the sprint goes first or after)
      for (int j = i; j > 0 && f1Wk.session[order[j]].start < f1Wk.session[order[j - 1]].start; j--) {
        uint8_t t = order[j];
        order[j] = order[j - 1];
        order[j - 1] = t;
      }
    }
    for (int i = 0; i < F1_KINDS; i++) {
      uint8_t k = order[i];
      if (!f1Followed(k)) {
        continue;
      }
      const F1Session& s = f1Wk.session[k];
      if (s.state == F1_IN) {
        out += f1LiveText(k);
      } else if (s.state == F1_POST && s.completed && s.top[0][0]) {
        out += f1ResultText(k);
      } else {
        out += f1SessionName(k);
        out += F(": ");
        out += f1DateText(s.start);
      }
      out += '\n';
    }
  }
  if (f1Client.getError() != "") {
    out += TF(T_ERROR_PREFIX);
    out += f1Client.getError();
    out += '\n';
  }
  out.trim();
  return out;
}

// Name of the weekend for the title of the home page card ("" = none yet).
String f1WebTitle() {
  return f1Wk.id != 0 && f1WkAt != 0 ? f1GpName() : String();
}

static const char F1_STATES[] PROGMEM = "absent\0scheduled\0live\0over\0";
static const char F1_KIND_KEYS[] PROGMEM = "sprint_qualifying\0sprint\0qualifying\0race\0";

// n-th string of a "\0"-separated PROGMEM list
String f1Nth(PGM_P list, uint8_t n) {
  for (uint8_t i = 0; i < n && pgm_read_byte(list); i++) {
    list += strlen_P(list) + 1;
  }
  return FPSTR(list);
}

// "f1" of /api/status.
void f1StatusJson(JsonObject out) {
  out["enabled"] = F1_ENABLED;
  JsonObject driver = out["driver"].to<JsonObject>();
  driver["id"] = F1_DRIVER_ID;
  driver["name"] = F1_DRIVER_NAME.c_str();
  JsonArray calendar = out["calendar"].to<JsonArray>();
  for (int i = 0; i < f1Client.calendarCount(); i++) {
    JsonObject gp = calendar.add<JsonObject>();
    gp["id"] = f1Client.calendarGp(i).id;
    gp["start"] = f1Client.calendarGp(i).start;
    gp["end"] = f1Client.calendarGp(i).end;
  }
  out["calendar_updated"] = f1Client.calendarUpdated();
  if (f1Wk.id != 0) {
    JsonObject gp = out["weekend"].to<JsonObject>();
    gp["id"] = f1Wk.id;
    gp["name"] = f1GpName();
    gp["espn_name"] = (const char*)f1Wk.espnName;
    gp["circuit"] = f1Wk.circuitId;
    gp["updated"] = f1WkAt;
    gp["baseline"] = f1Baseline;
    JsonObject sessions = gp["sessions"].to<JsonObject>();
    for (uint8_t k = 0; k < F1_KINDS; k++) {
      const F1Session& s = f1Wk.session[k];
      if (s.state == F1_ABSENT) {
        continue;
      }
      JsonObject o = sessions[f1Nth(F1_KIND_KEYS, k)].to<JsonObject>();
      o["start"] = s.start;
      o["state"] = f1Nth(F1_STATES, s.state);
      o["completed"] = s.completed;
      if (s.lap) o["lap"] = s.lap;
      JsonArray top = o["top"].to<JsonArray>();
      for (int i = 0; i < F1_TOP; i++) {
        top.add((const char*)s.top[i]);
      }
      if (s.driverPos) o["driver_position"] = s.driverPos;
      if (f1Ended[k]) o["ended"] = f1Ended[k];
    }
  }
  out["error"] = f1Client.getError().c_str();
  out["next_request"] = f1NextRequestAt();
  out["queued"] = f1QueueCount;
}
