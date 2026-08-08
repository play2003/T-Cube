# T-Cube 拇指方屏 — 项目规则

## 1. 硬件参数

| 规格 | 值 |
|------|-----|
| 主控 | LilyGo T-Display-S3 (ESP32-S3) |
| 屏幕 | ST7789, 1.9", 170×320 原生, 8080 8-bit 并口 |
| 方向 | **横屏** (rotation 1, TFT_ROTATION=1) |
| 按键 | 右侧: BOOT (GPIO0), BTN2 (GPIO14); RESET 仅硬件 |
| 电池 | ADC (GPIO4) |
| 电源 | GPIO15 (`PIN_POWER_ON`) 必须 HIGH 才能开启 LCD |

## 2. 显示尺寸

```c
// config.h — LVGL 布局永远不要直接用 TFT_WIDTH/TFT_HEIGHT
#define TFT_WIDTH       170       // 原生宽度 (竖屏)
#define TFT_HEIGHT      320       // 原生高度 (竖屏)
#define TFT_ROTATION    1         // 横屏

// LVGL 布局始终使用这两个:
#define TFT_HOR_RES     320       // LVGL 水平分辨率 (横屏)
#define TFT_VER_RES     170       // LVGL 垂直分辨率 (横屏)
```

**规则**: 所有 UI 布局用 `TFT_HOR_RES`(320) 和 `TFT_VER_RES`(170)。
`TFT_WIDTH`/`TFT_HEIGHT` 仅用于 TFT_eSPI 硬件初始化和 buffer 分配。

## 3. LVGL 配置

| 特性 | 状态 |
|------|------|
| 色深 | 16-bit RGB565 |
| FPS 监视器 | 关闭 |
| Snapshot | 启用 (`LV_USE_SNAPSHOT 1`) |
| QR code | 启用 (`LV_USE_QRCODE 1`) |
| Spinner | 启用 (`LV_USE_SPINNER 1`) |

**配置文件**: `../T-Display-S3/lib/lv_conf.h`（项目级，非 `lvgl/lv_conf.h`）

**启用的字体**:
- `LV_FONT_MONTSERRAT_14` — 日期、标签、状态
- `LV_FONT_MONTSERRAT_20` — 标题、章节头
- `LV_FONT_MONTSERRAT_48` — 时钟数字、大图标

## 4. 项目结构

```
T-Cube/
├── platformio.ini              # 两个环境：lilygo-t-display-s3 + lvgl-render
├── partitions.csv               # SPIFFS 分区表
├── src/
│   ├── main.cpp                # ESP32 入口 (setup/loop)
│   ├── config.h                # 所有硬件常量、引脚定义、页面 ID、NVS 键
│   ├── display.h/cpp           # TFT_eSPI + LVGL 显示驱动、亮度控制
│   ├── button.h/cpp            # 按键消抖、单击/双击/长按检测
│   ├── power.h/cpp             # 休眠唤醒、CPU 频率调节、无操作超时
│   ├── time_manager.h/cpp      # NTP 时间同步、本地时间读取
│   ├── battery.h/cpp           # 电池电压读取、百分比计算
│   ├── wifi_manager.h/cpp      # WiFi 管理 + 始终运行 WebServer + 配网 Portal
│   ├── page_manager.h/cpp      # 页面生命周期管理、自动旋转
│   ├── web_content.h/cpp       # 内容管理 (Preferences NVS) + Web HTML 页面生成
│   ├── pages/
│   │   ├── page_clock.h/cpp    # 时钟 (时间/日期/WiFi/电量)
│   │   ├── page_schedule.h/cpp # 日程 (文本列表)
│   │   ├── page_pet.h/cpp      # 宠物 (名称/表情/照片)
│   │   ├── page_stickers.h/cpp # 贴纸 (表情/照片)
│   │   ├── page_message.h/cpp  # 留言 (发送者+内容)
│   │   └── page_recipe.h/cpp   # 食谱 (标题+详情)
│   └── lvgl-render/
│       └── main.cpp            # PC 无头渲染 (纯 C++，无 Arduino 依赖)
└── lib/                        # lvgl, TFT_eSPI (通过 lib_extra_dirs 引用 ../T-Display-S3/lib，非独立副本)
```

## 5. 页面系统

### 页面生命周期

每个页面实现 3 个 namespace 函数：

| 函数 | 调用时机 | 职责 |
|------|---------|------|
| `create()` | 页面切换到前台 | 创建所有 LVGL widget |
| `destroy()` | 页面切出前台 | 将所有静态 widget 指针置 nullptr |
| `update()` | 每帧 loop 中调用 | 更新动态内容（时间、电量等） |

### 文件模板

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
#include "../config.h"
#include "../time_manager.h"   // 可包含硬件依赖
#include <lvgl.h>
#include <cstdio>

static lv_obj_t *timeLabel = nullptr;

void PageClock::create() {
    timeLabel = lv_label_create(lv_scr_act());
    // ...
}
void PageClock::destroy() { timeLabel = nullptr; }
void PageClock::update() { /* 刷新时间/电量等 */ }
```

```
PageManager::next() / goTo(id)
  → destroy() on current page
  → lv_obj_clean(lv_scr_act())
  → lv_obj_set_style_bg_color(black)
  → create() on new page
  → reset auto-rotate timer
```

### Widget 生命周期

```cpp
static lv_obj_t *widgetPtr = nullptr;

void PageXxx::create() {
    widgetPtr = lv_label_create(lv_scr_act());
}
void PageXxx::destroy() {
    widgetPtr = nullptr;  // LVGL 在 lv_obj_clean 时自动删除
}
```

### 布局规则

- 横屏 320×170
- 居中加 y 偏移用于时钟
- 底部提示: 页码如 "1/6 时钟" 在 `LV_ALIGN_BOTTOM_MID`, y=-5
- 字体: 48 主文字, 20 副标题, 14 辅助
- 边距: 至少 5px
- 长文本: `LV_LABEL_LONG_SCROLL_CIRCULAR`
- **`update()` 效率**: 每帧 (~200Hz) 调用，必须在函数内用时间守卫（如 `lastSecond`）控制实际刷新频率，防止无谓的 LVGL 操作

### 页面定义

| 页面 | ID | 内容 | 数据来源 | 照片 |
|------|----|------|---------|------|
| 时钟 | 0 | 时间、日期、WiFi、电量 | NTP + 传感器 | 无 |
| 日程 | 1 | 今日日程列表 | Preferences | 无 |
| 宠物 | 2 | 名称 + 表情 + 照片 | Preferences + LittleFS | 是 |
| 贴纸 | 3 | 表情符号或图片 | Preferences + LittleFS | 是 |
| 留言 | 4 | 发送者 + 内容列表 | Preferences | 无 |
| 食谱 | 5 | 名称 + 详情 | Preferences | 无 |

### 扩展约束

新增页面需要修改 5 处：
1. `config.h` — 增加 `PAGE_XXX` 宏并更新 `PAGE_COUNT`
2. `page_manager.cpp` — 添加 `#include "pages/page_xxx.h"`
3. `page_manager.cpp` — 添加 `_createFuncs` 数组项
4. `page_manager.cpp` — 添加 `_destroyFuncs` 数组项
5. `page_manager.cpp` — 添加 `_updateFuncs` 数组项

## 6. 按键映射

| 按键 | 事件 | 行为 |
|------|------|------|
| BOOT (GPIO0) | 单击 | `pageManager.next()` |
| BOOT + BTN2 | 同时长按 (1s) | `wifiManager.startConfigPortal()` |
| BTN2 (GPIO14) | 单击 | `pageManager.goTo(PAGE_CLOCK)` |

- 消抖: 20ms
- 长按阈值: 1000ms
- 双击阈值: 400ms (当前未使用)

## 7. 翻页方式

| 方式 | 触发条件 | 说明 |
|------|---------|------|
| 自动翻页 | 30 秒无操作 | 0→1→2→3→4→5→0→... |
| 重置计时器 | 任意按键操作 | 重新计时 30s，翻页不会中断 |
| 按键翻页 | BOOT 单击 | 手动下一页，重置自动计时器 |
| 返回时钟 | BTN2 单击 | 回到时钟页面 (ID=0) |
| Web 翻页 | `/page/next` `/page/prev` `/page/{id}` | HTTP 远程翻页 |

自动翻页可通过 `pageManager.setAutoRotate(false)` 关闭（当前未绑定到 UI 操作）

## 8. Web 控制端 (始终运行)

### 运行模式

| 模式 | 触发方式 | 访问方式 |
|------|---------|---------|
| STA 模式 | 正常开机 | 手机连家中 WiFi，访问设备 IP |
| AP 模式 | 长按 BOOT | 手机连热点 `T-Cube` / `12345678`，访问 `http://192.168.4.1/` |

- Portal 超时: 180s，超时或关闭后自动退出
- Portal 冷却: 3s（防止退出后立即重入）
- 退出 Portal 后回到当前页面
- **注意**: STA 模式下若未配置 WiFi，设备开机后无法通过 IP 访问，需先长按 BOOT 进入 AP 模式配网
- **注意**: 已保存 WiFi 但路由器不可达时，设备停留在 STA 模式但未连接，Web 服务器同样不可达

### Web 路由

| 路由 | 方法 | 功能 |
|------|------|------|
| `/` | GET | 首页 (页面预览 + 控制面板) |
| `/schedule` | GET | 编辑日程 |
| `/pet` | GET | 编辑宠物信息 |
| `/stickers` | GET | 编辑贴纸 |
| `/messages` | GET | 管理留言 |
| `/recipe` | GET | 编辑食谱 |
| `/wifi` | GET | WiFi 管理 |
| `/ota` | GET/POST | OTA 固件更新 |
| `/save/schedule` | POST | 保存日程 |
| `/save/pet` | POST | 保存宠物信息 |
| `/save/stickers` | POST | 保存贴纸 |
| `/save/message` | POST | 添加留言 |
| `/clear/messages` | GET | 清空全部留言 |
| `/save/recipe` | POST | 保存食谱 |
| `/save` | POST | 保存 WiFi 凭据 |
| `/delete` | POST | 删除 WiFi 凭据 |
| `/connect` | POST | 连接指定 WiFi |
| `/page/next` | GET | 远程下一页 |
| `/page/prev` | GET | 远程上一页 |
| `/page/{id}` | GET | 跳到指定页面 (0-5) |
| `/close` | GET | 关闭 Portal |

## 9. 数据存储

| 数据类型 | 存储方式 | 命名空间/分区 |
|---------|---------|-------------|
| WiFi 凭据 | Preferences (NVS) | `twatch` |
| 日程/宠物/贴纸/留言/食谱 | Preferences (NVS) | `twatch_info` |
| 照片 (JPEG) | LittleFS | SPIFFS 分区 (3.4MB) |

### NVS 键

| 键 | 类型 | 说明 |
|-----|------|------|
| `schedule` | String | 日程文本 |
| `pet_name` | String | 宠物名称 |
| `pet_emoji` | String | 宠物表情 |
| `stickers` | String | 贴纸文本 |
| `msg_count` | Int | 留言数量 |
| `msg_s{N}` | String | 留言发送者 (N=0..19) |
| `msg_c{N}` | String | 留言内容 (N=0..19) |
| `recipe_title` | String | 食谱标题 |
| `recipe_detail` | String | 食谱详情 |
| `cur_page` | Int | 当前页面持久化 (预留) |
| `auto_rot` | Int | 自动翻页开关 (0/1) (预留) |

### 照片存储

- 文件系统: LittleFS (使用 SPIFFS 分区)
- 分区: 3.4MB (`partitions.csv`)
- 格式: JPEG
- 路径: `/pet.jpg`, `/stickers.jpg`
- 上传: 通过 Web 表单 (待实现 — 需先添加 `LittleFS.begin()` 到 `main.cpp`)
- **注意**: 当前代码中未初始化 LittleFS，照片上传功能不可用。需在 `main.cpp` 的 `setup()` 中添加 `LittleFS.begin()`

## 10. 构建系统

### 两个环境

```ini
[env:lilygo-t-display-s3]    # ESP32 目标
platform = espressif32@6.5.0
board = lilygo-t-display-s3
board_build.partitions = partitions.csv
monitor_speed = 115200
upload_speed = 921600
build_src_filter = +<*> -<lvgl-render/>
build_flags = -DLV_LVGL_H_INCLUDE_SIMPLE -DARDUINO_USB_CDC_ON_BOOT=1 -DDISABLE_ALL_LIBRARY_WARNINGS -DARDUINO_USB_MODE=1 -I../T-Display-S3/lib
lib_extra_dirs = ../T-Display-S3/lib
lib_ignore = GFX Library for Arduino, arduino-nofrendo, Adafruit MPR121, DabbleESP32, PCF8575 library, PCA95x5

[env:lvgl-render]               # PC 无头渲染 (不含 Arduino/ESP32 依赖)
platform = native
build_src_filter = +<lvgl-render/>
build_flags = -std=c++11 -DLV_LVGL_H_INCLUDE_SIMPLE -DLV_TICK_CUSTOM=0 -DTFT_HOR_RES=320 -DTFT_VER_RES=170 -I../T-Display-S3/lib
lib_extra_dirs = ../T-Display-S3/lib
lib_ignore = GFX Library for Arduino, arduino-nofrendo, Adafruit MPR121, DabbleESP32, PCF8575 library, PCA95x5, TFT_eSPI
```

**注意**: `lvgl-render` 环境不包含 `config.h`，`TFT_HOR_RES`/`TFT_VER_RES` 通过编译标志 `-DTFT_HOR_RES=320` `-DTFT_VER_RES=170` 传入，且需通过 `lib_extra_dirs` 引用 lvgl 库

### 命令

```bash
# ESP32 编译 + 烧录
pio run -e lilygo-t-display-s3 -t upload

# 无头渲染
pio run -e lvgl-render && .pio/build/lvgl-render/program

# 串口监视
pio device monitor -b 115200
```

### 编译标志

| 标志 | 用途 | 环境 |
|------|------|------|
| `-DLV_LVGL_H_INCLUDE_SIMPLE` | LVGL include 路径 | 两者 |
| `-DARDUINO_USB_CDC_ON_BOOT=1` | USB CDC 串口 | ESP32 |
| `-DARDUINO_USB_MODE=1` | USB 模式 | ESP32 |
| `-DLV_TICK_CUSTOM=0` | 手动 tick | Headless |
| `-DTFT_HOR_RES=320` | 显示宽度 | Headless |
| `-DTFT_VER_RES=170` | 显示高度 | Headless |

## 11. 依赖规则

### 原则

尽量解耦，非必要不耦合。

1. 页面文件可包含服务/HAL 模块（如 `page_clock.cpp` 包含 `time_manager.h`）
2. 服务模块之间尽量不互相 include — 优先通过 `main.cpp` 协调或传参
3. 禁止循环依赖
4. 特殊场景允许跨模块引用，但需在文档中注明（如 `wifi_manager.cpp` 因 Web 路由需要 include `web_content.h` 和 `page_manager.h`）
5. `lvgl-render/main.cpp` 必须是纯 C++，无 Arduino/ESP32 依赖

### 服务间通信

```cpp
// 不推荐 — time_manager.cpp 包含 wifi_manager.h
bool TimeManager::syncNTP() {
    if (!wifiManager.isConnected()) return false;  // 能避免就避免
}

// 推荐 — main.cpp 传入数据
// time_manager.h
bool syncNTP(bool wifiConnected);
// main.cpp
timeManager.syncNTP(wifiManager.isConnected());
```

## 12. 代码规范

| 元素 | 规范 | 示例 |
|------|------|------|
| 类名 | PascalCase | `WiFiManager`, `PowerManager` |
| 方法 | camelCase | `readPercent()`, `startConfigPortal()` |
| 变量 | camelCase | `lastActivity`, `savedCount` |
| 私有成员 | `_` 前缀 + camelCase | `_awake`, `_lastActivity` |
| 常量 | UPPER_SNAKE | `SLEEP_TIMEOUT_MS`, `PIN_BUTTON_1` |
| 命名空间 | PascalCase | `PageClock`, `PageSchedule` |
| 文件名 | snake_case | `wifi_manager.cpp`, `page_clock.cpp` |
| 头文件保护 | `#pragma once` | — |

### 引用顺序

```cpp
// 1. 同模块头文件
#include "page_clock.h"
// 2. 其他项目模块
#include "../config.h"
#include "../time_manager.h"
// 3. 库头文件
#include <lvgl.h>
// 4. 标准库
#include <cstdio>
```

## 13. 关键设计决策

1. **无设备端 WiFi 列表 UI** — WiFi 管理完全通过 Web 进行
2. **无 `ui.cpp`** — 每个页面自包含 LVGL widget 和硬件依赖
3. **Web 服务器始终运行** — 随时可通过浏览器管理内容
4. **Portal 模式阻塞** — `startConfigPortal()` 阻塞主循环 180s 超时
5. **TFT 硬件旋转** — TFT_eSPI `setRotation(1)` 处理坐标映射，LVGL 使用横屏坐标
6. **`lv_conf.h` 在 lvgl/ 外部** — 项目级配置覆盖 lvgl 默认值
7. **照片用 LittleFS 存储** — JPEG 格式，SPIFFS 分区 3.4MB，路径 `/pet.jpg` `/stickers.jpg`
8. **留言存为独立 NVS 键** — `msg_s{N}`/`msg_c{N}` + `msg_count` 计数器，最多 20 条
9. **无头渲染用于验证** — 独立桌面渲染器，使用硬编码模拟数据。当前仅渲染 clock 页面（见下方已知限制）
10. **全局单例模式** — 所有 Manager 类使用 `extern` 全局声明
11. **NVS 读操作独立 begin/end** — 每次 `_get()` 独立 open/close，避免跨函数持有。性能可接受（数据量小），但高频调用下建议优化为复用句柄

### 模块职责说明

部分模块承载了多个职责，属于设计上的权衡，需注意：

- **`wifi_manager`**: 同时负责 WiFi 连接管理、WebServer 生命周期、所有 HTTP 路由注册、DNS 劫持、OTA 固件更新。这是当前设计的简化，后续可拆分
- **`web_content`**: 同时负责 NVS 数据存取和 HTML 页面生成。命名反映其"Web 内容管理"定位，但数据层和表现层未分离，后续可拆分为 `DataManager` + `WebPages`

---

### 已知限制

| 限制 | 说明 | 影响 |
|------|------|------|
| 无头渲染范围 | 仅渲染 clock 页面，其他 5 页未包含 | 无法截图验证所有页面布局 |
| LittleFS 未初始化 | `main.cpp` 中无 `LittleFS.begin()` | 照片上传/存储功能不可用 |
| 照片上传路由 | `/upload/pet` 和 `/upload/stickers` 未实现 | 照片上传功能不可用 |
| 消息缓存死代码 | `_messages[20]` 加载后永不更新，`getMessage()` 直接从 NVS 读 | 浪费 1.5KB RAM，缓存无意义 |
| WiFi 断连恢复 | 无重连机制，WiFi 断开后需手动重启或重新配网 | 偶发断网后需人工干预 |

---

## 14. 开源协议

本项目采用 [MIT License](LICENSE)。Copyright (c) 2026 play2003（万物鸿蒙）。

- 可自由使用、修改、分发（含商用），仅需保留版权声明
- 例外：`data/` 中的商业 ROM（如 Chase.nes）不在 MIT 授权范围内，请勿分发