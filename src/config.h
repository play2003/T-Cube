#pragma once

// ===== Pin Definitions =====
#define PIN_LCD_BL      38
#define PIN_LCD_D0      39
#define PIN_LCD_D1      40
#define PIN_LCD_D2      41
#define PIN_LCD_D3      42
#define PIN_LCD_D4      45
#define PIN_LCD_D5      46
#define PIN_LCD_D6      47
#define PIN_LCD_D7      48
#define PIN_LCD_RES     5
#define PIN_LCD_CS      6
#define PIN_LCD_DC      7
#define PIN_LCD_WR      8
#define PIN_LCD_RD      9
#define PIN_POWER_ON    15
#define PIN_BUTTON_1    0
#define PIN_BUTTON_2    14
#define PIN_BAT_VOLT    4
#define PIN_IIC_SCL     17
#define PIN_IIC_SDA     18

// ===== Display =====
#define TFT_WIDTH       170
#define TFT_HEIGHT      320
#define TFT_ROTATION    1

#if TFT_ROTATION % 2 == 1
#define TFT_HOR_RES     TFT_HEIGHT
#define TFT_VER_RES     TFT_WIDTH
#else
#define TFT_HOR_RES     TFT_WIDTH
#define TFT_VER_RES     TFT_HEIGHT
#endif

// ===== WiFi =====
#define WIFI_TIMEOUT_MS 10000
#define WIFI_NVS_NAMESPACE "twatch"
#define WIFI_AP_SSID "T-Cube"
#define WIFI_AP_PASS "12345678"

// ===== NTP =====
#define NTP_SERVER1     "ntp.aliyun.com"
#define NTP_SERVER2     "time.nist.gov"
#define TIMEZONE_OFFSET 8

// ===== QWeather =====
#define QWEATHER_HOST   "k26x8ae485.re.qweatherapi.com"
#define QWEATHER_KEY    "e650ea1b9eb24c01a9c79ae1820f48de"
#define QWEATHER_LOCATION "121.47,31.23"  // Shanghai lon,lat
#define QWEATHER_LOCATION_LABEL "Shanghai"  // city name for wttr.in

// ===== Battery =====
#define BATTERY_MIN_MV  3300
#define BATTERY_MAX_MV  4200
#define BATTERY_SAMPLE_INTERVAL 5000

// ===== Sleep =====
#define SLEEP_TIMEOUT_MS     60000
#define DEEP_SLEEP_TIMEOUT_MS 300000
#define DEEP_SLEEP_WAKEUP_PIN GPIO_NUM_0

// ===== Periodic Wake =====
#define PERIODIC_WAKE_INTERVAL_US 1800000000ULL  // 30 min in microseconds
#define PERIODIC_WAKE_DURATION_MS 60000           // 1 min awake

// ===== Pages =====
#define PAGE_CLOCK      0
#define PAGE_SCHEDULE   1
#define PAGE_PET        2
#define PAGE_STICKERS   3
#define PAGE_MESSAGE    4
#define PAGE_RECIPE     5
#define PAGE_WEATHER    6
#define PAGE_NES        7
#define PAGE_COUNT      8

#define AUTO_ROTATE_INTERVAL_MS 30000

// ===== NVS Keys =====
#define NVS_NAMESPACE_INFO "twatch_info"
#define KEY_SCHEDULE    "schedule"
#define KEY_PET_NAME    "pet_name"
#define KEY_PET_EMOJI   "pet_emoji"
#define KEY_STICKERS    "stickers"
#define KEY_MESSAGES    "messages"
#define KEY_RECIPE_TITLE "recipe_title"
#define KEY_RECIPE_DETAIL "recipe_detail"
#define KEY_CURRENT_PAGE "cur_page"
#define KEY_AUTO_ROTATE "auto_rot"
#define KEY_WEATHER_TEMP "weather_temp"
#define KEY_WEATHER_COND "weather_cond"
#define KEY_WEATHER_LOCATION "weather_loc"
#define KEY_BRIGHTNESS "brightness"

// ===== Power Log =====
#define NVS_NAMESPACE_POWER "twatch_power"
#define POWER_LOG_MAX 30
#define POWER_LOG_KEY "boot_log"
#define POWER_BOOT_TOTAL_KEY "boot_total"
#define POWER_LAST_ONLINE_KEY "last_online"
#define POWER_ONLINE_SAVE_INTERVAL_MS 1800000
#define TS_VALID_THRESHOLD 1600000000