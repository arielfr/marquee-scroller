// The HTTP half of EspnJson.h (apart, so the parsers can be tested on a computer with
// answers saved to files).
#include "EspnJson.h"
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <new>
#include "NetTimeouts.h"

namespace espn {

bool fetch(const String& url, PathListener& listener, uint32_t maxBytes, const char* tag, const char* what,
           String& error) {
  uint32_t start = millis();
  JsonFeeder* feeder = new (std::nothrow) JsonFeeder(&listener);  // ~0.6 KB, only while reading
  if (!feeder) {
    error = F("memory");
    Serial.printf_P(PSTR("[%s] %s: no memory\n"), tag, what);
    return false;
  }

  WiFiClient client;
  HTTPClient http;
  http.setTimeout(HTTP_TIMEOUT_MS);
  http.useHTTP10(true);  // plain body, no chunks: parsed straight from the stream
  http.setReuse(false);
  // ESPN may refuse clients that pretend to be a browser
  http.setUserAgent(F("marquee-scroller"));
  int code = 0;
  uint32_t bytes = 0;
  uint32_t heapMin = ESP.getFreeHeap();
  const char* stop = "end";
  if (!http.begin(client, url)) {
    error = F("URL");
    code = -1;
  } else {
    code = http.GET();
    if (code != HTTP_CODE_OK) {
      error = code < 0 ? HTTPClient::errorToString(code) : String(F("HTTP ")) + code;
    } else {
      WiFiClient* stream = http.getStreamPtr();
      uint8_t buff[128];
      uint32_t readStart = millis();
      while (stream->connected() || stream->available()) {
        if (millis() - readStart > HTTP_READ_DEADLINE_MS) {
          stop = "timeout";
          break;
        }
        if (bytes >= maxBytes) {
          stop = "bytes";
          break;
        }
        size_t size = stream->available();
        if (!size) {
          delay(1);
          continue;
        }
        int got = stream->readBytes(buff, size > sizeof(buff) ? sizeof(buff) : size);
        int i = 0;
        while (i < got && !listener.done && !listener.bad) {
          feeder->put((char)buff[i++]);
        }
        bytes += i;
        uint32_t heap = ESP.getFreeHeap();
        if (heap < heapMin) heapMin = heap;
        if (listener.bad) {
          stop = "nesting";
          break;
        }
        if (listener.done) {
          stop = "enough";
          break;
        }
      }
      if (listener.done && !listener.bad) {
        error = "";
      } else if (listener.bad) {
        error = F("JSON nesting");
      } else if (stop[0] == 't') {
        error = F("timeout");
      } else if (stop[0] == 'b') {
        error = F("too big");
      } else {
        error = F("JSON");  // the answer ended before what was needed
      }
    }
  }
  client.stop();  // without reading the rest of the answer
  http.end();
  delete feeder;
  Serial.printf_P(PSTR("[%s] %s: HTTP %d, %u bytes (%s), %u ms, heap min %u%s%s\n"), tag, what, code, bytes, stop,
                  (unsigned)(millis() - start), heapMin, error.length() ? ", error " : "", error.c_str());
  return error.length() == 0;
}

}  // namespace espn
