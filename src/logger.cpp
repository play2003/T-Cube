#include "logger.h"
#include <cstdarg>
#include <cstdio>

static char _buf[LOG_BUF_SIZE];
static int _len = 0;
static bool _serialReady = false;

static void _append(const char *s, int n) {
    if (_len + n > LOG_BUF_SIZE - 1) {
        int keep = LOG_BUF_SIZE - 1 - n;
        if (keep < 0) keep = 0;
        memmove(_buf, _buf + (_len - keep), keep);
        _len = keep;
    }
    memcpy(_buf + _len, s, n);
    _len += n;
    _buf[_len] = '\0';
}

void loggerInit() {
    Serial.begin(115200);
    _serialReady = true;
}

void logAppend(const char level, const char *tag, const char *fmt, ...) {
    char line[LOG_LINE_MAX];
    char ts[28];
    unsigned long ms = millis();
    struct tm ti;
    if (getLocalTime(&ti, 0)) {
        strftime(ts, sizeof(ts), "%H:%M:%S", &ti);
        int len = strlen(ts);
        snprintf(ts + len, sizeof(ts) - len, ".%03lu", ms % 1000);
    } else {
        snprintf(ts, sizeof(ts), "%lu.%03lu", ms / 1000, ms % 1000);
    }
    int n = snprintf(line, sizeof(line), "[%s][%c][%s] ", ts, level, tag);
    va_list args;
    va_start(args, fmt);
    vsnprintf(line + n, sizeof(line) - n - 1, fmt, args);
    va_end(args);
    n = strlen(line);
    line[n] = '\n';
    line[n + 1] = '\0';

    if (_serialReady) Serial.print(line);
    _append(line, n + 1);
}

String logGet() {
    return String(_buf);
}

void logClear() {
    _len = 0;
    _buf[0] = '\0';
}

void loggerRegisterRoutes(WebServer &server) {
    server.on("/log", HTTP_GET, [&server]() {
        String html = "<!DOCTYPE html><html><head><meta charset='utf-8'>";
        html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
        html += "<title>T-Cube Log</title><style>";
        html += "*{margin:0;padding:0;box-sizing:border-box}";
        html += "body{background:#0d1117;color:#c9d1d9;font-family:Menlo,Consolas,monospace;font-size:13px}";
        html += "#bar{position:fixed;top:0;left:0;right:0;height:36px;background:#161b22;display:flex;align-items:center;padding:0 12px;gap:10px;border-bottom:1px solid #30363d;z-index:10}";
        html += "#bar span{font-weight:bold;color:#58a6ff}";
        html += "button{background:#21262d;color:#c9d1d9;border:1px solid #30363d;border-radius:6px;padding:4px 12px;cursor:pointer;font-size:12px}";
        html += "button:hover{background:#30363d}";
        html += "button.active{background:#238636;border-color:#238636;color:#fff}";
        html += "#log{margin-top:36px;padding:8px 12px;white-space:pre-wrap;word-break:break-all;height:calc(100vh - 36px);overflow-y:auto}";
        html += ".E{color:#f85149}.W{color:#d29922}.I{color:#7ee787}.D{color:#8b949e}";
        html += "</style></head><body>";
        html += "<div id='bar'><span>T-Cube Log</span>";
        html += "<button id='btnPause' onclick='togglePause()'>Pause</button>";
        html += "<button id='btnClear' onclick='clearLog()'>Clear</button>";
        html += "<button id='btnTop' onclick='toTop()'>Top</button>";
        html += "<span id='status' style='margin-left:auto;color:#8b949e;font-size:11px'></span>";
        html += "</div>";
        html += "<div id='log'></div>";
        html += "<script>";
        html += "var paused=false,lastLen=0;";
        html += "function fetchLog(){";
        html += "fetch('/log/raw').then(r=>r.text()).then(t=>{";
        html += "if(t.length!==lastLen||t.length===0){lastLen=t.length;render(t)}";
        html += "if(!paused){var el=document.getElementById('log');el.scrollTop=el.scrollHeight}";
        html += "document.getElementById('status').textContent=paused?'PAUSED':('AUTO '+new Date().toLocaleTimeString());";
        html += "})}";
        html += "function render(t){";
        html += "var el=document.getElementById('log');";
        html += "var lines=t.split('\\n');";
        html += "var html='';";
        html += "for(var i=0;i<lines.length;i++){";
        html += "var l=lines[i];";
        html += "if(l.indexOf('[E]')>0)html+='<span class=\"E\">'+l+'</span>';";
        html += "else if(l.indexOf('[W]')>0)html+='<span class=\"W\">'+l+'</span>';";
        html += "else if(l.indexOf('[I]')>0)html+='<span class=\"I\">'+l+'</span>';";
        html += "else html+='<span class=\"D\">'+l+'</span>';";
        html += "html+='<br>';}";
        html += "el.innerHTML=html;}";
        html += "function togglePause(){paused=!paused;var b=document.getElementById('btnPause');";
        html += "b.textContent=paused?'Resume':'Pause';b.className=paused?'active':''}";
        html += "function clearLog(){fetch('/log/clear').then(()=>{lastLen=0;fetchLog()})}";
        html += "function toTop(){document.getElementById('log').scrollTop=0}";
        html += "fetchLog();setInterval(fetchLog,1000);";
        html += "</script></body></html>";
        server.send(200, "text/html", html);
    });
    server.on("/log/raw", HTTP_GET, [&server]() {
        server.send(200, "text/plain", logGet());
    });
    server.on("/log/clear", HTTP_GET, [&server]() {
        logClear();
        server.send(200, "text/plain", "cleared");
    });
}
