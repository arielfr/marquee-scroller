#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

// A JSON value as text: strings as they are, numbers/booleans as they appear in the
// JSON ("18.7", "1013"), and "" when the key is missing or null.
// (ArduinoJson 5 returned numbers as text on its own; version 7 does not.)
inline String jsonText(JsonVariantConst value) {
  if (value.isNull()) {
    return "";
  }
  if (value.is<const char*>()) {
    return String(value.as<const char*>());
  }
  String text;
  serializeJson(value, text);
  return text;
}
