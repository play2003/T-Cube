#include "weather_fetch.h"
#include "config.h"
#include "web_content.h"
#include "logger.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>

static const char *TAG = "Weather";

String weatherLastError = "";

static const char *_condToZh(const char *en) {
    String s = String(en);
    s.toLowerCase();
    if (s.indexOf("thunder") >= 0) return "雷雨";
    if (s.indexOf("heavy rain") >= 0) return "大雨";
    if (s.indexOf("light rain") >= 0) return "小雨";
    if (s.indexOf("rain shower") >= 0) return "阵雨";
    if (s.indexOf("rain") >= 0) return "雨";
    if (s.indexOf("heavy snow") >= 0) return "大雪";
    if (s.indexOf("light snow") >= 0) return "小雪";
    if (s.indexOf("snow") >= 0) return "雪";
    if (s.indexOf("fog") >= 0) return "雾";
    if (s.indexOf("mist") >= 0) return "薄雾";
    if (s.indexOf("overcast") >= 0) return "阴";
    if (s.indexOf("cloudy") >= 0) return "多云";
    if (s.indexOf("clear") >= 0 || s.indexOf("sunny") >= 0) return "晴";
    return en;
}

bool fetchWeather() {
    weatherLastError = "";

    if (!WiFi.isConnected()) {
        weatherLastError = "WiFi not connected";
        LOGE(TAG, "WiFi not connected");
        return false;
    }

    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(8000);

    const char *host = "wttr.in";
    String path = String("/") + QWEATHER_LOCATION_LABEL + "?format=%t|%C|%l&lang=zh";

    if (!client.connect(host, 443)) {
        weatherLastError = "TLS connect failed";
        LOGE(TAG, "TLS connect failed to %s", host);
        return false;
    }

    String request = "GET " + path + " HTTP/1.0\r\n" +
                     "Host: " + host + "\r\n" +
                     "User-Agent: curl/8.0\r\n" +
                     "Connection: close\r\n\r\n";
    client.print(request);

    String body;
    bool headersEnd = false;
    int httpCode = 0;
    unsigned long start = millis();
    while (client.connected() || client.available()) {
        if (millis() - start > 8000) {
            weatherLastError = "Timeout";
            LOGE(TAG, "Timeout");
            client.stop();
            return false;
        }
        if (!headersEnd) {
            String line = client.readStringUntil('\n');
            if (line.startsWith("HTTP/")) httpCode = line.substring(9, 12).toInt();
            if (line.length() == 0 || line == "\r") headersEnd = true;
        } else {
            while (client.available()) body += (char)client.read();
        }
        if (!client.available() && !client.connected()) break;
    }
    client.stop();

    body.trim();
    LOGI(TAG, "HTTP %d, body: %s", httpCode, body.c_str());

    if (httpCode != 200 || body.length() == 0) {
        weatherLastError = "HTTP " + String(httpCode);
        LOGE(TAG, "HTTP %d", httpCode);
        return false;
    }

    int sep = body.indexOf('|');
    if (sep < 0) {
        weatherLastError = "Parse failed: " + body;
        LOGE(TAG, "No separator in: %s", body.c_str());
        return false;
    }

    String tempRaw = body.substring(0, sep);
    String rest = body.substring(sep + 1);

    int sep2 = rest.indexOf('|');
    String condEn, location;
    if (sep2 >= 0) {
        condEn = rest.substring(0, sep2);
        location = rest.substring(sep2 + 1);
    } else {
        condEn = rest;
        location = QWEATHER_LOCATION_LABEL;
    }

    tempRaw.replace("+", "");
    tempRaw.replace("°C", "");
    tempRaw.trim();
    location.trim();

    const char *condZh = _condToZh(condEn.c_str());

    LOGI(TAG, "OK: loc=%s temp=%s cond=%s->%s", location.c_str(), tempRaw.c_str(), condEn.c_str(), condZh);
    weatherLastError = "OK: " + location + " " + tempRaw + "C " + condZh;
    webContent.setWeather(tempRaw.c_str(), condZh, location.c_str());
    return true;
}
