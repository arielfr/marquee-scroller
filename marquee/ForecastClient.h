#pragma once
// Forecast for the weather alerts and the daily summaries, from Open-Meteo
// (https://open-meteo.com: free, no API key, plain HTTP, ~1.3 KB per request).
//
// One request brings the rain of the next 2.5 hours in 15 minute steps, the next 13 hours
// (rain probability, weather code, wind gusts) and today / tomorrow (high, low, code).
// Values are always requested in °C, km/h and mm: the alert thresholds are fixed in those
// units and the display converts them when imperial units are chosen.
//
// The detection functions only look at the data and at the time they are given, so the
// texts ("in 40 minutes") stay right between downloads.
#include <Arduino.h>

#define FC_SLOTS 10   // 15 minute steps: 2.5 hours
#define FC_HOURS 13   // hourly steps
#define FC_DAYS 3     // daily values (today and tomorrow, plus one in case today changed)

class ForecastClient {
  public:
    struct Day {
      uint32_t start = 0;   // local midnight (UTC epoch)
      uint8_t code = 0;     // WMO weather code
      float high = 0;       // °C
      float low = 0;        // °C
      uint8_t rainProb = 0; // % (highest of the day)
    };

    void setLocation(const String& latitude, const String& longitude);
    // Downloads the forecast. Blocks for ~0.3 seconds. On failure the previous data is kept.
    bool update();

    const String& getError() const { return error; }
    uint32_t lastUpdate() const { return updatedAt; }  // UTC epoch of the last good download (0 = never)
    // Data less than 3 hours old: alerts are only shown from fresh data.
    bool isFresh(uint32_t nowUtc) const;

    // Rain starts within the next 2 hours (and it is not raining now). start = UTC epoch.
    bool rainComing(uint32_t nowUtc, uint32_t& start) const;
    // It is raining and it stops within the next 2 hours. stop = UTC epoch.
    bool rainStopping(uint32_t nowUtc, uint32_t& stop) const;
    // First hour with a thunderstorm within the next 12 hours.
    bool storm(uint32_t nowUtc, uint32_t& at) const;
    // First hour with gusts of at least minKmh within the next 12 hours (and its speed).
    bool gusts(uint32_t nowUtc, float minKmh, uint32_t& at, float& kmh) const;

    // Daily values for the local day containing time (offset 0 = that day, 1 = the next one).
    // Returns nullptr when the forecast does not cover it.
    const Day* day(uint32_t nowUtc, int offset) const;

    // Raw data, for /api/status
    uint8_t slotCount() const { return slots; }
    uint32_t slotTime(int i) const { return slotEnd[i]; }
    float slotRain(int i) const { return slotMm[i]; }


  private:
    String latitude;
    String longitude;
    String error;
    uint32_t updatedAt = 0;

    // minutely_15: precipitation of the 15 minutes BEFORE slotEnd
    uint8_t slots = 0;
    uint32_t slotEnd[FC_SLOTS] = {0};
    float slotMm[FC_SLOTS] = {0};

    // hourly: probability / code / gusts of the hour BEFORE hourEnd (Open-Meteo convention)
    uint8_t hours = 0;
    uint32_t hourEnd[FC_HOURS] = {0};
    uint8_t hourProb[FC_HOURS] = {0};
    uint8_t hourCode[FC_HOURS] = {0};
    float hourGust[FC_HOURS] = {0};

    uint8_t dayCount = 0;
    Day days[FC_DAYS];

    bool wet(int slot) const;
    uint8_t probAt(uint32_t time) const;
};

// Thresholds of the alerts
#define FC_RAIN_MM 0.1f      // mm in 15 minutes that count as rain
#define FC_RAIN_PROB 40      // % minimum probability for the hour of the rain
#define FC_AHEAD_S 7200UL    // rain alerts look 2 hours ahead
#define FC_HORIZON_S 43200UL // storm and wind alerts look 12 hours ahead
#define FC_FROST_C 2.0f      // tomorrow's low at or below this: frost
#define FC_CHANGE_C 6.0f     // tomorrow's high this much above/below today's: sudden change
