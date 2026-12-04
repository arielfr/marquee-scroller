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

OpenWeatherMapClient::OpenWeatherMapClient(String ApiKey, String latitude, String longitude, int cityCount, boolean isMetric, String lang) {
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
  weathers[0].cached = false;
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
  filter["dt"] = true;
  filter["name"] = true;
  filter["sys"]["country"] = true;
  filter["sys"]["sunrise"] = true;
  filter["sys"]["sunset"] = true;
  filter["main"] = true;
  filter["weather"][0]["main"] = true;
  filter["weather"][0]["id"] = true;
  filter["weather"][0]["description"] = true;
  filter["weather"][0]["icon"] = true;
  filter["wind"] = true;
  filter["timezone"] = true;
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
    weathers[0].cached = true;
    weathers[0].error = jsonText(root["message"]);
    Serial.println(String(F("Error: ")) + weathers[0].error);
    return;
  }
  
  weathers[0].lat = jsonText(root["coord"]["lat"]);
  weathers[0].lon = jsonText(root["coord"]["lon"]);
  weathers[0].dt = jsonText(root["dt"]);
  weathers[0].city = jsonText(root["name"]);
  weathers[0].country = jsonText(root["sys"]["country"]);
  weathers[0].sunrise = root["sys"]["sunrise"].as<uint32_t>();
  weathers[0].sunset = root["sys"]["sunset"].as<uint32_t>();
  weathers[0].temp = jsonText(root["main"]["temp"]);
  weathers[0].humidity = jsonText(root["main"]["humidity"]);
  weathers[0].condition = jsonText(root["weather"][0]["main"]);
  weathers[0].wind = jsonText(root["wind"]["speed"]);
  weathers[0].weatherId = jsonText(root["weather"][0]["id"]);
  weathers[0].description = jsonText(root["weather"][0]["description"]);
  weathers[0].icon = jsonText(root["weather"][0]["icon"]);
  weathers[0].pressure = jsonText(root["main"]["pressure"]);
  weathers[0].direction = jsonText(root["wind"]["deg"]);
  weathers[0].high = jsonText(root["main"]["temp_max"]);
  weathers[0].low = jsonText(root["main"]["temp_min"]);
  weathers[0].timeZone = jsonText(root["timezone"]);  // OpenWeatherMap sends it at the top level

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
  Serial.println(String(F("dt: ")) + weathers[0].dt);
  Serial.println(String(F("city: ")) + weathers[0].city);
  Serial.println(String(F("country: ")) + weathers[0].country);
  Serial.println(String(F("temp: ")) + weathers[0].temp);
  Serial.println(String(F("humidity: ")) + weathers[0].humidity);
  Serial.println(String(F("condition: ")) + weathers[0].condition);
  Serial.println(String(F("wind: ")) + weathers[0].wind);
  Serial.println(String(F("direction: ")) + weathers[0].direction);
  Serial.println(String(F("weatherId: ")) + weathers[0].weatherId);
  Serial.println(String(F("description: ")) + weathers[0].description);
  Serial.println(String(F("icon: ")) + weathers[0].icon);
  Serial.println(String(F("timezone: ")) + String(getTimeZone(0)));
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

String OpenWeatherMapClient::getDt(int index) {
  return weathers[index].dt;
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

String OpenWeatherMapClient::getCondition(int index) {
  return weathers[index].condition;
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

String OpenWeatherMapClient::getWeatherId(int index) {
  return weathers[index].weatherId;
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

boolean OpenWeatherMapClient::getCached() {
  return weathers[0].cached;
}

String OpenWeatherMapClient::getError() {
  return weathers[0].error;
}

String OpenWeatherMapClient::getWeekDay(int index, float offset) {
  String rtnValue = "";
  long epoc = weathers[index].dt.toInt();
  long day = 0;
  if (epoc != 0) { 
    day = (((epoc + (3600 * (int)offset)) / 86400) + 4) % 7;
    switch (day) {
      case 0:
        rtnValue = F("Domingo");
        break;
      case 1:
        rtnValue = F("Lunes");
        break;
      case 2:
        rtnValue = F("Martes");
        break;
      case 3:
        rtnValue = F("Miercoles");
        break;
      case 4:
        rtnValue = F("Jueves");
        break;
      case 5:
        rtnValue = F("Viernes");
        break;
      case 6:
        rtnValue = F("Sabado");
        break;
      default:
        break;
    }
  }
  return rtnValue;
}

int OpenWeatherMapClient::getTimeZone(int index) {
  int rtnValue = weathers[index].timeZone.toInt();
  if (rtnValue != 0) {
    rtnValue = rtnValue / 3600;
  }
  return rtnValue;
}

String OpenWeatherMapClient::getWeatherIcon(int index) {
  int id = getWeatherId(index).toInt();
  String W = ")";
  switch(id)
  {
    case 800: W = "B"; break;
    case 801: W = "Y"; break;
    case 802: W = "H"; break;
    case 803: W = "H"; break;
    case 804: W = "Y"; break;
    
    case 200: W = "0"; break;
    case 201: W = "0"; break;
    case 202: W = "0"; break;
    case 210: W = "0"; break;
    case 211: W = "0"; break;
    case 212: W = "0"; break;
    case 221: W = "0"; break;
    case 230: W = "0"; break;
    case 231: W = "0"; break;
    case 232: W = "0"; break;
    
    case 300: W = "R"; break;
    case 301: W = "R"; break;
    case 302: W = "R"; break;
    case 310: W = "R"; break;
    case 311: W = "R"; break;
    case 312: W = "R"; break;
    case 313: W = "R"; break;
    case 314: W = "R"; break;
    case 321: W = "R"; break;
    
    case 500: W = "R"; break;
    case 501: W = "R"; break;
    case 502: W = "R"; break;
    case 503: W = "R"; break;
    case 504: W = "R"; break;
    case 511: W = "R"; break;
    case 520: W = "R"; break;
    case 521: W = "R"; break;
    case 522: W = "R"; break;
    case 531: W = "R"; break;
    
    case 600: W = "W"; break;
    case 601: W = "W"; break;
    case 602: W = "W"; break;
    case 611: W = "W"; break;
    case 612: W = "W"; break;
    case 615: W = "W"; break;
    case 616: W = "W"; break;
    case 620: W = "W"; break;
    case 621: W = "W"; break;
    case 622: W = "W"; break;
    
    case 701: W = "M"; break;
    case 711: W = "M"; break;
    case 721: W = "M"; break;
    case 731: W = "M"; break;
    case 741: W = "M"; break;
    case 751: W = "M"; break;
    case 761: W = "M"; break;
    case 762: W = "M"; break;
    case 771: W = "M"; break;
    case 781: W = "M"; break;
    
    default:break; 
  }
  return W;
}

uint32_t OpenWeatherMapClient::getSunrise() {
  return weathers[0].sunrise;
}

uint32_t OpenWeatherMapClient::getSunset() {
  return weathers[0].sunset;
}
