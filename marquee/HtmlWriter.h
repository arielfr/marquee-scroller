#pragma once
// Streams an HTML page to the browser through a small fixed buffer.
//
// Fixed text comes straight from flash (PSTR / PROGMEM) and dynamic values are copied
// (and escaped when needed) into the buffer, which is sent as one chunk of a chunked
// HTTP response whenever it fills up. A page never exists as a whole in RAM: memory use
// stays at the buffer size whatever the page length.

#include <Arduino.h>
#include <ESP8266WebServer.h>

class HtmlWriter {
 public:
  explicit HtmlWriter(ESP8266WebServer& server) : server_(server) {}

  // Starts a chunked "200 text/html" response that is never cached.
  void begin() {
    len_ = 0;
    server_.sendHeader(F("Cache-Control"), F("no-cache, no-store"));
    server_.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server_.send(200, "text/html; charset=utf-8", emptyString);
  }

  // Fixed text from flash: p(PSTR("<b>"))
  void p(PGM_P text) {
    char c;
    while ((c = pgm_read_byte(text++)) != 0) {
      put(c);
    }
  }

  // Dynamic text as is (only for values we generate, never for user/remote text).
  void s(const String& text) {
    for (unsigned int i = 0; i < text.length(); i++) {
      put(text.charAt(i));
    }
  }

  // Dynamic text escaped for HTML content and attribute values.
  void e(const String& text) {
    for (unsigned int i = 0; i < text.length(); i++) {
      char c = text.charAt(i);
      switch (c) {
        case '&': p(PSTR("&amp;")); break;
        case '<': p(PSTR("&lt;")); break;
        case '>': p(PSTR("&gt;")); break;
        case '"': p(PSTR("&quot;")); break;
        case '\'': p(PSTR("&#39;")); break;
        default: put(c);
      }
    }
  }

  void n(long number) {
    s(String(number));
  }

  // Sends what is left and closes the chunked response.
  void end() {
    flush();
    server_.sendContent(emptyString);
  }

 private:
  void put(char c) {
    buf_[len_++] = c;
    if (len_ == sizeof(buf_)) {
      flush();
    }
  }

  void flush() {
    if (len_ > 0) {
      server_.sendContent(buf_, len_);
      len_ = 0;
    }
  }

  ESP8266WebServer& server_;
  char buf_[512];
  size_t len_ = 0;
};
