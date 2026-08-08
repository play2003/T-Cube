# T-Cube Project Rules

## Architecture Overview

### Page-Based Architecture

```
main.cpp (setup/loop, button dispatch, portal entry)
    ↓ depends on all modules below
page_manager.h/cpp (page lifecycle, auto-rotation)
    ↓ calls create/destroy/update via function pointers
pages/page_xxx.h/cpp (6 pages, each self-contained)
    ↓ depends on service + HAL modules
web_content.h/cpp (NVS data access, HTML page generation)
    ↓ depends on Preferences
wifi_manager.h/cpp (WiFi STA/AP, WebServer, DNS portal)
    ↓ depends on WiFi, WebServer, DNSServer
time_manager.h/cpp, power.h/cpp, battery.h/cpp
    ↓ depends on ESP32 APIs
display.h/cpp, button.h/cpp, touch.h/cpp
    ↓ depends on TFT_eSPI, LVGL, GPIO
config.h — pin defines, constants, page IDs, NVS keys
```

### Module Map

| Module | Files | Global Instance | Purpose |
|--------|-------|-----------------|---------|
| config | `config.h` | — | All pins, constants, page IDs, NVS keys |
| display | `display.h/cpp` | `display` | TFT init, LVGL driver, backlight, powerSave |
| button | `button.h/cpp` | `button` | GPIO debounce, click/double-click/long-press |
| battery | `battery.h/cpp` | `battery` | ADC voltage → percent |
| wifi_manager | `wifi_manager.h/cpp` | `wifiManager` | WiFi STA/AP, WebServer, DNS portal, all HTTP routes |
| time_manager | `time_manager.h/cpp` | `timeManager` | NTP sync, local time cache |
| power | `power.h/cpp` | `powerManager` | Sleep/wake, CPU freq scaling, inactivity timer |
| page_manager | `page_manager.h/cpp` | `pageManager` | Page lifecycle, auto-rotation (30s), next/goTo |
| web_content | `web_content.h/cpp` | `webContent` | NVS read/write, HTML page rendering |
| pages/ | `page_clock`, `page_schedule`, `page_pet`, `page_stickers`, `page_message`, `page_recipe` | — | 6 namespace-based page modules |
| lvgl-render | `lvgl-render/main.cpp` | — | PC standalone renderer (no Arduino deps) |
| main | `main.cpp` | - | Boot sequence, button dispatch, loop |
| log_buffer | `log_buffer.h/cpp` | - | Ring buffer log, web `/log` endpoint, dual output (serial + buffer) |

---

## Logging

Use `LOGI/LOGW/LOGE/LOGD` macros from `log_buffer.h`. Logs go to both USB serial and a 4KB ring buffer accessible via web.

```cpp
#include "log_buffer.h"
static const char *TAG = "Weather";
LOGI(TAG, "Connected, temp=%s", temp);
LOGE(TAG, "TLS failed: %s", err);
```

Rules: every module defines `static const char *TAG`; do NOT use bare `Serial.printf`; use `LOGE` for failures, `LOGW` for retries, `LOGI` for normal ops.

### 获取设备日志

当需要查看设备运行日志时，先询问用户设备 IP 地址，然后通过 HTTP 请求获取日志：

- `/log` - HTML 终端风格实时日志页面（浏览器访问）
- `/log/raw` - 纯文本日志（curl 获取）
- `/log/clear` - 清空日志

### Global Instances Convention

All global instances are declared as `extern` in the module's header and defined in the `.cpp`:

```cpp
// display.h
extern Display display;
// display.cpp
Display display;
```

Global instances are initialized in `setup()` in dependency order (HAL first, then services, then page manager).

---

## Dependency Rules

### Rules

1. **Pages may include service/HAL modules** — each page is self-contained, e.g. `page_clock.cpp` includes `time_manager.h`, `wifi_manager.h`, `battery.h`
2. **Service modules must not include each other's headers** — communicate through `main.cpp` orchestration or pass data as parameters
3. **No circular dependencies** — ever
4. **`lvgl-render/main.cpp` must be pure C++** — no Arduino, no ESP32, no hardware headers

### Service-to-Service Communication

Services must NOT include each other's headers. Instead, pass data through `main.cpp`:

```cpp
// BAD — time_manager.cpp includes wifi_manager.h
bool TimeManager::syncNTP() {
    if (!wifiManager.isConnected()) return false;  // FORBIDDEN
}

// GOOD — main.cpp passes the data
// time_manager.h
bool syncNTP(bool wifiConnected);

// main.cpp
timeManager.syncNTP(wifiManager.isConnected());
```

### Approved Cross-Module Dependencies

| Module | May Include | Reason |
|--------|-------------|--------|
| `page_clock.cpp` | `time_manager.h`, `wifi_manager.h`, `battery.h` | Needs time, WiFi, battery data |
| `page_message.cpp` | `web_content.h` | Needs message data |
| `page_schedule.cpp` | `web_content.h` | Needs schedule data |
| `page_pet.cpp` | `web_content.h` | Needs pet data |
| `page_stickers.cpp` | `web_content.h` | Needs stickers data |
| `page_recipe.cpp` | `web_content.h` | Needs recipe data |
| `wifi_manager.cpp` | `web_content.h`, `page_manager.h` | Web server routes need content + page control |
| `page_manager.cpp` | `pages/page_xxx.h` | Calls page lifecycle functions |

---

## Module Design Rules

### Every Module Must Have

1. **Single responsibility** — one `.h` + one `.cpp`, one clear purpose
2. **Clean public API** — only necessary methods exposed, everything else private
3. **No static state in headers** — all internal state in `.cpp` or private members
4. **Consistent naming** — methods: `camelCase`, members: `_camelCase`, constants: `UPPER_SNAKE`

### Module Interface Style

```cpp
class Battery {
public:
    void init();
    int readPercent();
    int readMillivolts();
private:
    int _readRaw();
};
```

### Page Namespace Style

```cpp
// page_clock.h
#pragma once
namespace PageClock {
    void create();
    void destroy();
    void update();
}

// page_clock.cpp
#include "page_clock.h"
#include <lvgl.h>
#include "../config.h"
#include "../time_manager.h"
#include "../wifi_manager.h"
#include "../battery.h"

static lv_obj_t *timeLabel = nullptr;
// ...
void PageClock::create() { /* create widgets */ }
void PageClock::destroy() { /* nullify pointers */ }
void PageClock::update() { /* refresh data */ }
```

---

## Code Style

| Element | Convention | Example |
|---------|-----------|---------|
| Classes | PascalCase | `WiFiManager`, `PowerManager` |
| Methods | camelCase | `readPercent()`, `startConfigPortal()` |
| Variables | camelCase | `lastActivity`, `savedCount` |
| Private members | `_` prefix + camelCase | `_awake`, `_lastActivity` |
| Constants | UPPER_SNAKE | `SLEEP_TIMEOUT_MS`, `PIN_BUTTON_1` |
| Namespaces | PascalCase | `PageClock`, `PageSchedule` |
| Files | snake_case | `wifi_manager.cpp`, `page_clock.cpp` |
| Include guards | `#pragma once` | — |

### Includes Order

```cpp
// 1. Same-module header
#include "page_clock.h"
// 2. Other project modules
#include "../config.h"
#include "../time_manager.h"
// 3. Library headers
#include <lvgl.h>
// 4. Standard library
#include <cstdio>
```

---

## Page System Rules

### Lifecycle

```
PageManager::next() / goTo(id)
  → destroy() on current page (nullify static pointers)
  → lv_obj_clean(lv_scr_act())
  → lv_obj_set_style_bg_color(black)
  → create() on new page (create all widgets)
  → reset auto-rotate timer

Auto-rotate can be disabled via `pageManager.setAutoRotate(false)` (30s default, resets on any button press).
```

### Widget Lifecycle

```cpp
static lv_obj_t *widgetPtr = nullptr;

void PageXxx::create() {
    widgetPtr = lv_label_create(lv_scr_act());
    // configure widget...
}

void PageXxx::destroy() {
    widgetPtr = nullptr;  // LVGL auto-deletes on lv_obj_clean
}
```

### Layout Rules

- Landscape: 320×170
- Center alignment with y-offset for clock
- Bottom hint: page number (e.g. "1/6 时钟") at `LV_ALIGN_BOTTOM_MID`, y=-5
- Font: 48 primary, 20 secondary, 14 tertiary
- Margins: minimum 5px from edges
- Long text: `LV_LABEL_LONG_SCROLL_CIRCULAR`
- **`update()` efficiency**: called ~200Hz per frame, must use time guards (e.g. `lastSecond`) to control refresh rate

---

## Button Mapping

| Button | Event | Behavior |
|--------|-------|----------|
| BOOT (GPIO0) | click | `pageManager.next()` |
| BOOT + BTN2 | both held (1s) | `wifiManager.startConfigPortal()` |
| BTN2 (GPIO14) | click | `pageManager.goTo(PAGE_CLOCK)` |

- Debounce: 20ms, Long press: 1000ms

---

## Web Server (Always On)

### Routes

| Route | Method | Handler |
|-------|--------|---------|
| `/` | GET | `renderHomePage()` |
| `/schedule` | GET | `renderSchedulePage()` |
| `/pet` | GET | `renderPetPage()` |
| `/stickers` | GET | `renderStickersPage()` |
| `/messages` | GET | `renderMessagesPage()` |
| `/recipe` | GET | `renderRecipePage()` |
| `/wifi` | GET | WiFi management |
| `/ota` | GET/POST | OTA firmware update |
| `/save/schedule` | POST | Save schedule |
| `/save/pet` | POST | Save pet info |
| `/save/stickers` | POST | Save stickers |
| `/save/message` | POST | Add message |
| `/clear/messages` | GET | Clear all messages |
| `/save/recipe` | POST | Save recipe |
| `/save` | POST | Save WiFi credential |
| `/delete` | POST | Delete WiFi credential |
| `/connect` | POST | Connect to WiFi |
| `/page/next` | GET | Remote page forward |
| `/page/prev` | GET | Remote page backward |
| `/page/{id}` | GET | Jump to page (0-5) |
| `/close` | GET | Close portal |

**Note**: Photo upload routes (`/upload/pet`, `/upload/stickers`) are not yet implemented. LittleFS initialization is missing from `main.cpp`.

---

## Build System

### Two Environments

| Environment | Platform | Build Filter | Purpose |
|-------------|----------|-------------|---------|
| `lilygo-t-display-s3` | ESP32-S3 | `+<*> -<lvgl-render/>` | Target hardware |
| `lvgl-render` | native | `+<lvgl-render/>` | PC standalone renderer |

### Commands

```bash
pio run -e lilygo-t-display-s3 -t upload    # Build + flash
pio run -e lvgl-render && .pio/build/lvgl-render/program  # Headless render
pio device monitor -b 115160                 # Serial monitor
```

### What OpenCode Should Always Check

- [ ] Does `lvgl-render/main.cpp` include any Arduino/ESP32 headers?
- [ ] Are there any circular dependencies?
- [ ] Do both environments compile?
- [ ] Are all page lifecycle functions (create/destroy/update) implemented?
- [ ] Is the `build_src_filter` correct for the environment?
- [ ] Note: lvgl-render env currently only renders clock page; `TFT_HOR_RES`/`TFT_VER_RES` passed via build flags (not config.h)

### Known Limitations

- **LittleFS**: Not initialized in `main.cpp` — photo upload/storage is non-functional
- **Headless renders**: Only clock page; other 5 pages not yet included
- **Photo upload routes**: `/upload/pet` and `/upload/stickers` not implemented in `wifi_manager.cpp`

---

## 核心原则

### 修改代码前必须做到

1. **全面梳理** — 先阅读所有相关模块的完整代码，理解数据流和状态机
2. **识别所有受影响的功能** — 列出本次修改可能影响的所有旧特性
3. **充分解耦** — 新功能必须独立模块化，不得侵入现有代码逻辑
4. **禁止引入新问题** — 修改后必须验证所有旧功能正常工作

### 修改流程

1. 阅读相关模块代码（.h + .cpp）
2. 列出所有受影响的功能点
3. 设计修改方案，确保不破坏旧逻辑
4. 编译双环境验证（lvgl-render + lilygo-t-display-s3）
5. 烧录测试所有功能

---

## 模块职责说明（已知设计权衡）

以下模块承载了多个职责，属于当前设计的简化，重构时需注意：

- **`wifi_manager`**: 同时负责 WiFi 连接管理、WebServer 生命周期、全部 HTTP 路由、DNS 劫持、OTA 固件更新。后续可拆分为 `WiFiManager` + `WebServer` + `OTAManager`
- **`web_content`**: 同时负责 NVS 数据存取和 HTML 页面生成。数据层和表现层未分离，后续可拆分为 `DataManager` + `WebPages`
- **`page_manager`**: 使用静态函数指针数组管理页面生命周期，新增页面需修改 5 处（`config.h` + 3 个函数指针数组 + 1 个 include）