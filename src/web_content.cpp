#include "web_content.h"
#include "config.h"
#include "display.h"
#include <cstdio>
#include <cstring>

WebContent webContent;

void WebContent::init() {
    _prefs.begin(NVS_NAMESPACE_INFO, true);
    _messageCount = _prefs.getInt("msg_count", 0);
    if (_messageCount > MAX_MESSAGES) _messageCount = MAX_MESSAGES;
    for (int i = 0; i < _messageCount; i++) {
        _messages[i].sender = _prefs.getString(("msg_s" + String(i)).c_str(), "");
        _messages[i].content = _prefs.getString(("msg_c" + String(i)).c_str(), "");
    }
    _prefs.end();
}

String WebContent::_get(const char *key) {
    _prefs.begin(NVS_NAMESPACE_INFO, true);
    String val = _prefs.getString(key, "");
    _prefs.end();
    return val;
}

void WebContent::_set(const char *key, const char *val) {
    _prefs.begin(NVS_NAMESPACE_INFO, false);
    _prefs.putString(key, val);
    _prefs.end();
}

void WebContent::getSchedule(char *buf, size_t len) {
    String s = _get(KEY_SCHEDULE);
    strncpy(buf, s.c_str(), len - 1);
    buf[len - 1] = '\0';
}

void WebContent::setSchedule(const char *text) {
    _set(KEY_SCHEDULE, text);
}

void WebContent::getPet(char *name, size_t nameLen, char *emoji, size_t emojiLen, char *photoPath, size_t pathLen) {
    String n = _get(KEY_PET_NAME);
    String e = _get(KEY_PET_EMOJI);
    strncpy(name, n.c_str(), nameLen - 1);
    name[nameLen - 1] = '\0';
    strncpy(emoji, e.c_str(), emojiLen - 1);
    emoji[emojiLen - 1] = '\0';
    snprintf(photoPath, pathLen, "/pet.jpg");
}

void WebContent::setPet(const char *name, const char *emoji) {
    _set(KEY_PET_NAME, name);
    _set(KEY_PET_EMOJI, emoji);
}

void WebContent::getStickers(char *buf, size_t len) {
    String s = _get(KEY_STICKERS);
    strncpy(buf, s.c_str(), len - 1);
    buf[len - 1] = '\0';
}

void WebContent::setStickers(const char *text) {
    _set(KEY_STICKERS, text);
}

int WebContent::getMessageCount() {
    _prefs.begin(NVS_NAMESPACE_INFO, true);
    int c = _prefs.getInt("msg_count", 0);
    _prefs.end();
    return c;
}

void WebContent::getMessage(int index, char *buf, size_t len) {
    _prefs.begin(NVS_NAMESPACE_INFO, true);
    int c = _prefs.getInt("msg_count", 0);
    if (index < 0 || index >= c) {
        buf[0] = '\0';
    } else {
        String s = _prefs.getString(("msg_s" + String(index)).c_str(), "");
        String ct = _prefs.getString(("msg_c" + String(index)).c_str(), "");
        snprintf(buf, len, "%s: %s", s.c_str(), ct.c_str());
    }
    _prefs.end();
}

void WebContent::getMessageParts(int index, char *sender, size_t senderLen, char *content, size_t contentLen) {
    _prefs.begin(NVS_NAMESPACE_INFO, true);
    int c = _prefs.getInt("msg_count", 0);
    if (index < 0 || index >= c) {
        sender[0] = '\0';
        content[0] = '\0';
    } else {
        String s = _prefs.getString(("msg_s" + String(index)).c_str(), "");
        String ct = _prefs.getString(("msg_c" + String(index)).c_str(), "");
        strncpy(sender, s.c_str(), senderLen - 1);
        sender[senderLen - 1] = '\0';
        strncpy(content, ct.c_str(), contentLen - 1);
        content[contentLen - 1] = '\0';
    }
    _prefs.end();
}

void WebContent::addMessage(const char *sender, const char *content) {
    _prefs.begin(NVS_NAMESPACE_INFO, false);
    int c = _prefs.getInt("msg_count", 0);
    if (c >= MAX_MESSAGES) {
        for (int i = 1; i < c; i++) {
            String s = _prefs.getString(("msg_s" + String(i)).c_str(), "");
            String ct = _prefs.getString(("msg_c" + String(i)).c_str(), "");
            _prefs.putString(("msg_s" + String(i - 1)).c_str(), s);
            _prefs.putString(("msg_c" + String(i - 1)).c_str(), ct);
        }
        c--;
    }
    _prefs.putString(("msg_s" + String(c)).c_str(), sender);
    _prefs.putString(("msg_c" + String(c)).c_str(), content);
    _prefs.putInt("msg_count", c + 1);
    _prefs.end();
}

void WebContent::clearMessages() {
    _prefs.begin(NVS_NAMESPACE_INFO, false);
    _prefs.putInt("msg_count", 0);
    _prefs.end();
}

void WebContent::getRecipe(char *title, size_t titleLen, char *detail, size_t detailLen) {
    String t = _get(KEY_RECIPE_TITLE);
    String d = _get(KEY_RECIPE_DETAIL);
    strncpy(title, t.c_str(), titleLen - 1);
    title[titleLen - 1] = '\0';
    strncpy(detail, d.c_str(), detailLen - 1);
    detail[detailLen - 1] = '\0';
}

void WebContent::setRecipe(const char *title, const char *detail) {
    _set(KEY_RECIPE_TITLE, title);
    _set(KEY_RECIPE_DETAIL, detail);
}

void WebContent::getWeather(char *temp, size_t tempLen, char *cond, size_t condLen, char *location, size_t locLen) {
    String t = _get(KEY_WEATHER_TEMP);
    String c = _get(KEY_WEATHER_COND);
    String l = _get(KEY_WEATHER_LOCATION);
    if (l.length() == 0) l = QWEATHER_LOCATION_LABEL;
    strncpy(temp, t.c_str(), tempLen - 1);
    temp[tempLen - 1] = '\0';
    strncpy(cond, c.c_str(), condLen - 1);
    cond[condLen - 1] = '\0';
    strncpy(location, l.c_str(), locLen - 1);
    location[locLen - 1] = '\0';
}

void WebContent::setWeather(const char *temp, const char *cond, const char *location) {
    _set(KEY_WEATHER_TEMP, temp);
    _set(KEY_WEATHER_COND, cond);
    _set(KEY_WEATHER_LOCATION, location);
}

static String _htmlHeader(const char *title) {
    return R"rawliteral(
<!DOCTYPE html>
<html><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>)rawliteral" + String(title) + R"rawliteral( - T-Cube</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:-apple-system,sans-serif;background:#1a1a2e;color:#eee;padding:16px;max-width:480px;margin:0 auto}
h2{color:#4CAF50;margin:12px 0 16px;font-size:20px;text-align:center}
.card{background:#16213e;border-radius:12px;padding:16px;margin-bottom:12px}
label{display:block;color:#aaa;font-size:13px;margin:8px 0 4px}
input,textarea{width:100%;padding:12px;margin:4px 0 10px;font-size:15px;border-radius:8px;border:1px solid #333;background:#0f3460;color:#fff;outline:none;font-family:inherit}
textarea{min-height:80px;resize:vertical}
input:focus,textarea:focus{border-color:#4CAF50}
.btn{display:block;width:100%;padding:12px;margin:8px 0;font-size:15px;font-weight:600;border:0;border-radius:8px;cursor:pointer;text-align:center;text-decoration:none;color:#fff}
.btn-green{background:#4CAF50}
.btn-blue{background:#2196F3}
.btn-red{background:#e74c3c}
.btn-orange{background:#FF9800}
.btn-sm{display:inline-block;width:auto;padding:6px 14px;font-size:13px;margin:2px}
.nav{display:flex;gap:8px;justify-content:center;margin:12px 0;flex-wrap:wrap}
.nav a{background:#0f3460;color:#eee;padding:8px 14px;border-radius:8px;text-decoration:none;font-size:13px}
.footer{text-align:center;color:#555;font-size:12px;margin:16px 0}
#msg{display:none;padding:10px;border-radius:8px;margin:8px 0;text-align:center}
input[type=range]{width:100%;margin:4px 0 10px;-webkit-appearance:none;appearance:none;height:6px;border-radius:3px;background:#0f3460;outline:none}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;appearance:none;width:24px;height:24px;border-radius:50%;background:#4CAF50;cursor:pointer}
.br-label{display:flex;justify-content:space-between;color:#aaa;font-size:12px;margin-top:-6px}
</style></head><body>
)rawliteral";
}

static String _htmlFooter() {
    return R"rawliteral(
<div class="footer">T-Cube Panel</div>
</body></html>)rawliteral";
}

static String _htmlNav() {
    return R"rawliteral(
<div class="nav">
<a href="/">Home</a>
<a href="/schedule">Schedule</a>
<a href="/pet">Pet</a>
<a href="/stickers">Stickers</a>
<a href="/messages">Messages</a>
<a href="/recipe">Recipe</a>
<a href="/weather">Weather</a>
<a href="/gamepad">Gamepad</a>
<a href="/nes">NES</a>
<a href="/log">Log</a>
<a href="/wifi">WiFi</a>
</div>
)rawliteral";
}

String WebContent::renderHomePage() {
    String page = _htmlHeader("Home");
    page += "<h2>T-Cube Panel</h2>";
    page += _htmlNav();

    String sched = _get(KEY_SCHEDULE);
    String petName = _get(KEY_PET_NAME);
    String petEmoji = _get(KEY_PET_EMOJI);
    String stickers = _get(KEY_STICKERS);
    int msgCount = getMessageCount();
    String recipe = _get(KEY_RECIPE_TITLE);
    String weatherTemp = _get(KEY_WEATHER_TEMP);
    String weatherCond = _get(KEY_WEATHER_COND);

    page += "<div class=\"card\">";
    page += "<p style=\"color:#aaa;margin-bottom:8px\">Page Overview</p>";
    page += "<p>Schedule: " + (sched.length() > 0 ? sched.substring(0, 30) + "..." : "empty") + "</p>";
    page += "<p>Pet: " + (petName.length() > 0 ? petEmoji + " " + petName : "empty") + "</p>";
    page += "<p>Stickers: " + (stickers.length() > 0 ? stickers.substring(0, 20) : "empty") + "</p>";
    page += "<p>Messages: " + String(msgCount) + "</p>";
    page += "<p>Recipe: " + (recipe.length() > 0 ? recipe : "empty") + "</p>";
    page += "<p>Weather: " + (weatherTemp.length() > 0 ? weatherTemp + "°C " + weatherCond : "empty") + "</p>";
    page += "</div>";

    page += "<div class=\"card\">";
    page += "<p style=\"color:#aaa;margin-bottom:8px\">Remote Control</p>";
    page += "<div class=\"nav\">";
    page += "<a href=\"/page/prev\" style=\"background:#FF9800\">Prev Page</a>";
    page += "<a href=\"/page/next\" style=\"background:#4CAF50\">Next Page</a>";
    page += "</div>";
    page += "</div>";

    int brIdx = display.brightnessIndex();
    const char *brLabels[] = {"Min", "Low", "Mid", "High", "Max"};
    page += "<div class=\"card\">";
    page += "<p style=\"color:#aaa;margin-bottom:8px\">Brightness</p>";
    page += "<input type=\"range\" min=\"0\" max=\"4\" value=\"" + String(brIdx) + "\" id=\"brightnessSlider\" oninput=\"setBrightness(this.value)\">";
    page += "<div class=\"br-label\"><span>Min</span><span>Low</span><span>Mid</span><span>High</span><span>Max</span></div>";
    page += "<p style=\"text-align:center;color:#4CAF50;font-size:14px;margin-top:6px\" id=\"brValue\">" + String(brLabels[brIdx]) + "</p>";
    page += "</div>";
    page += "<script>function setBrightness(v){fetch('/save/brightness',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'level='+v}).then(function(r){return r.text()}).then(function(m){document.getElementById('brValue').textContent=['Min','Low','Mid','High','Max'][parseInt(v)]})}</script>";

    page += _htmlFooter();
    return page;
}

String WebContent::renderSchedulePage() {
    String page = _htmlHeader("Schedule");
    page += "<h2>Edit Schedule</h2>";
    page += _htmlNav();
    page += "<div class=\"card\">";
    page += "<form method=\"POST\" action=\"/save/schedule\">";
    page += "<label>Schedule (one item per line)</label>";
    page += "<textarea name=\"content\" rows=\"8\">" + _get(KEY_SCHEDULE) + "</textarea>";
    page += "<button type=\"submit\" class=\"btn btn-green\">Save</button>";
    page += "</form></div>";
    page += "<a href=\"/\" class=\"btn btn-blue\" style=\"text-decoration:none\">Back to Home</a>";
    page += _htmlFooter();
    return page;
}

String WebContent::renderPetPage() {
    String page = _htmlHeader("Pet");
    page += "<h2>Edit Pet</h2>";
    page += _htmlNav();
    page += "<div class=\"card\">";
    page += "<form method=\"POST\" action=\"/save/pet\">";
    page += "<label>Pet Name</label>";
    page += "<input name=\"name\" value=\"" + _get(KEY_PET_NAME) + "\">";
    page += "<label>Pet Emoji (e.g. cat dog bunny)</label>";
    page += "<input name=\"emoji\" value=\"" + _get(KEY_PET_EMOJI) + "\">";
    page += "<button type=\"submit\" class=\"btn btn-green\">Save</button>";
    page += "</form></div>";
    page += "<div class=\"card\">";
    page += "<p style=\"color:#aaa\">Pet Photo (JPEG, reserved)</p>";
    page += "<form method=\"POST\" action=\"/upload/pet\" enctype=\"multipart/form-data\">";
    page += "<input type=\"file\" name=\"photo\" accept=\"image/jpeg\">";
    page += "<button type=\"submit\" class=\"btn btn-blue\">Upload Photo</button>";
    page += "</form></div>";
    page += "<a href=\"/\" class=\"btn btn-blue\" style=\"text-decoration:none\">Back to Home</a>";
    page += _htmlFooter();
    return page;
}

String WebContent::renderStickersPage() {
    String page = _htmlHeader("Stickers");
    page += "<h2>Edit Stickers</h2>";
    page += _htmlNav();
    page += "<div class=\"card\">";
    page += "<form method=\"POST\" action=\"/save/stickers\">";
    page += "<label>Stickers (emoji or text, one per line)</label>";
    page += "<textarea name=\"content\" rows=\"6\">" + _get(KEY_STICKERS) + "</textarea>";
    page += "<button type=\"submit\" class=\"btn btn-green\">Save</button>";
    page += "</form></div>";
    page += "<div class=\"card\">";
    page += "<p style=\"color:#aaa\">Sticker Image (JPEG, reserved)</p>";
    page += "<form method=\"POST\" action=\"/upload/stickers\" enctype=\"multipart/form-data\">";
    page += "<input type=\"file\" name=\"photo\" accept=\"image/jpeg\">";
    page += "<button type=\"submit\" class=\"btn btn-blue\">Upload Image</button>";
    page += "</form></div>";
    page += "<a href=\"/\" class=\"btn btn-blue\" style=\"text-decoration:none\">Back to Home</a>";
    page += _htmlFooter();
    return page;
}

String WebContent::renderMessagesPage() {
    String page = _htmlHeader("Messages");
    page += "<h2>Edit Messages</h2>";
    page += _htmlNav();
    page += "<div class=\"card\">";
    page += "<form method=\"POST\" action=\"/save/message\">";
    page += "<label>Sender</label>";
    page += "<input name=\"sender\" placeholder=\"e.g. Mom\">";
    page += "<label>Message</label>";
    page += "<textarea name=\"content\" rows=\"4\" placeholder=\"Write something...\"></textarea>";
    page += "<button type=\"submit\" class=\"btn btn-green\">Add Message</button>";
    page += "</form></div>";

    int c = getMessageCount();
    page += "<div class=\"card\">";
    page += "<p style=\"color:#aaa;margin-bottom:8px\">Messages (" + String(c) + ")</p>";
    for (int i = 0; i < c; i++) {
        char buf[256];
        getMessage(i, buf, sizeof(buf));
        page += "<p style=\"padding:6px 0;border-bottom:1px solid #2a2a4a\">" + String(buf) + "</p>";
    }
    page += "</div>";
    page += "<a href=\"/clear/messages\" class=\"btn btn-red\" style=\"text-decoration:none\" onclick=\"return confirm('Clear all messages?')\">Clear Messages</a>";
    page += "<a href=\"/\" class=\"btn btn-blue\" style=\"text-decoration:none;margin-top:8px\">Back to Home</a>";
    page += _htmlFooter();
    return page;
}

String WebContent::renderRecipePage() {
    String page = _htmlHeader("Recipe");
    page += "<h2>Edit Recipe</h2>";
    page += _htmlNav();
    page += "<div class=\"card\">";
    page += "<form method=\"POST\" action=\"/save/recipe\">";
    page += "<label>Recipe Title</label>";
    page += "<input name=\"title\" value=\"" + _get(KEY_RECIPE_TITLE) + "\">";
    page += "<label>Recipe Details</label>";
    page += "<textarea name=\"detail\" rows=\"8\">" + _get(KEY_RECIPE_DETAIL) + "</textarea>";
    page += "<button type=\"submit\" class=\"btn btn-green\">Save</button>";
    page += "</form></div>";
    page += "<a href=\"/\" class=\"btn btn-blue\" style=\"text-decoration:none\">Back to Home</a>";
    page += _htmlFooter();
    return page;
}

String WebContent::renderWeatherPage() {
    String page = _htmlHeader("Weather");
    page += "<h2>Edit Weather</h2>";
    page += _htmlNav();
    page += "<div class=\"card\">";
    page += "<form method=\"POST\" action=\"/save/weather\">";
    page += "<label>Location (e.g. Shanghai)</label>";
    page += "<input name=\"location\" value=\"" + _get(KEY_WEATHER_LOCATION) + "\">";
    page += "<label>Temperature (e.g. 25)</label>";
    page += "<input name=\"temp\" value=\"" + _get(KEY_WEATHER_TEMP) + "\">";
    page += "<label>Condition (晴/阴/雨)</label>";
    page += "<input name=\"cond\" value=\"" + _get(KEY_WEATHER_COND) + "\">";
    page += "<button type=\"submit\" class=\"btn btn-green\">Save</button>";
    page += "</form></div>";
    page += "<a href=\"/\" class=\"btn btn-blue\" style=\"text-decoration:none\">Back to Home</a>";
    page += _htmlFooter();
    return page;
}