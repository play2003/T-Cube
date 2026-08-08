# NES 模拟器模块

整合 [arduino-nofrendo](https://github.com/fromasmtodis/arduino-nofrendo) 到 T-Cube (ESP32-S3, 无 PSRAM) 的踩坑记录。

---

## 目录

1. [模块安装与集成](#1-模块安装与集成)
2. [屏幕显示（撕裂修复 + 双缓冲）](#2-屏幕显示)
3. [跨核按键同步（核心难题）](#3-跨核按键同步)
4. [网页手柄实现](#4-网页手柄实现)
5. [自动翻页冲突](#5-自动翻页冲突)
6. [内存限制与 BSS 溢出](#6-内存限制)
7. [其他 Bug](#7-其他-bug)

---

## 1. 模块安装与集成

### 方式
- nofrendo C 源码以库形式放在 `T-Display-S3/lib/arduino-nofrendo/`
- 在 `T-Cube/libnofrendo` 中以 `#include` + 链接方式引用

### 目录结构
```
T-Cube/src/
  nes_osd.h         — OSD 头文件（按键宏、函数声明）
  nes_osd.cpp       — OSD 实现（init/display/input/timer/video task）
  pages/page_nes.cpp— NES 页面生命周期
  
T-Display-S3/lib/arduino-nofrendo/
  src/nofrendo.c    — main_loop, main_quit, main_eject
  src/nes/nes.c     — nes_emulate, nes_poweroff
```

### 集成要点
- OSD 层实现 `osd_getvideoinfo`, `osd_getsoundinfo`, `osd_getinput`, `osd_init`, `osd_main` 等回调
- nofrendo 自带 `main_loop()` 在核心 0 上运行
- `osd_main()` → `main_loop()` → `nes_emulate()` 循环

---

## 2. 屏幕显示

### 2.1 画面撕裂与抖动

**症状**：渲染时画面上下半部分不同步（撕裂线），横向卷轴时前景（马里奥）抖动模糊。

**根因**：早期实现使用 `fb[1]` 作为 dummy buffer 配合 `pitch=512` 传入 `bmp_createhw`。nofrendo 的 PPU 渲染写入 `bmp->line[i]` 指针，实际写入到 `fb` 之后的未知内存（BSS 其他变量、heap 区域），导致像素数据被堆分配的对象（task stack、ROM data、NES context）覆盖，产生模糊/抖动。

同时 `frameCopy[2][170][256]` 双缓冲 add 了 87KB BSS 开销，加重了内存压力。

**解决方案**（v2.0）：单缓冲 + 信号量同步

```cpp
static uint8_t nesFb[NES_SCREEN_HEIGHT * NES_SCREEN_WIDTH];  // 240×256 = 61440 bytes
static SemaphoreHandle_t nesDisplayDoneSem;
```

- 移除 `fb[1]`、`frameCopy[2][170][256]`、`copyIdx`
- `lock_write_cb`：`bmp_createhw(nesFb, 256, 240, 256)` → `line[i] = nesFb + i*256`，pitch 正确
- `custom_blit_cb`（core 0，timer 上下文）：
  1. `xQueueOverwrite(nesVidQueue, &token)` 通知 video task
  2. `xSemaphoreTake(nesDisplayDoneSem, 100ms)` **阻塞等待显示完成**
- `videoTask`（core 1）：
  1. `xQueueReceive` 等待队列
  2. 直接读取 `nesFb` + 调色板转换 + 写入 TFT
  3. `xSemaphoreGive(nesDisplayDoneSem)` 释放 emulator

**优点**：
- BSS 减少 87KB → 堆增加 87KB
- 信号量保证 emulator 和 display 不会同时访问 `nesFb`，消除所有撕裂/抖动
- 不需要 pitch=512 的欺骗手段，pixel data 完全在缓冲区边界内

### 2.2 显示偏移修复

**症状**：画面显示区域偏移，内容错位。

**根因**：`display_write_frame` 中从 `frameCopy[bufIdx][i]` 读取数据后，又用 `data[NES_LINE_OFFSET + i]` 寻址——但 `frameCopy` 只存了 170 行的可见区域（已裁掉首尾各 35 行），不需要再加偏移。

**修复**：直接 `data[i]`。

### 2.3 右侧滚动残留

**现状**：横向卷轴时右侧有像素残留。属于 NES PPU nametable 边界特性（背景层在 256px 边界处回绕），通常不是显示代码问题。

---

## 3. 跨核按键同步

这是整个过程中最棘手的 bug。

### 架构背景
| Core | 运行内容 |
|------|----------|
| Core 0 | `nesTask` → `nofrendo_main` → `osd_getinput` → `controller_read_input` |
| Core 1 | `fastTick()` → `PageNes::updateInput()` → `nesInputWrite(mask)` |

两个核心共享 `volatile uint32_t nesInputState` 变量。

### 3.1 写端不可见（第一版）

**症状**：日志显示 `updateInput` 中检测到按键按下并写入 mask，但 `controller_read_input` 始终读到 `0xFFFFFFFF`（全松开）。

**尝试方案**：
| 方案 | 结果 |
|------|------|
| `volatile` 关键字 | 无效 |
| `__sync_synchronize()` 全屏障 | 无效 |
| `MEMW` 内联汇编 | 导致 crash |
| `ets_delay_us(1)` 延迟 | 不靠谱 |
| `portENTER_CRITICAL` / `portEXIT_CRITICAL` spinlock | **有效** |

**最终方案**：

```cpp
// nes_osd.cpp
static portMUX_TYPE nesMux = portMUX_INITIALIZER_UNLOCKED;

void nesInputWrite(uint32_t mask) {
    portENTER_CRITICAL(&nesMux);
    nesInputState = mask;
    portEXIT_CRITICAL(&nesMux);
}

uint32_t nesInputRead() {
    uint32_t val;
    portENTER_CRITICAL(&nesMux);
    val = nesInputState;
    portEXIT_CRITICAL(&nesMux);
    return val;
}
```

ESP-IDF 的 `portENTER_CRITICAL` 会执行**完整的硬件内存屏障**（含 `memw` + `dsb`）并关中断，保证跨核可见性。

**`MEMW` 为什么 crash**：`MEMW` 是 Xtensa 指令集中不推荐直接手动插入的指令，可能与 FreeRTOS 调度器状态冲突。

### 3.2 `controller_read_input` 返回值错误

**排查方法**：

在 `controller_read_input` 中添加调试日志：

```cpp
if (val != 0xFFFFFFFF && (++dbg_cnt & 0x3F) == 0) {
    LOGI(TAG, "NES task sees input: %08X", val);
}
```

成功看到 `"NES task sees input: FFFFFFBF"` 等输出，证明跨核同步有效。

---

## 4. 网页手柄实现

### 架构
- 网页 `/gamepad` 页面渲染 NES 按键布局（十字键 + ABXY + SELECT + START）
- JS 通过 `fetch POST /gamepad?btn=NAME&state=press/release` 发送
- `Gamepad::press/release` 维护 `_heldMask` 位掩码，同时入队列 `_queue[]`
- `PageNes::updateInput()` 在 core 1 上读 `gamepad.held()` 构造 `nesInputState` mask

### 4.1 非 D-PAD 按键丢失

**症状**：ABXY、SELECT、START 按键按下后 emulator 无响应。

**根因**：网页按钮的 auto-repeat（长按连续发送）只对 D-PAD 启用：

```js
// 旧代码：只对 D-PAD 启用 auto-repeat
if(['UP','DOWN','LEFT','RIGHT'].includes(name)){
    timer=setInterval(fetchPress,250);
}
```

非 D-PAD 按钮在触摸屏上快速 press/release 时，emulator 端的 `osd_getinput` 采样时刻可能错过事件。

**修复**：去掉条件判断，所有按钮都开启 250ms auto-repeat：

```js
timer=setInterval(function(){
    fetch('/gamepad',{method:'POST',...body:'btn='+name+'&state=press'});
},250);
```

### 4.2 手柄按键与 NES 按键映射表

| 网页按键 | Gamepad 枚举 | NES 位域 | 物理掩码 |
|----------|-------------|----------|----------|
| UP | `GP_UP` | `NES_INPUT_UP (bit 0)` | `~0x01` |
| DOWN | `GP_DOWN` | `NES_INPUT_DOWN (bit 1)` | `~0x02` |
| LEFT | `GP_LEFT` | `NES_INPUT_LEFT (bit 2)` | `~0x04` |
| RIGHT | `GP_RIGHT` | `NES_INPUT_RIGHT (bit 3)` | `~0x08` |
| SELECT | `GP_SELECT` | `NES_INPUT_SELECT (bit 4)` | `~0x10` |
| START | `GP_START` | `NES_INPUT_START (bit 5)` | `~0x20` |
| A | `GP_A` | `NES_INPUT_A (bit 6)` | `~0x40` |
| B | `GP_B` | `NES_INPUT_B (bit 7)` | `~0x80` |
| X | `GP_X` | → A | `~0x40` |
| Y | `GP_Y` | → B | `~0x80` |

- **物理按键**：`Boot` = A, `BTN2` = B
- **退出组合**：SELECT + START（网页）或 Boot + BTN2（物理）

### 4.3 按键采样原理

```cpp
uint32_t mask = 0xFFFFFFFF;        // 默认全 1 = 全松开
if (gamepad.held(GP_UP)) mask &= ~NES_INPUT_UP;  // 对应位清 0 = 按下
nesInputWrite(mask);
```

nofrendo 内部 `osd_getinput` → `controller_read_input` 读取该值，逐位变化触发 `event_joypad1_xxx` 回调。

---

## 5. 页面流程与 ROM 列表

### 5.1 页面生命周期

```
PageNes::create()
  ├─ 挂载 SPIFFS
  ├─ 扫描 .nes ROM 文件
  ├─ 有 ROM → 显示 ROM 列表（setAutoRotate(true)）
  └─ 无 ROM → 显示上传 URL 消息（6秒后自动退出）

  用户选择 ROM → setAutoRotate(false) → fillScreen(BLACK) → nesStart(romPath)
  
游戏运行中：
  └─ updateInput() 处理 NES 按键 (core 1)

游戏退出（SELECT+START 或 Boot+BTN2）：
  └─ 检测到 !nesRunning → pageManager.goTo(PAGE_CLOCK)
```

### 5.2 ROM 列表

v2.0 新增：进入 NES 页面时不再直接启动第一个 ROM，而是显示 ROM 列表。

**交互方式**（使用物理按键）：
| 按键 | 操作 |
|------|------|
| BTN2 短按 | 选择下一个 ROM |
| BOOT 短按 | 启动当前选中的 ROM |
| BOOT 长按 | 退出到 Clock 页面 |
| 自动翻页 | 30秒无操作自动翻页 |

**显示**：每个 ROM 文件一行，当前选中的用 `> ` 标记。

### 5.3 自动翻页冲突（游戏运行时）

**症状**：进入 NES 约 30 秒后自动跳回 Clock 页面。

**根因**：`autoRotateTick()` 每 30 秒调用 `pageManager.next()`。

**修复**：

```cpp
// 列表状态：setAutoRotate(true)  — 允许自动翻页
// 游戏状态：setAutoRotate(false) — 防止游戏被切走
```

### 5.4 `nesRunning` 竞争条件

**修复**：在 `nesStart` 中、`xTaskCreatePinnedToCore` 之前就设置 `nesRunning = true`，防止 `destroy()` 读到 `false` 跳过 `nesStop()` 导致 task 残留。

---

## 6. 内存限制

### 设备约束
- ESP32-S3，**无 PSRAM**
- 总 SRAM：`327 KB`（约 `320 KB` 实际可用）
- nofrendo BSS 占用约 `180 KB` 静态变量
- `nesFb[240×256]` = `61,440 bytes`
- 剩余堆 ≈ `151 KB`

### 6.1 BSS 分配（v2.0）

v2.0 使用单缓冲 `nesFb` 替代 `fb[1]` + `frameCopy[2][170][256]`：

| 组件 | 大小 | 说明 |
|------|------|------|
| `nesFb[61440]` | 61,440 bytes | NES 全帧缓冲区（240×256） |
| `myPalette[256]` | 512 bytes | RGB565 调色板 |
| `lineBuf[320]` | 640 bytes | 行缓冲（缩放用） |

相比 v1.0 的 `fb[1]` + `frameCopy[87,040]` 减少约 26KB BSS。

### 6.2 堆使用

剩余堆约 151KB，足够：
- nofrendo ROM 数据加载（典型 32-256KB，但大部分从 SPIFFS 流式读取）
- NES context（~16KB）
- LVGL 显存 + 控件
- WebSocket 连接
- WiFi 协议栈

---

## 7. 其他 Bug

### 7.1 `main_quit` 不退出循环

**症状**：调用 `main_quit()` → `nes.quit = 1`，但 `nes_emulate()` 只检查 `nes.poweroff` 不检查 `nes.quit`。

**修复**：在 `controller_read_input` 中检测 `nesQuitRequested` 后**同时**调用 `nes_poweroff()`：

```cpp
extern "C" uint32_t controller_read_input() {
    if (nesQuitRequested) {
        nes_poweroff();   // 使 nes_emulate 退出
        main_quit();
    }
    ...
}
```

### 7.2 调试日志辅助

关键日志点（用于排查问题）：
- `"NES task sees input: %08X"` — 确认跨核同步有效
- `"nesStop called, nesRunning=%d"` — 确认退出路径
- `"main_quit/eject called"` — 确认 nofrendo 内部退出
- `"nes_emulate: poweroff=%d"` — 确认循环退出条件
- `"Quit requested, calling poweroff + main_quit"` — 确认 controller_read_input 触发退出

---

## 快速参考

### 构建与烧录
```bash
pio run -e lilygo-t-display-s3 -t upload
```

### ROM 存放
- SPIFFS 分区挂载在 `/nor`
- 将 `.nes` 文件放入 `T-Cube/data/` 目录，运行：
```bash
pio run -e lilygo-t-display-s3 -t uploadfs
```

### 操作方式
- 进入：切换到 NES 页面
- ROM 列表：用 BTN2 翻阅，BOOT 短按启动
- 游戏操控：浏览器打开 `http://<设备IP>/gamepad`
- 退出游戏：SELECT + START（网页）或 Boot + BTN2（物理）
