#include "gamepad.h"
#include "logger.h"

static const char *TAG = "Gamepad";

Gamepad gamepad;

static const char *_names[GP_COUNT] = {
    "none", "up", "down", "left", "right",
    "a", "b", "x", "y", "start", "select"
};

const char* gpButtonName(uint8_t btn) {
    if (btn >= GP_COUNT) return "none";
    return _names[btn];
}

uint8_t gpButtonFromName(const char *name) {
    for (uint8_t i = 1; i < GP_COUNT; i++) {
        if (strcmp(_names[i], name) == 0) return i;
    }
    return GP_NONE;
}

void Gamepad::press(uint8_t btn) {
    if (btn == GP_NONE || btn >= GP_COUNT) return;
    _heldMask |= (1UL << btn);
    if (_qCount < GP_QUEUE_SIZE) {
        _queue[_qTail] = btn;
        _qTail = (_qTail + 1) % GP_QUEUE_SIZE;
        _qCount++;
    }
}

void Gamepad::release(uint8_t btn) {
    if (btn == GP_NONE || btn >= GP_COUNT) return;
    _heldMask &= ~(1UL << btn);
}

bool Gamepad::held(uint8_t btn) const {
    if (btn == GP_NONE || btn >= GP_COUNT) return false;
    return (_heldMask >> btn) & 1;
}

uint8_t Gamepad::consume() {
    if (_qCount == 0) return GP_NONE;
    uint8_t btn = _queue[_qHead];
    _qHead = (_qHead + 1) % GP_QUEUE_SIZE;
    _qCount--;
    return btn;
}

void Gamepad::clear() {
    _qHead = _qTail = _qCount = 0;
    _heldMask = 0;
}

void Gamepad::registerRoutes(WebServer &server) {
    server.on("/gamepad", HTTP_POST, [&server]() {
        String btnName = server.hasArg("btn") ? server.arg("btn") : "";
        String state = server.hasArg("state") ? server.arg("state") : "press";
        uint8_t btn = gpButtonFromName(btnName.c_str());
        if (btn == GP_NONE) {
            server.send(400, "text/plain", "bad btn");
            return;
        }
        if (state == "release") {
            gamepad.release(btn);
        } else {
            gamepad.press(btn);
            LOGI(TAG, "web press: %s", btnName.c_str());
        }
        server.send(200, "text/plain", "OK");
    });

    server.on("/gamepad", HTTP_GET, [&server]() {
        String html = "<!DOCTYPE html><html><head><meta charset='utf-8'>";
        html += "<meta name='viewport' content='width=device-width,initial-scale=1,user-scalable=no'>";
        html += "<title>T-Cube Gamepad</title><style>";
        html += "*{margin:0;padding:0;box-sizing:border-box;-webkit-user-select:none;user-select:none}";
        html += "body{background:#1a1a2e;color:#eee;font-family:-apple-system,sans-serif;";
        html += "overflow:hidden;touch-action:none}";
        html += ".wrap{display:flex;flex-direction:column;height:100vh;width:100vw}";
        html += ".top{display:flex;align-items:center;justify-content:space-between;padding:6px 16px}";
        html += ".top h2{color:#FF6B9D;font-size:18px}";
        html += ".top a{color:#4CAF50;text-decoration:none;font-size:13px}";
        html += ".pad{flex:1;display:flex;align-items:center;justify-content:space-around;padding:0 20px}";
        html += ".dpad{display:grid;grid-template-columns:repeat(3,62px);grid-template-rows:repeat(3,62px);gap:4px}";
        html += ".abxy{display:grid;grid-template-columns:repeat(3,62px);grid-template-rows:repeat(3,62px);gap:4px}";
        html += ".mid{display:flex;flex-direction:column;align-items:center;gap:12px}";
        html += ".btn{border:none;border-radius:50%;width:62px;height:62px;font-size:22px;font-weight:bold;";
        html += "cursor:pointer;display:flex;align-items:center;justify-content:center;";
        html += "color:#fff;transition:transform .08s,filter .08s;-webkit-tap-highlight-color:transparent}";
        html += ".btn:active{transform:scale(0.85);filter:brightness(1.3)}";
        html += ".btn:empty{visibility:hidden}";
        html += ".up{grid-area:1/2;background:#7986CB}";
        html += ".left{grid-area:2/1;background:#7986CB}";
        html += ".right{grid-area:2/3;background:#7986CB}";
        html += ".down{grid-area:3/2;background:#7986CB}";
        html += ".y{grid-area:1/2;background:#FFD54F;color:#333}";
        html += ".x{grid-area:2/1;background:#4DD0E1;color:#333}";
        html += ".b{grid-area:2/3;background:#FF6B9D}";
        html += ".a{grid-area:3/2;background:#BA68C8}";
        html += ".ss{width:64px;height:28px;border-radius:14px;font-size:11px;background:#42A5F5}";
        html += ".lbl{font-size:10px;color:#555;text-align:center}";
        html += ".side{display:flex;flex-direction:column;align-items:center;gap:6px}";
        html += "@media (orientation:portrait){.wrap{display:none}body::after{content:'Please rotate to landscape';";
        html += "color:#888;font-size:18px;display:flex;align-items:center;justify-content:center;";
        html += "height:100vh;font-family:sans-serif}}";
        html += ".fsbtn{position:fixed;top:50%;left:50%;transform:translate(-50%,-50%);";
        html += "padding:20px 40px;font-size:18px;border:none;border-radius:16px;";
        html += "background:linear-gradient(135deg,#FF6B9D,#BA68C8);color:#fff;cursor:pointer;z-index:99}";
        html += "</style></head><body>";
        html += "<button class='fsbtn' id='fsBtn' onclick='enterFs()'>Tap to Start</button>";
        html += "<div class='wrap'>";
        html += "<div class='top'><h2>Gamepad</h2><span id='wsStatus' style='color:#888;font-size:11px'>connecting...</span><a href='/'>Home</a></div>";
        html += "<div class='pad'>";

        html += "<div class='side'><div class='dpad'>";
        html += "<button class='btn up' data-btn='up'>&#9650;</button>";
        html += "<button class='btn left' data-btn='left'>&#9664;</button>";
        html += "<button class='btn right' data-btn='right'>&#9654;</button>";
        html += "<button class='btn down' data-btn='down'>&#9660;</button>";
        html += "</div><div class='lbl'>D-Pad</div></div>";

        html += "<div class='mid'>";
        html += "<button class='btn ss' data-btn='select'>SELECT</button>";
        html += "<button class='btn ss' data-btn='start'>START</button>";
        html += "</div>";

        html += "<div class='side'><div class='abxy'>";
        html += "<button class='btn y' data-btn='y'>Y</button>";
        html += "<button class='btn x' data-btn='x'>X</button>";
        html += "<button class='btn b' data-btn='b'>B</button>";
        html += "<button class='btn a' data-btn='a'>A</button>";
        html += "</div><div class='lbl'>A B X Y</div></div>";

        html += "</div></div>";
        html += "<script>";
        html += "var ws=null,wsTimer=null;";
        html += "function wsConnect(){";
        html += "ws=new WebSocket('ws://'+location.hostname+':81');";
        html += "ws.onopen=function(){document.getElementById('wsStatus').textContent='live'};";
        html += "ws.onclose=function(){document.getElementById('wsStatus').textContent='reconnecting...';";
        html += "wsTimer=setTimeout(wsConnect,1000);};";
        html += "ws.onerror=function(){ws.close();};";
        html += "}";
        html += "wsConnect();";
        html += "var btnState={};";
        html += "function sendBtn(name,down){";
        html += "var key=down?'p:'+name:'r:'+name;";
        html += "if(btnState[name]===down)return;";
        html += "btnState[name]=down;";
        html += "if(ws&&ws.readyState===1)ws.send(key);";
        html += "}";
        html += "function enterFs(){var el=document.documentElement;";
        html += "if(el.requestFullscreen)el.requestFullscreen();";
        html += "else if(el.webkitRequestFullscreen)el.webkitRequestFullscreen();";
        html += "setTimeout(function(){";
        html += "if(screen.orientation&&screen.orientation.lock)screen.orientation.lock('landscape').catch(function(){});";
        html += "},300);";
        html += "var b=document.getElementById('fsBtn');if(b)b.style.display='none';}";
        html += "document.addEventListener('fullscreenchange',function(){";
        html += "if(!document.fullscreenElement){var b=document.getElementById('fsBtn');if(b)b.style.display='block'}";
        html += "});";
        html += "var btns=document.querySelectorAll('[data-btn]');";
        html += "btns.forEach(function(b){";
        html += "var name=b.dataset.btn;";
        html += "var timer=null;";
        html += "function down(e){e.preventDefault();sendBtn(name,1);";
        html += "timer=setInterval(function(){sendBtn(name,1);},250);};";
        html += "function up(e){e.preventDefault();sendBtn(name,0);";
        html += "if(timer){clearInterval(timer);timer=null;}};";
        html += "b.addEventListener('touchstart',down,{passive:false});";
        html += "b.addEventListener('touchend',up,{passive:false});";
        html += "b.addEventListener('mousedown',down);";
        html += "b.addEventListener('mouseup',up);";
        html += "b.addEventListener('mouseleave',up);";
        html += "});";
        html += "</script></body></html>";
        server.send(200, "text/html", html);
    });
}
