#include "wifi_manager.h"
#include "weather_fetch.h"
#include "web_content.h"
#include "page_manager.h"
#include "display.h"
#include "logger.h"
#include "gamepad.h"
#include "power.h"
#include "config.h"
#include "qrcode.h"
#include <WiFi.h>
#include <Update.h>
#include <lvgl.h>
#include <SPIFFS.h>

using fs::File;

WiFiManager wifiManager;

static const char *TAG = "WiFi";

static String _htmlWiFiPage();

void WiFiManager::init() {
    WiFi.mode(WIFI_STA);
    _loadAll();
}

void WiFiManager::_loadAll() {
    _prefs.begin(WIFI_NVS_NAMESPACE, true);
    _count = _prefs.getInt("count", 0);
    if (_count > MAX_WIFI_SAVED) _count = MAX_WIFI_SAVED;
    for (int i = 0; i < _count; i++) {
        String s = _prefs.getString(("ssid" + String(i)).c_str(), "");
        String p = _prefs.getString(("pass" + String(i)).c_str(), "");
        strncpy(_entries[i].ssid, s.c_str(), sizeof(_entries[i].ssid) - 1);
        strncpy(_entries[i].pass, p.c_str(), sizeof(_entries[i].pass) - 1);
    }
    _prefs.end();
}

void WiFiManager::_saveAll() {
    _prefs.begin(WIFI_NVS_NAMESPACE, false);
    _prefs.putInt("count", _count);
    for (int i = 0; i < _count; i++) {
        _prefs.putString(("ssid" + String(i)).c_str(), _entries[i].ssid);
        _prefs.putString(("pass" + String(i)).c_str(), _entries[i].pass);
    }
    _prefs.end();
}

bool WiFiManager::hasSavedCredentials() { return _count > 0; }
int WiFiManager::savedCount() { return _count; }
WiFiEntry WiFiManager::getEntry(int index) {
    WiFiEntry empty = {0};
    if (index < 0 || index >= _count) return empty;
    return _entries[index];
}

bool WiFiManager::addEntry(const char *ssid, const char *pass) {
    for (int i = 0; i < _count; i++) {
        if (strcmp(_entries[i].ssid, ssid) == 0) {
            strncpy(_entries[i].pass, pass, sizeof(_entries[i].pass) - 1);
            _saveAll();
            return true;
        }
    }
    if (_count >= MAX_WIFI_SAVED) return false;
    strncpy(_entries[_count].ssid, ssid, sizeof(_entries[_count].ssid) - 1);
    strncpy(_entries[_count].pass, pass, sizeof(_entries[_count].pass) - 1);
    _count++;
    _saveAll();
    return true;
}

void WiFiManager::removeEntry(int index) {
    if (index < 0 || index >= _count) return;
    for (int i = index; i < _count - 1; i++) {
        _entries[i] = _entries[i + 1];
    }
    _count--;
    _saveAll();
    if (_currentIndex == index) _currentIndex = -1;
    else if (_currentIndex > index) _currentIndex--;
}

void WiFiManager::clearAll() {
    _count = 0;
    _currentIndex = -1;
    _saveAll();
}

bool WiFiManager::connect() {
    for (int i = 0; i < _count; i++) {
        WiFi.mode(WIFI_AP_STA);
        WiFi.begin(_entries[i].ssid, _entries[i].pass);
        unsigned long start = millis();
        while (WiFi.status() != WL_CONNECTED) {
            if (millis() - start > WIFI_TIMEOUT_MS) break;
            delay(100);
        }
        if (WiFi.status() == WL_CONNECTED) {
            _connected = true;
            _currentIndex = i;
            return true;
        }
    }
    _connected = false;
    _currentIndex = -1;
    return false;
}

bool WiFiManager::connect(int index) {
    if (index < 0 || index >= _count) return false;
    WiFi.mode(WIFI_AP_STA);
    WiFi.begin(_entries[index].ssid, _entries[index].pass);
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - start > WIFI_TIMEOUT_MS) {
            _connected = false;
            return false;
        }
        delay(100);
    }
    _connected = true;
    _currentIndex = index;
    return true;
}

bool WiFiManager::isConnected() {
    _connected = (WiFi.status() == WL_CONNECTED);
    return _connected;
}

void WiFiManager::reconnect() {
    _connected = false;
    if (_currentIndex >= 0 && _currentIndex < _count) {
        WiFi.mode(WIFI_STA);
        WiFi.begin(_entries[_currentIndex].ssid, _entries[_currentIndex].pass);
    }
}

String WiFiManager::localIP() {
    return WiFi.localIP().toString();
}

void WiFiManager::disconnect() {
    WiFi.disconnect(true);
    _connected = false;
}

// ================ Web Server ================

static void _handleRoot() {
    wifiManager._server.send(200, "text/html; charset=utf-8", webContent.renderHomePage());
}

static void _handleSchedule() {
    wifiManager._server.send(200, "text/html; charset=utf-8", webContent.renderSchedulePage());
}

static void _handlePet() {
    wifiManager._server.send(200, "text/html; charset=utf-8", webContent.renderPetPage());
}

static void _handleStickers() {
    wifiManager._server.send(200, "text/html; charset=utf-8", webContent.renderStickersPage());
}

static void _handleMessages() {
    wifiManager._server.send(200, "text/html; charset=utf-8", webContent.renderMessagesPage());
}

static void _handleRecipe() {
    wifiManager._server.send(200, "text/html; charset=utf-8", webContent.renderRecipePage());
}

static void _handleWeather() {
    wifiManager._server.send(200, "text/html; charset=utf-8", webContent.renderWeatherPage());
}

static void _handleWiFi() {
    wifiManager._server.send(200, "text/html; charset=utf-8", _htmlWiFiPage());
}

static void _handleSaveWiFi() {
    if (wifiManager._server.hasArg("ssid")) {
        String ssid = wifiManager._server.arg("ssid");
        String pass = wifiManager._server.hasArg("pass") ? wifiManager._server.arg("pass") : "";
        wifiManager.addEntry(ssid.c_str(), pass.c_str());
        wifiManager._server.send(200, "text/plain", "Saved!");
    } else {
        wifiManager._server.send(400, "text/plain", "SSID required");
    }
}

static void _handleDeleteWiFi() {
    if (wifiManager._server.hasArg("index")) {
        int idx = wifiManager._server.arg("index").toInt();
        wifiManager.removeEntry(idx);
        wifiManager._server.send(200, "text/plain", "Deleted");
    }
}

static void _handleConnectWiFi() {
    if (wifiManager._server.hasArg("index")) {
        int idx = wifiManager._server.arg("index").toInt();
        if (idx >= 0 && idx < wifiManager._count) {
            bool ok = wifiManager.connect(idx);
            wifiManager._server.send(200, "text/plain", ok ? "Connected!" : "Failed");
        }
    }
}

static void _handleSaveSchedule() {
    if (wifiManager._server.hasArg("content")) {
        webContent.setSchedule(wifiManager._server.arg("content").c_str());
        wifiManager._server.sendHeader("Location", "/schedule");
        wifiManager._server.send(303);
    }
}

static void _handleSavePet() {
    String name = wifiManager._server.hasArg("name") ? wifiManager._server.arg("name") : "";
    String emoji = wifiManager._server.hasArg("emoji") ? wifiManager._server.arg("emoji") : "";
    webContent.setPet(name.c_str(), emoji.c_str());
    wifiManager._server.sendHeader("Location", "/pet");
    wifiManager._server.send(303);
}

static void _handleSaveStickers() {
    if (wifiManager._server.hasArg("content")) {
        webContent.setStickers(wifiManager._server.arg("content").c_str());
        wifiManager._server.sendHeader("Location", "/stickers");
        wifiManager._server.send(303);
    }
}

static void _handleSaveMessage() {
    String sender = wifiManager._server.hasArg("sender") ? wifiManager._server.arg("sender") : "";
    String content = wifiManager._server.hasArg("content") ? wifiManager._server.arg("content") : "";
    if (sender.length() > 0 && content.length() > 0) {
        webContent.addMessage(sender.c_str(), content.c_str());
    }
    wifiManager._server.sendHeader("Location", "/messages");
    wifiManager._server.send(303);
}

static void _handleClearMessages() {
    webContent.clearMessages();
    wifiManager._server.sendHeader("Location", "/messages");
    wifiManager._server.send(303);
}

static void _handleSaveRecipe() {
    String title = wifiManager._server.hasArg("title") ? wifiManager._server.arg("title") : "";
    String detail = wifiManager._server.hasArg("detail") ? wifiManager._server.arg("detail") : "";
    webContent.setRecipe(title.c_str(), detail.c_str());
    wifiManager._server.sendHeader("Location", "/recipe");
    wifiManager._server.send(303);
}

static void _handleSaveWeather() {
    String temp = wifiManager._server.hasArg("temp") ? wifiManager._server.arg("temp") : "";
    String cond = wifiManager._server.hasArg("cond") ? wifiManager._server.arg("cond") : "";
    String location = wifiManager._server.hasArg("location") ? wifiManager._server.arg("location") : "";
    webContent.setWeather(temp.c_str(), cond.c_str(), location.c_str());
    wifiManager._server.sendHeader("Location", "/weather");
    wifiManager._server.send(303);
}

static void _handlePageNext() {
    pageManager.next();
    wifiManager._server.sendHeader("Location", "/");
    wifiManager._server.send(303);
}

static void _handlePagePrev() {
    int cur = pageManager.currentPage();
    int prev = (cur - 1 + PAGE_COUNT) % PAGE_COUNT;
    pageManager.goTo(prev);
    wifiManager._server.sendHeader("Location", "/");
    wifiManager._server.send(303);
}

static void _handlePageID() {
    String uri = wifiManager._server.uri();
    int id = uri.substring(6).toInt();
    if (id >= 0 && id < PAGE_COUNT) {
        pageManager.goTo(id);
    }
    wifiManager._server.sendHeader("Location", "/");
    wifiManager._server.send(303);
}

static void _handleSaveBrightness() {
    if (wifiManager._server.hasArg("level")) {
        int level = wifiManager._server.arg("level").toInt();
        display.setBrightnessIndex(level);
        wifiManager._server.send(200, "text/plain", "OK");
    } else {
        wifiManager._server.send(400, "text/plain", "Missing level");
    }
}

static void _handleQR() {
    String data = wifiManager._server.arg("d");
    if (data.length() == 0) {
        wifiManager._server.send(400, "text/plain", "Missing data");
        return;
    }

    uint8_t qrcodeData[qrcode_getBufferSize(4)];
    QRCode qr;
    if (qrcode_initText(&qr, qrcodeData, 4, ECC_LOW, data.c_str()) != 0) {
        wifiManager._server.send(500, "text/plain", "QR generation failed");
        return;
    }

    int m = qr.size;
    int qz = 2;
    int ms = 4;
    int w = (m + qz * 2) * ms;
    int rowSize = ((w + 31) / 32) * 4;
    int paletteOff = 14 + 40;
    int dataOff = paletteOff + 8;
    int fSize = dataOff + rowSize * w;

    uint8_t *bmp = (uint8_t *)malloc(fSize);
    if (!bmp) {
        wifiManager._server.send(500, "text/plain", "Out of memory");
        return;
    }

    memset(bmp, 0, fSize);
    // BITMAPFILEHEADER
    bmp[0] = 0x42; bmp[1] = 0x4D;  // "BM"
    memcpy(bmp + 2, &fSize, 4);     // file size
    memset(bmp + 6, 0, 4);          // reserved
    memcpy(bmp + 10, &dataOff, 4);  // offset to pixel data
    // BITMAPINFOHEADER
    int biSize = 40;
    memcpy(bmp + 14, &biSize, 4);
    memcpy(bmp + 18, &w, 4);        // width
    int negH = -w;                    // negative height = top-down
    memcpy(bmp + 22, &negH, 4);     // height
    uint16_t planes = 1;
    memcpy(bmp + 26, &planes, 2);
    uint16_t bpp = 1;
    memcpy(bmp + 28, &bpp, 2);
    // compression = 0 (BI_RGB), already zeroed
    // color table: white, black (BGRA format)
    bmp[paletteOff + 0] = 0xFF; bmp[paletteOff + 1] = 0xFF; bmp[paletteOff + 2] = 0xFF; bmp[paletteOff + 3] = 0x00;  // white
    bmp[paletteOff + 4] = 0x00; bmp[paletteOff + 5] = 0x00; bmp[paletteOff + 6] = 0x00; bmp[paletteOff + 7] = 0x00;  // black

    // pixel data
    for (int y = 0; y < w; y++) {
        int bytePos = dataOff + y * rowSize;
        for (int x = 0; x < w; x++) {
            int mx = x / ms - qz;
            int my = y / ms - qz;
            bool dark = false;
            if (mx >= 0 && mx < m && my >= 0 && my < m) {
                dark = qrcode_getModule(&qr, my, mx);
            }
            if (!dark) {
                bmp[bytePos + (x / 8)] |= (0x80 >> (x % 8));
            }
        }
    }

    wifiManager._server.send(200, "image/bmp", String((const char *)bmp, fSize));
    free(bmp);
}

static void _handleClose() {
    wifiManager._portalClosed = true;
    wifiManager._server.send(200, "text/plain", "closed");
}

static void _handleOTAGet() {
    String page = R"rawliteral(
<!DOCTYPE html>
<html><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>T-Cube OTA Update</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:-apple-system,sans-serif;background:#1a1a2e;color:#eee;padding:16px;max-width:480px;margin:0 auto}
h2{color:#4CAF50;margin:12px 0 16px;font-size:20px;text-align:center}
.card{background:#16213e;border-radius:12px;padding:16px;margin-bottom:12px}
input[type=file]{width:100%;padding:12px;margin:6px 0;font-size:15px;border-radius:8px;border:1px solid #333;background:#0f3460;color:#fff}
.btn{display:block;width:100%;padding:12px;margin:8px 0;font-size:15px;font-weight:600;border:0;border-radius:8px;cursor:pointer}
.btn-green{background:#4CAF50;color:#fff}
.btn-red{background:#e74c3c;color:#fff}
#msg{display:none;padding:10px;border-radius:8px;margin:8px 0;text-align:center}
</style></head><body>
<h2>Firmware Update</h2>
<div id="msg"></div>
<div class="card">
<p style="color:#aaa;margin-bottom:12px">Select firmware (.bin) file to upload:</p>
<input type="file" id="fw" accept=".bin">
<button class="btn btn-green" onclick="doUpdate()">Upload & Update</button>
</div>
<a href="/" class="btn btn-red" style="text-decoration:none">Back</a>
<script>
function showMsg(t,c){var m=document.getElementById('msg');m.style.display='block';m.textContent=t;m.style.background=c}
function doUpdate(){var f=document.getElementById('fw');if(!f.files[0]){showMsg('Please select a file','#b71c1c');return}
var d=new FormData();d.append('fw',f.files[0]);var x=new XMLHttpRequest();
x.upload.onprogress=function(e){if(e.lengthComputable){showMsg('Uploading: '+Math.round(e.loaded/e.total*100)+'%','#1b5e20')}}
x.onload=function(){showMsg(x.responseText,x.status==200?'#1b5e20':'#b71c1c')}
x.onerror=function(){showMsg('Upload failed','#b71c1c')}
x.open('POST','/ota',true);x.send(d)}
</script>
</body></html>)rawliteral";
    wifiManager._server.send(200, "text/html", page);
}

static void _handleOTAPost() {
    wifiManager._server.send(200, "text/plain", "Update complete! Rebooting...");
    delay(500);
    ESP.restart();
}

static void _handleOTAUpload() {
    HTTPUpload &upload = wifiManager._server.upload();
    if (upload.status == UPLOAD_FILE_START) {
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
            LOGE(TAG, "OTA begin failed: %d", Update.getError());
        }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
            LOGE(TAG, "OTA write failed: %d", Update.getError());
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (!Update.end(true)) {
            LOGE(TAG, "OTA end failed: %d", Update.getError());
        }
    }
}

static String _formatSize(uint32_t bytes) {
    if (bytes >= 1024 * 1024)
        return String((float)bytes / (1024.0f * 1024.0f), 1) + " MB";
    if (bytes >= 1024)
        return String(bytes / 1024) + " KB";
    return String(bytes) + " B";
}

static const char *CART_SVG =
    "<svg viewBox='0 0 60 84' width='42' height='59'>"
    "<rect x='2' y='2' width='56' height='80' rx='3' fill='#5a5a5a' stroke='#888' stroke-width='1'/>"
    "<rect x='8' y='6' width='44' height='22' rx='2' fill='#3a3a3a'/>"
    "<rect x='14' y='10' width='32' height='14' rx='1' fill='#1a1a1a'/>"
    "<rect x='6' y='34' width='48' height='40' rx='2' fill='#6a6a6a'/>"
    "<rect x='18' y='42' width='24' height='20' rx='1' fill='#2a2a2a'/>"
    "<rect x='22' y='48' width='16' height='8' fill='#0a0a0a'/>"
    "<text x='30' y='80' text-anchor='middle' font-size='7' fill='#999' font-family='monospace'>NES</text>"
    "</svg>";

static String _htmlNesPage() {
    SPIFFS.begin(true, "/nor");

    String cartHtml = "";
    int cartCount = 0;
    File root = SPIFFS.open("/");
    File file = root.openNextFile();
    while (file) {
        String name = file.name();
        if (name.endsWith(".nes") || name.endsWith(".NES")) {
            int slash = name.lastIndexOf('/');
            String dispName = (slash >= 0) ? name.substring(slash + 1) : name;
            String displayLabel = dispName;
            int dot = displayLabel.lastIndexOf('.');
            if (dot > 0) displayLabel = displayLabel.substring(0, dot);
            displayLabel.replace("<", "&lt;");
            displayLabel.replace(">", "&gt;");

            cartHtml += "<div class='cart-card'>";
            cartHtml += CART_SVG;
            cartHtml += "<div class='cart-name'>" + displayLabel + "</div>";
            cartHtml += "<div class='cart-size'>" + _formatSize(file.size()) + "</div>";
            cartHtml += "<button class='cart-del' onclick=\"deleteRom('" + dispName + "')\">Del</button>";
            cartHtml += "</div>";
            cartCount++;
        }
        file = root.openNextFile();
    }

    if (cartCount == 0) {
        cartHtml = "<div class='empty'>No cartridges uploaded yet</div>";
    }

    uint32_t totalBytes = SPIFFS.totalBytes();
    uint32_t usedBytes = SPIFFS.usedBytes();
    uint32_t freeBytes = totalBytes - usedBytes;
    int pct = (totalBytes > 0) ? (int)((usedBytes * 100) / totalBytes) : 0;

    String spaceText = _formatSize(usedBytes) + " / " + _formatSize(totalBytes)
                     + "  (" + _formatSize(freeBytes) + " free)";

    String html = R"rawliteral(<!DOCTYPE html>
<html><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>T-Cube NES</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:-apple-system,sans-serif;background:#1a1a2e;color:#eee;padding:16px;max-width:600px;margin:0 auto}
h2{color:#FF6B9D;margin:12px 0 16px;font-size:20px;text-align:center}
.nav{display:flex;gap:8px;justify-content:center;margin:12px 0;flex-wrap:wrap}
.nav a{background:#0f3460;color:#eee;padding:8px 14px;border-radius:8px;text-decoration:none;font-size:13px}
.card{background:#16213e;border-radius:12px;padding:16px;margin-bottom:12px}
.space-bar{background:#0f3460;border-radius:8px;height:26px;overflow:hidden;position:relative;margin:4px 0}
.space-used{background:linear-gradient(90deg,#4CAF50,#FF9800,#e74c3c);height:100%;border-radius:8px;transition:width .3s}
.space-text{position:absolute;top:0;left:0;right:0;bottom:0;display:flex;align-items:center;justify-content:center;font-size:12px;font-weight:600;color:#fff;text-shadow:0 0 4px rgba(0,0,0,.9)}
.cart-grid{display:grid;grid-template-columns:repeat(4,1fr);gap:10px}
.cart-card{background:#16213e;border-radius:10px;padding:10px 6px;text-align:center}
.cart-card svg{display:block;margin:0 auto 6px}
.cart-name{font-size:11px;color:#ccc;word-break:break-all;line-height:1.3;margin-bottom:4px;max-height:30px;overflow:hidden}
.cart-size{font-size:10px;color:#666;margin-bottom:6px}
.cart-del{background:#e74c3c;color:#fff;border:0;border-radius:6px;padding:4px 8px;font-size:11px;cursor:pointer;width:100%}
.cart-del:active{transform:scale(.95)}
.empty{text-align:center;color:#666;padding:40px 0}
input[type=file]{width:100%;padding:12px;margin:6px 0;font-size:15px;border-radius:8px;border:1px solid #333;background:#0f3460;color:#fff}
.btn{display:block;width:100%;padding:12px;margin:8px 0;font-size:15px;font-weight:600;border:0;border-radius:8px;cursor:pointer;text-align:center;text-decoration:none}
.btn-green{background:#4CAF50;color:#fff}
.btn-blue{background:#2196F3;color:#fff}
#msg{display:none;padding:10px;border-radius:8px;margin:8px 0;text-align:center}
.play-link{display:block;text-align:center;background:#FF6B9D;color:#fff;padding:12px;border-radius:8px;text-decoration:none;font-weight:600;margin:8px 0}
</style></head><body>
<h2>NES Cartridges</h2>
<div class="nav">
<a href="/">Home</a>
<a href="/gamepad">Gamepad</a>
<a href="/wifi">WiFi</a>
<a href="/ota">OTA</a>
</div>
<div id="msg"></div>
<div class="card">
<div class="space-bar">
<div class="space-used" style="width:)rawliteral";
    html += String(pct);
    html += R"rawliteral(%"></div>
<div class="space-text">)rawliteral";
    html += spaceText;
    html += R"rawliteral(</div>
</div>
</div>)rawliteral";

    html += "<div class='card'>";
    if (cartCount > 0) {
        html += "<p style='color:#aaa;margin-bottom:8px;font-size:13px'>" + String(cartCount) + " cartridge(s)</p>";
    }
    html += "<div class='cart-grid'>";
    html += cartHtml;
    html += "</div></div>";

    html += R"rawliteral(<div class="card">
<p style="color:#aaa;margin-bottom:8px">Upload NES ROM (.nes)</p>
<input type="file" id="romFile" accept=".nes">
<button class="btn btn-green" onclick="uploadRom()">Upload</button>
</div>
<a href="/page/7" class="play-link">Play on T-Cube</a>
<div class="card">
<p style="color:#FF6B9D;font-weight:600;margin-bottom:8px">Controls</p>
<p style="color:#aaa;font-size:12px;line-height:1.6">
Web Gamepad → NES: UP/DOWN/LEFT/RIGHT / A / B / SELECT / START<br>
Watch BOOT → A &nbsp; Watch BTN2 → B<br>
Hold SELECT+START (web) or BOOT+BTN2 (watch) → Exit
</p>
</div>
<script>
function showMsg(t,ok){var m=document.getElementById('msg');m.style.display='block';m.textContent=t;m.style.background=ok?'#1b5e20':'#b71c1c';setTimeout(function(){m.style.display='none'},3000)}
function uploadRom(){var f=document.getElementById('romFile');if(!f.files[0]){showMsg('Select a .nes file',false);return}
var d=new FormData();d.append('rom',f.files[0]);var x=new XMLHttpRequest();
x.upload.onprogress=function(e){if(e.lengthComputable){showMsg('Uploading: '+Math.round(e.loaded/e.total*100)+'%',true)}}
x.onload=function(){if(x.status==200||x.status==303){showMsg('Upload complete!',true);setTimeout(function(){location.reload()},1500)}else{showMsg(x.responseText,false)}}
x.onerror=function(){showMsg('Upload failed',false)}
x.open('POST','/nes/upload',true);x.send(d)}
function deleteRom(name){if(!confirm('Delete '+name+'?'))return;
fetch('/nes/delete',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'name='+encodeURIComponent(name)}).then(function(r){return r.text()}).then(function(m){showMsg(m,true);setTimeout(function(){location.reload()},1500)})}
</script>
</body></html>)rawliteral";

    return html;
}

static void _handleNes() {
    wifiManager._server.send(200, "text/html; charset=utf-8", _htmlNesPage());
}

static File _nesUploadFile;
static bool _nesUploadError = false;

static void _handleNesUploadPost() {
    if (_nesUploadError) {
        _nesUploadError = false;
        wifiManager._server.send(400, "text/plain", "Upload failed");
    } else {
        wifiManager._server.sendHeader("Location", "/nes");
        wifiManager._server.send(303);
    }
}

static void _handleNesUpload() {
    HTTPUpload &upload = wifiManager._server.upload();
    if (upload.status == UPLOAD_FILE_START) {
        String filename = upload.filename;
        int slash = filename.lastIndexOf('/');
        if (slash >= 0) filename = filename.substring(slash + 1);
        slash = filename.lastIndexOf('\\');
        if (slash >= 0) filename = filename.substring(slash + 1);

        if (!filename.endsWith(".nes") && !filename.endsWith(".NES")) {
            _nesUploadError = true;
            LOGW(TAG, "NES upload rejected: not .nes (%s)", filename.c_str());
            return;
        }

        SPIFFS.begin(true, "/nor");
        String path = "/" + filename;
        // SPIFFS max object name is 32 bytes, truncate if needed
        int dot = path.lastIndexOf('.');
        if (dot > 0) {
            String ext = path.substring(dot);
            String base = path.substring(0, dot);
            if (base.length() + ext.length() > 31) {
                int maxBase = 31 - ext.length();
                if (maxBase < 1) maxBase = 1;
                path = base.substring(0, maxBase) + ext;
            }
        } else if (path.length() > 31) {
            path = path.substring(0, 31);
        }
        _nesUploadFile = SPIFFS.open(path, "w");
        if (!_nesUploadFile) {
            _nesUploadError = true;
            LOGE(TAG, "Failed to create: %s", path.c_str());
        }
        LOGI(TAG, "NES upload start: %s", path.c_str());
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (_nesUploadFile) {
            size_t written = _nesUploadFile.write(upload.buf, upload.currentSize);
            if (written != upload.currentSize) {
                _nesUploadError = true;
                LOGE(TAG, "SPIFFS write failed (full?)");
                _nesUploadFile.close();
                _nesUploadFile = File();
            }
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (_nesUploadFile) {
            _nesUploadFile.close();
            LOGI(TAG, "NES upload complete: %s (%u bytes)",
                 upload.filename.c_str(), (unsigned)upload.totalSize);
        }
    }
}

static void _handleNesDelete() {
    String filename = wifiManager._server.arg("name");
    int slash = filename.lastIndexOf('/');
    if (slash >= 0) filename = filename.substring(slash + 1);

    SPIFFS.begin(true, "/nor");
    String path = "/" + filename;
    if (SPIFFS.remove(path)) {
        LOGI(TAG, "NES ROM deleted: %s", filename.c_str());
        wifiManager._server.send(200, "text/plain", "Deleted");
    } else {
        wifiManager._server.send(404, "text/plain", "Not found");
    }
}

void WiFiManager::_registerRoutes() {
    _server.on("/", _handleRoot);
    _server.on("/schedule", _handleSchedule);
    _server.on("/pet", _handlePet);
    _server.on("/stickers", _handleStickers);
    _server.on("/messages", _handleMessages);
    _server.on("/recipe", _handleRecipe);
    _server.on("/weather", _handleWeather);
    _server.on("/wifi", _handleWiFi);
    _server.on("/save", HTTP_POST, _handleSaveWiFi);
    _server.on("/delete", HTTP_POST, _handleDeleteWiFi);
    _server.on("/connect", HTTP_POST, _handleConnectWiFi);
    _server.on("/save/schedule", HTTP_POST, _handleSaveSchedule);
    _server.on("/save/pet", HTTP_POST, _handleSavePet);
    _server.on("/save/stickers", HTTP_POST, _handleSaveStickers);
    _server.on("/save/message", HTTP_POST, _handleSaveMessage);
    _server.on("/clear/messages", _handleClearMessages);
    _server.on("/save/recipe", HTTP_POST, _handleSaveRecipe);
    _server.on("/save/weather", HTTP_POST, _handleSaveWeather);
    loggerRegisterRoutes(_server);
    gamepad.registerRoutes(_server);
    powerManager.registerRoutes(_server);
    _server.on("/page/next", _handlePageNext);
    _server.on("/page/prev", _handlePagePrev);
    for (int i = 0; i < PAGE_COUNT; i++) {
        _server.on(String("/page/") + i, HTTP_GET, _handlePageID);
    }
    _server.on("/close", _handleClose);
    _server.on("/qr", _handleQR);
    _server.on("/save/brightness", HTTP_POST, _handleSaveBrightness);
    _server.on("/ota", HTTP_GET, _handleOTAGet);
    _server.on("/ota", HTTP_POST, _handleOTAPost, _handleOTAUpload);
    _server.on("/nes", _handleNes);
    _server.on("/nes/upload", HTTP_POST, _handleNesUploadPost, _handleNesUpload);
    _server.on("/nes/delete", HTTP_POST, _handleNesDelete);
}

void WiFiManager::startWebServer() {
    _registerRoutes();
    _server.begin();
}

void WiFiManager::handleClient() {
    _server.handleClient();
}

void WiFiManager::startConfigPortal() {
    _portalClosed = false;
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS);
    _dns.start(53, "*", WiFi.softAPIP());
    _apActive = true;
}

void WiFiManager::portalTick() {
    if (!_apActive) return;
    handleClient();
    _dns.processNextRequest();
    if (_portalClosed) {
        stopConfigPortal();
    }
}

void WiFiManager::stopConfigPortal() {
    _dns.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    _apActive = false;
}

// ================ HTML Pages ================

static String _htmlWiFiPage() {
    String listHtml = "";
    if (wifiManager._count == 0) {
        listHtml = "<p style=\"text-align:center;color:#aaa\">No WiFi saved yet</p>";
    } else {
        for (int i = 0; i < wifiManager._count; i++) {
            String ssid = wifiManager._entries[i].ssid;
            ssid.replace("\\", "\\\\");
            ssid.replace("\"", "\\\"");
            ssid.replace(">", "&gt;");
            ssid.replace("<", "&lt;");
            bool connected = (i == wifiManager._currentIndex && wifiManager.isConnected());
            listHtml += "<div class=\"item\"><div><div class=\"ssid\">" + ssid + "</div>"
                "<div class=\"status " + String(connected ? "connected" : "") + "\">"
                + String(connected ? "Connected" : "Saved") + "</div></div>"
                "<div><button class=\"btn btn-sm btn-blue\" onclick=\"connectWifi(" + String(i) + ")\">Connect</button> "
                "<button class=\"btn btn-sm btn-red\" onclick=\"deleteWifi(" + String(i) + ")\">Delete</button></div></div>";
        }
    }

    String ip = WiFi.softAPIP().toString();
    String apData = "WIFI%3AS%3AT-Cube%3BT%3AWPA%3BP%3A12345678%3B%3B";
    String urlData = "http%3A%2F%2F" + ip + "%2F";

    return R"rawliteral(
<!DOCTYPE html>
<html><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>T-Cube WiFi</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:-apple-system,sans-serif;background:#1a1a2e;color:#eee;padding:16px;max-width:480px;margin:0 auto}
h2{color:#4CAF50;margin:12px 0 16px;font-size:20px;text-align:center}
.card{background:#16213e;border-radius:12px;padding:16px;margin-bottom:12px}
input{width:100%;padding:12px;margin:6px 0;font-size:15px;border-radius:8px;border:1px solid #333;background:#0f3460;color:#fff;outline:none}
input:focus{border-color:#4CAF50}
.btn{display:block;width:100%;padding:12px;margin:8px 0;font-size:15px;font-weight:600;border:0;border-radius:8px;cursor:pointer;text-align:center;text-decoration:none}
.btn-green{background:#4CAF50;color:#fff}
.btn-red{background:#e74c3c;color:#fff}
.btn-blue{background:#2196F3;color:#fff}
.btn-sm{display:inline-block;width:auto;padding:6px 14px;font-size:13px;margin:2px}
.item{display:flex;align-items:center;justify-content:space-between;padding:10px 0;border-bottom:1px solid #2a2a4a}
.item:last-child{border-bottom:0}
.ssid{font-size:15px;font-weight:500}
.status{font-size:11px;color:#aaa;margin-top:2px}
.connected{color:#4CAF50;font-weight:600}
.footer{text-align:center;color:#555;font-size:12px;margin-top:20px}
#msg{display:none;padding:10px;border-radius:8px;margin:8px 0;text-align:center}
.nav{display:flex;gap:8px;justify-content:center;margin:12px 0;flex-wrap:wrap}
.nav a{background:#0f3460;color:#eee;padding:8px 14px;border-radius:8px;text-decoration:none;font-size:13px}
.qr-grid{display:flex;gap:16px;justify-content:center;flex-wrap:wrap}
.qr-card{text-align:center;background:#0f3460;border-radius:12px;padding:12px;flex:1;min-width:140px}
.qr-card img{width:150px;height:150px;border-radius:8px;background:#fff;padding:4px}
.qr-card p{color:#ccc;font-size:13px;margin-top:8px}
.qr-label{color:#4CAF50;font-size:14px;font-weight:600;margin-bottom:6px}
</style></head><body>
<h2>T-Cube WiFi</h2>
<div id="msg"></div>
<div class="nav">
<a href="/">Home</a>
<a href="/schedule">Schedule</a>
<a href="/pet">Pet</a>
<a href="/stickers">Stickers</a>
<a href="/messages">Messages</a>
<a href="/recipe">Recipe</a>
<a href="/weather">Weather</a>
<div class="card">)rawliteral" + listHtml + R"rawliteral(</div>
<div class="card">
<form id="addForm" onsubmit="return addWifi()">
<input name="ssid" id="ssid" placeholder="WiFi Name (SSID)" required autocomplete="off">
<input type="password" name="pass" id="pass" placeholder="Password" autocomplete="off">
<button type="submit" class="btn btn-green">Save & Connect</button>
</form>
</div>
<div class="card">
<div class="qr-grid">
<div class="qr-card">
<div class="qr-label">AP Mode</div>
<img src="/qr?d=)rawliteral" + apData + R"rawliteral(" alt="AP QR">
<p>Scan to connect to <b>T-Cube</b></p>
</div>
<div class="qr-card">
<div class="qr-label">Web URL</div>
<img src="/qr?d=)rawliteral" + urlData + R"rawliteral(" alt="URL QR">
<p>Scan to open <b>http://)rawliteral" + ip + R"rawliteral(/)</b></p>
</div>
</div>
</div>
<p class="footer">Close this page when done. Device will auto-connect.</p>
<button class="btn btn-red" onclick="closePortal()" style="margin-top:12px">Close & Exit</button>
<a href="/ota" class="btn btn-blue" style="margin-top:8px;text-decoration:none">OTA Update</a>
<script>
function showMsg(text,ok){var m=document.getElementById('msg');m.style.display='block';m.textContent=text;m.style.background=ok?'#1b5e20':'#b71c1c';setTimeout(function(){m.style.display='none'},3000)}
function addWifi(){var s=document.getElementById('ssid').value;var p=document.getElementById('pass').value;fetch('/save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'ssid='+encodeURIComponent(s)+'&pass='+encodeURIComponent(p)}).then(function(r){return r.text()}).then(function(m){showMsg(m,true);location.reload()});document.getElementById('ssid').value='';document.getElementById('pass').value='';return false}
function deleteWifi(i){if(!confirm('Delete this WiFi?'))return;fetch('/delete',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'index='+i).then(function(r){return r.text()}).then(function(m){showMsg(m,true);location.reload()})}
function connectWifi(i){fetch('/connect',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'index='+i).then(function(r){return r.text()}).then(function(m){showMsg(m,true);setTimeout(function(){location.reload()},2000)})}
function closePortal(){fetch('/close').then(function(r){return r.text()}).then(function(m){document.body.innerHTML='<div style="text-align:center;padding:40px;color:#aaa"><h2>Closed</h2><p>'+m+'</p></div>'})}
</script>
</body></html>
)rawliteral";
}