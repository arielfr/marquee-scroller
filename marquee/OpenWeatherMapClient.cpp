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

#include "OpenWeatherMapClient.h"
#include "math.h"
#include "I18n.h"

OpenWeatherMapClient::OpenWeatherMapClient(String ApiKey, String latitude, String longitude, boolean isMetric, String lang) {
  myApiKey = ApiKey;
  myLatitude = latitude;
  myLongitude = longitude;
  setMetric(isMetric);
  setLang(lang);
}

void OpenWeatherMapClient::updateWeatherApiKey(String ApiKey) {
  myApiKey = ApiKey;
}

void OpenWeatherMapClient::updateLocation(String latitude, String longitude) {
  myLatitude = latitude;
  myLongitude = longitude;
}

void OpenWeatherMapClient::updateWeather() {
  WiFiClient weatherClient;
  weatherClient.setTimeout(HTTP_TIMEOUT_MS);
  String apiGetData = "GET /data/2.5/weather?lat=" + myLatitude + "&lon=" + myLongitude + "&units=" + units + "&lang=" + language + "&appid=" + myApiKey + " HTTP/1.1";

  Serial.println(F("Getting Weather Data"));
  weathers[0].error = "";
  if (weatherClient.connect(servername, 80)) {  //starts client connection, checks for connection
    weatherClient.println(apiGetData);
    weatherClient.println("Host: " + String(servername));
    weatherClient.println("User-Agent: ArduinoWiFi/1.1");
    weatherClient.println("Connection: close");
    weatherClient.println();
  } 
  else {
    Serial.println(F("connection for weather data failed")); //error message if no client connect
    Serial.println();
    weathers[0].error = TF(D_E_WEATHER_CONN);
    return;
  }

  unsigned long waitStart = millis();
  while(weatherClient.connected() && !weatherClient.available()) { //waits for data
    if (millis() - waitStart > HTTP_TIMEOUT_MS) {
      weatherClient.stop();
      weathers[0].error = TF(D_E_WEATHER_TIMEOUT);
      Serial.println(weathers[0].error);
      return;
    }
    delay(10);
  }
 
  Serial.println(F("Waiting for data"));

  // Check HTTP status
  char status[32] = {0};
  weatherClient.readBytesUntil('\r', status, sizeof(status));
  Serial.println(String(F("Response Header: ")) + String(status));
  if (strcmp(status, "HTTP/1.1 200 OK") != 0) {
    Serial.print(F("Unexpected response: "));
    Serial.println(status);
    weathers[0].error = String(TF(D_E_WEATHER_DATA)) + status;
    return;
  }

    // Skip HTTP headers
  char endOfHeaders[] = "\r\n\r\n";
  if (!weatherClient.find(endOfHeaders)) {
    Serial.println(F("Invalid response"));
    return;
  }

  // Parse JSON object (only the fields used below are kept in memory)
  JsonDocument filter;
  filter["coord"] = true;
  filter["name"] = true;
  filter["sys"]["country"] = true;
  filter["sys"]["sunrise"] = true;
  filter["sys"]["sunset"] = true;
  filter["main"] = true;
  filter["weather"][0]["description"] = true;
  filter["weather"][0]["icon"] = true;
  filter["wind"] = true;
  filter["message"] = true;
  JsonDocument root;
  DeserializationError parseError = deserializeJson(root, weatherClient, DeserializationOption::Filter(filter));
  weatherClient.stop(); //stop client
  if (parseError) {
    Serial.println(String(F("Weather Data Parsing failed: ")) + String(parseError.c_str()));
    weathers[0].error = TF(D_E_WEATHER_PARSE);
    return;
  }

  if (!root["main"].is<JsonObject>()) {
    Serial.println(F("Error Does not look like we got the data"));
    weathers[0].error = jsonText(root["message"]);
    Serial.println(String(F("Error: ")) + weathers[0].error);
    return;
  }
  
  weathers[0].lat = jsonText(root["coord"]["lat"]);
  weathers[0].lon = jsonText(root["coord"]["lon"]);
  weathers[0].city = jsonText(root["name"]);
  weathers[0].country = jsonText(root["sys"]["country"]);
  weathers[0].sunrise = root["sys"]["sunrise"].as<uint32_t>();
  weathers[0].sunset = root["sys"]["sunset"].as<uint32_t>();
  weathers[0].temp = jsonText(root["main"]["temp"]);
  weathers[0].humidity = jsonText(root["main"]["humidity"]);
  weathers[0].wind = jsonText(root["wind"]["speed"]);
  weathers[0].description = jsonText(root["weather"][0]["description"]);
  weathers[0].icon = jsonText(root["weather"][0]["icon"]);
  weathers[0].pressure = jsonText(root["main"]["pressure"]);
  weathers[0].direction = jsonText(root["wind"]["deg"]);
  weathers[0].high = jsonText(root["main"]["temp_max"]);
  weathers[0].low = jsonText(root["main"]["temp_min"]);

  if (units == "metric") {
    // convert to kph from m/s
    float f = (weathers[0].wind.toFloat() * 3.6);
    weathers[0].wind = String(f);
  }

  if (units != "metric") {
    float p = (weathers[0].pressure.toFloat() * 0.0295301); //convert millibars to inches
    weathers[0].pressure = String(p);
  }
  
  Serial.println(String(F("lat: ")) + weathers[0].lat);
  Serial.println(String(F("lon: ")) + weathers[0].lon);
  Serial.println(String(F("city: ")) + weathers[0].city);
  Serial.println(String(F("country: ")) + weathers[0].country);
  Serial.println(String(F("temp: ")) + weathers[0].temp);
  Serial.println(String(F("humidity: ")) + weathers[0].humidity);
  Serial.println(String(F("wind: ")) + weathers[0].wind);
  Serial.println(String(F("direction: ")) + weathers[0].direction);
  Serial.println(String(F("description: ")) + weathers[0].description);
  Serial.println(String(F("icon: ")) + weathers[0].icon);
  Serial.println();
}

String OpenWeatherMapClient::roundValue(String value) {
  float f = value.toFloat();
  int rounded = (int)(f+0.5f);
  return String(rounded);
}

void OpenWeatherMapClient::setMetric(boolean isMetric) {
  if (isMetric) {
    units = "metric";
  } else {
    units = "imperial";
  }
}

void OpenWeatherMapClient::setLang(String lang) {
  language= lang;
}

String OpenWeatherMapClient::getLat(int index) {
  return weathers[index].lat;
}

String OpenWeatherMapClient::getLon(int index) {
  return weathers[index].lon;
}

String OpenWeatherMapClient::getCity(int index) {
  return weathers[index].city;
}

String OpenWeatherMapClient::getCountry(int index) {
  return weathers[index].country;
}

String OpenWeatherMapClient::getTemp(int index) {
  return weathers[index].temp;
}

String OpenWeatherMapClient::getTempRounded(int index) {
  return roundValue(getTemp(index));
}

String OpenWeatherMapClient::getHumidity(int index) {
  return weathers[index].humidity;
}

String OpenWeatherMapClient::getHumidityRounded(int index) {
  return roundValue(getHumidity(index));
}

String OpenWeatherMapClient::getWind(int index) {
  return weathers[index].wind;
}

String OpenWeatherMapClient::getDirection(int index)
{
  return weathers[index].direction;
}

String OpenWeatherMapClient::getDirectionRounded(int index)
{
  return roundValue(getDirection(index));
}

String OpenWeatherMapClient::getDirectionText(int index) {
  int num = getDirectionRounded(index).toInt();
  int val = floor((num / 22.5) + 0.5);
  // 16 points packed in flash, 4 bytes each; Spanish "O" (oeste) becomes "W" in English.
  static const char POINTS[] PROGMEM = "N\0\0\0NNE\0NE\0\0ENE\0E\0\0\0ESE\0SE\0\0SSE\0S\0\0\0SSO\0SO\0\0OSO\0O\0\0\0ONO\0NO\0\0NNO";
  String text = FPSTR(POINTS + 4 * (val % 16));
  if (uiLang == LANG_EN) {
    text.replace('O', 'W');
  }
  return text;
}

String OpenWeatherMapClient::getWindRounded(int index) {
  return roundValue(getWind(index));
}

String OpenWeatherMapClient::getDescription(int index) {
  return weathers[index].description;
}

String OpenWeatherMapClient::getPressure(int index)
{
  return weathers[index].pressure;
}

String OpenWeatherMapClient::getHigh(int index)
{
  return roundValue(weathers[index].high);
}

String OpenWeatherMapClient::getLow(int index)
{
  return roundValue(weathers[index].low);
}

String OpenWeatherMapClient::getIcon(int index) {
  return weathers[index].icon;
}

String OpenWeatherMapClient::getError() {
  return weathers[0].error;
}

uint32_t OpenWeatherMapClient::getSunrise() {
  return weathers[0].sunrise;
}

uint32_t OpenWeatherMapClient::getSunset() {
  return weathers[0].sunset;
}
