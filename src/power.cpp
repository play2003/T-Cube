#include "power.h"
#include "display.h"
#include "wifi_manager.h"
#include "battery.h"
#include "logger.h"
#include <WiFi.h>
#include <esp_sleep.h>
#include <esp_system.h>
#include <driver/gpio.h>
#include <time.h>
#include "soc/usb_serial_jtag_struct.h"

static const char *TAG = "Power";

PowerManager powerManager;

static bool _timeValid() {
    time_t t = time(nullptr);
    return t > TS_VALID_THRESHOLD;
}

static void _fmtTs(uint32_t ts, char *out, size_t n) {
    if (ts < TS_VALID_THRESHOLD) {
        snprintf(out, n, "未同步");
        return;
    }
    time_t t = ts;
    struct tm ti;
    localtime_r(&t, &ti);
    strftime(out, n, "%Y-%m-%d %H:%M", &ti);
}

static const char *_reasonText(uint8_t reason) {
    switch (reason) {
        case 0: return "上电";
        case 1: return "欠压复位";
        default: return "软复位";
    }
}

void PowerManager::init() {
    _lastActivity = millis();
    _awake = true;
    _currentFreq = getCpuFrequencyMhz();
    WiFi.setSleep(true);

    _loadLog();

    esp_reset_reason_t reason = esp_reset_reason();
    bool isBootEvent = (reason == ESP_RST_POWERON || reason == ESP_RST_BROWNOUT ||
                        reason == ESP_RST_SW || reason == ESP_RST_EXT ||
                        reason == ESP_RST_PANIC || reason == ESP_RST_INT_WDT ||
                        reason == ESP_RST_TASK_WDT);
    if (isBootEvent) {
        PowerBootRecord rec;
        memset(&rec, 0, sizeof(rec));
        rec.timestamp = _timeValid() ? (uint32_t)time(nullptr) : 0;
        rec.battMv = battery.readMillivolts();
        rec.reason = (reason == ESP_RST_POWERON) ? 0 : (reason == ESP_RST_BROWNOUT) ? 1 : 2;
        _appendBootRecord(rec);
        _bootTotal++;
        _saveLog();
        LOGI(TAG, "Boot recorded: mv=%u reason=%u ts=%u", rec.battMv, rec.reason, rec.timestamp);
    }
}

int PowerManager::currentBattMv() {
    return battery.readMillivolts();
}

void PowerManager::_loadLog() {
    _prefs.begin(NVS_NAMESPACE_POWER, true);
    _bootTotal = _prefs.getUInt(POWER_BOOT_TOTAL_KEY, 0);
    _lastOnlineTs = _prefs.getUInt(POWER_LAST_ONLINE_KEY, 0);
    size_t sz = _prefs.getBytes(POWER_LOG_KEY, nullptr, 0);
    if (sz >= sizeof(PowerBootRecord) && sz <= sizeof(_log) &&
        sz % sizeof(PowerBootRecord) == 0) {
        _prefs.getBytes(POWER_LOG_KEY, _log, sz);
        _logCount = sz / sizeof(PowerBootRecord);
    }
    _prefs.end();
}

void PowerManager::_saveLog() {
    _prefs.begin(NVS_NAMESPACE_POWER, false);
    _prefs.putBytes(POWER_LOG_KEY, _log, sizeof(_log[0]) * _logCount);
    _prefs.putUInt(POWER_BOOT_TOTAL_KEY, _bootTotal);
    _prefs.end();
}

void PowerManager::_appendBootRecord(const PowerBootRecord &rec) {
    if (_logCount >= POWER_LOG_MAX) {
        memmove(&_log[0], &_log[1], sizeof(_log[0]) * (POWER_LOG_MAX - 1));
        _logCount = POWER_LOG_MAX - 1;
    }
    _log[_logCount++] = rec;
}

bool PowerManager::getBootRecord(int idx, PowerBootRecord &rec) {
    if (idx < 0 || idx >= _logCount) return false;
    rec = _log[idx];
    return true;
}

void PowerManager::_saveLastOnline() {
    if (!_timeValid()) return;
    uint32_t ts = (uint32_t)time(nullptr);
    _lastOnlineTs = ts;
    _prefs.begin(NVS_NAMESPACE_POWER, false);
    _prefs.putUInt(POWER_LAST_ONLINE_KEY, ts);
    _prefs.end();
}

void PowerManager::onTimeSynced() {
    if (!_timeValid()) return;
    uint32_t ts = (uint32_t)time(nullptr);
    bool changed = false;
    for (int i = 0; i < _logCount; i++) {
        if (_log[i].timestamp == 0) {
            _log[i].timestamp = ts;
            changed = true;
        }
    }
    if (changed) {
        _saveLog();
        LOGI(TAG, "Boot timestamps backfilled: %u", ts);
    }
    _saveLastOnline();
}

void PowerManager::setCpuFreq(uint32_t mhz) {
    if (mhz == _currentFreq) return;
    if (mhz > 240) mhz = 240;
    if (mhz < 40) mhz = 40;
    setCpuFrequencyMhz(mhz);
    _currentFreq = mhz;
}

uint32_t PowerManager::cpuFreq() {
    return _currentFreq;
}

void PowerManager::update() {
    if (!_awake) return;
    unsigned long now = millis();
    unsigned long idle = now - _lastActivity;

    if (now - _lastOnlineSave >= POWER_ONLINE_SAVE_INTERVAL_MS) {
        _lastOnlineSave = now;
        onTimeSynced();
    }

    if (isUsbPowered()) {
        if (_currentFreq < 240) {
            setCpuFreq(240);
        }
        return;
    }

    if (_periodicWake) {
        if (now >= _periodicWakeEnd) {
            _periodicWake = false;
            enterSleep();
            return;
        }
        if (idle > 5000 && _currentFreq > 80) {
            setCpuFreq(80);
        }
        return;
    }

    if (idle > 5000 && _currentFreq > 80) {
        setCpuFreq(80);
    }

    if (idle > 30000 && _currentFreq <= 80) {
        display.dim();
    }

    if (idle > _sleepTimeout) {
        enterSleep();
    }
}

void PowerManager::enterSleep() {
    _awake = false;
    display.powerSave(true);
    setCpuFreq(80);

    _saveLastOnline();

    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);

    esp_sleep_enable_timer_wakeup(PERIODIC_WAKE_INTERVAL_US);
    esp_sleep_enable_ext1_wakeup(GPIO_SEL_0 | GPIO_SEL_14, ESP_EXT1_WAKEUP_ANY_LOW);

    esp_light_sleep_start();

    _justWoke = true;
    delay(10);
    setCpuFreq(80);
    display.powerSave(false);
    _awake = true;
    _lastActivity = millis();

    if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER) {
        _periodicWake = true;
        _periodicWakeEnd = millis() + PERIODIC_WAKE_DURATION_MS;
    } else {
        _periodicWake = false;
    }

    wifiManager.reconnect();
}

bool PowerManager::wasSleeping() {
    bool ret = _justWoke;
    _justWoke = false;
    return ret;
}

void PowerManager::wake() {
    _awake = true;
    _lastActivity = millis();
    setCpuFreq(80);
    display.powerSave(false);
}

bool PowerManager::isAwake() {
    return _awake;
}

void PowerManager::setSleepTimeout(unsigned long ms) {
    _sleepTimeout = ms;
}

void PowerManager::resetActivityTimer() {
    _lastActivity = millis();
    _periodicWake = false;
    if (_currentFreq < 240) {
        setCpuFreq(240);
    }
}

bool PowerManager::isUsbPowered() {
    unsigned long now = millis();
    if (now - _lastUsbCheck < 1000) {
        return _usbPowered;
    }
    _lastUsbCheck = now;

    uint32_t frame = USB_SERIAL_JTAG.fram_num.sof_frame_index;
    if (frame != _lastSofFrame) {
        _usbPowered = true;
    } else {
        _usbPowered = false;
    }
    _lastSofFrame = frame;
    return _usbPowered;
}

void PowerManager::registerRoutes(WebServer &server) {
    server.on("/power", HTTP_GET, [&server]() {
        String html = "<!DOCTYPE html><html><head><meta charset='utf-8'>";
        html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
        html += "<title>T-Cube Power Log</title><style>";
        html += "*{margin:0;padding:0;box-sizing:border-box}";
        html += "body{background:#0d1117;color:#c9d1d9;font-family:-apple-system,Menlo,monospace;font-size:13px;padding:16px}";
        html += "h1{color:#58a6ff;font-size:18px;margin-bottom:12px}";
        html += ".card{background:#161b22;border:1px solid #30363d;border-radius:8px;padding:12px;margin-bottom:12px}";
        html += ".card h2{color:#8b949e;font-size:12px;text-transform:uppercase;letter-spacing:1px;margin-bottom:8px}";
        html += ".grid{display:flex;flex-wrap:wrap;gap:8px}";
        html += ".stat{background:#21262d;border-radius:6px;padding:8px 12px;min-width:100px}";
        html += ".stat b{display:block;font-size:20px;color:#fff}";
        html += ".stat span{font-size:11px;color:#8b949e}";
        html += "table{width:100%;border-collapse:collapse}";
        html += "th{color:#8b949e;text-align:left;font-size:11px;padding:6px 8px;border-bottom:1px solid #30363d}";
        html += "td{padding:6px 8px;border-bottom:1px solid #21262d}";
        html += ".bar{height:8px;border-radius:4px;background:#21262d;min-width:80px}";
        html += ".bar i{display:block;height:8px;border-radius:4px;background:linear-gradient(90deg,#f85149,#d29922,#3fb950)}";
        html += ".ok{color:#3fb950}.warn{color:#d29922}.bad{color:#f85149}";
        html += "a{color:#58a6ff;text-decoration:none;font-size:12px}";
        html += "</style></head><body>";
        html += "<h1>T-Cube Power Log</h1>";

        int mv = powerManager.currentBattMv();
        int pct = battery.readPercent();
        html += "<div class='card'><h2>当前状态</h2><div class='grid'>";
        html += "<div class='stat'><b>" + String(pct) + "%</b><span>电量</span></div>";
        html += "<div class='stat'><b>" + String(mv) + "mV</b><span>电池电压</span></div>";
        html += "<div class='stat'><b>" + String(powerManager.isUsbPowered() ? "USB" : "电池") + "</b><span>供电</span></div>";
        html += "<div class='stat'><b>" + String(powerManager.cpuFreq()) + "MHz</b><span>CPU频率</span></div>";
        html += "<div class='stat'><b>" + String(powerManager.bootTotal()) + "</b><span>开机次数</span></div>";
        char lbuf[32];
        _fmtTs(powerManager.lastOnlineTs(), lbuf, sizeof(lbuf));
        html += "<div class='stat'><b style='font-size:13px'>" + String(lbuf) + "</b><span>最后在线</span></div>";
        html += "</div></div>";

        html += "<div class='card'><h2>开机历史 (最近 " + String(powerManager.bootLogCount()) + " 次)</h2>";
        if (powerManager.bootLogCount() == 0) {
            html += "<p style='color:#8b949e'>暂无记录</p>";
        } else {
            html += "<table><tr><th>#</th><th>时间</th><th>电压</th><th>电量</th><th>原因</th><th>电压趋势</th></tr>";
            for (int i = powerManager.bootLogCount() - 1; i >= 0; i--) {
                PowerBootRecord rec;
                if (!powerManager.getBootRecord(i, rec)) continue;
                char tbuf[32];
                _fmtTs(rec.timestamp, tbuf, sizeof(tbuf));
                int rpct = map((int)rec.battMv, BATTERY_MIN_MV, BATTERY_MAX_MV, 0, 100);
                if (rpct < 0) rpct = 0;
                if (rpct > 100) rpct = 100;
                String cls = rpct > 40 ? "ok" : (rpct > 15 ? "warn" : "bad");
                html += "<tr><td style='color:#8b949e'>" + String(i + 1) + "</td>";
                html += "<td>" + String(tbuf) + "</td>";
                html += "<td>" + String(rec.battMv) + "mV</td>";
                html += "<td class='" + cls + "'>" + String(rpct) + "%</td>";
                html += "<td>" + String(_reasonText(rec.reason)) + "</td>";
                html += "<td><div class='bar'><i style='width:" + String(rpct) + "%'></i></div></td></tr>";
            }
            html += "</table>";
        }
        html += "</div>";

        html += "<p><a href='/'>← 返回主页</a> &nbsp; <a href='/power'>刷新</a></p>";
        html += "</body></html>";
        server.send(200, "text/html; charset=utf-8", html);
    });
}
