#pragma once
#include <Arduino.h>
#include <WebServer.h>

#define LOG_BUF_SIZE 4096
#define LOG_LINE_MAX 256

void loggerInit();
void logAppend(const char level, const char *tag, const char *fmt, ...);
String logGet();
void logClear();
void loggerRegisterRoutes(WebServer &server);

#define LOGI(tag, fmt, ...) logAppend('I', tag, fmt, ##__VA_ARGS__)
#define LOGW(tag, fmt, ...) logAppend('W', tag, fmt, ##__VA_ARGS__)
#define LOGE(tag, fmt, ...) logAppend('E', tag, fmt, ##__VA_ARGS__)
#define LOGD(tag, fmt, ...) logAppend('D', tag, fmt, ##__VA_ARGS__)
