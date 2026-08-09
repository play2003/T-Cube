# T-Cube 测试指南

基于 **PlatformIO Unit Testing**（Unity 框架，host/native 运行，无需硬件）。

## 快速开始

```bash
pio test -e test           # 运行全部测试（约 3.5s）
pio test -e test -f test_battery   # 只跑 battery 组
pio test -e test --list-tests      # 查看测试组
```

## 目录结构

```
test/
├── mocks/                     # Arduino API 宿主模拟（自有实现，无需真机）
│   ├── Arduino.h              # String/millis/getLocalTime/analogRead/pinMode/Serial
│   ├── Preferences.h          # 内存版 NVS（begin/end + get/put UChar/UInt/Bytes）
│   └── WebServer.h            # 路由注册捕获（on/send 空实现）
├── test_battery/              # 电池 SOC 查表 + 滑动平均滤波 + 充电状态
├── test_pet_stats/            # 宠物属性 clamp/decay/持久化
├── test_logger/               # 日志环形缓冲/清空/时间戳/Web 路由
└── test_config/               # 常量一致性（页面数/睡眠/NVS/电池曲线）
```

测试文件直接 `#include` 被测 `.cpp`（如 `../src/battery.cpp`），PlatformIO 会为每个 `test_*` 目录构建独立可执行。mocks 的 include 路径通过 `build_flags -Itest/mocks` 注入。

## 覆盖范围与设计

| 模块 | 测什么 | 关键点 |
|------|--------|--------|
| battery | SOC 查表上下界、插值（表点/中点）、8 样本滑动均值、环形窗口、充电状态 | 覆盖 `_mvToPercent` 全部 13 个表点 + 2 个中点 + 2 个越界 |
| pet_stats | 初始化默认值、4 项 clamp 上限、decay 递减、饥饿/不开心 → 健康联动、健康下限 0、NVS 持久化往返 | 验证 51 次 decay 后 happy 19 → health 扣 2 |
| logger | 格式（I/W/E）、文本内容、clear、4096B 环形溢出只保留最新、RTC 时间戳、3 条 Web 路由 | 溢出测试写 1000 条，断言尾部保留 |
| config | PAGE_COUNT==8、Power 日志容量 30、睡眠定时 60s/30min、横屏 320×170、电池 3300–4200mV | 常量回归防护 |

## 当前限制

- **硬件相关模块未覆盖**：`power`（esp_sleep/WiFi/USB SOF 检测）、`wifi_manager`、`scroll_helper`（依赖 esp32 SDK），未 mock —— 需真机验证
- **页面对lvgl 层**（page_clock 等）依赖 LVGL 渲染，属集成测试范畴（见 `lvgl-render` 环境截图）
- mock 的 `getLocalTime` 固定返回 00:34:56（仅验证格式，不验证真实时间）

## 新增测试规范

1. 每个测试组一个目录 `test/test_<name>/test_<name>.cpp`
2. 文件内 `#include "../src/<module>.cpp"` + 需要的 mock 头
3. 必须有自己的 `main()`（Unity 模式：UNITY_BEGIN → RUN_TEST → UNITY_END）
4. 需要硬件 API 时，先加 mock 到 `mocks/`，不要 include Arduino 真头
5. 运行 `pio test -e test` 保证全绿后再提交

## 集成到 CI（可选）

`pio test -e test` 是纯 host 命令，可直接接入 GitHub Actions / Gitee Go 流水线，无需硬件。