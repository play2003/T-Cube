#include "ws_server.h"
#include "gamepad.h"
#include "logger.h"
#include <WebSocketsServer.h>

static const char *TAG = "WS";
static WebSocketsServer ws(81);

static void onEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length) {
    switch (type) {
        case WStype_DISCONNECTED:
            LOGI(TAG, "Client %u disconnected", num);
            break;
        case WStype_CONNECTED:
            LOGI(TAG, "Client %u connected", num);
            ws.sendTXT(num, "ok");
            break;
        case WStype_TEXT: {
            if (length < 3) break;
            char action = payload[0];
            if (payload[1] != ':') break;
            payload[length] = '\0';
            const char *btnName = (const char *)(payload + 2);
            uint8_t btn = gpButtonFromName(btnName);
            if (btn == GP_NONE) break;
            if (action == 'p') {
                gamepad.press(btn);
            } else if (action == 'r') {
                gamepad.release(btn);
            }
            break;
        }
        default:
            break;
    }
}

void wsServerInit() {
    ws.begin();
    ws.onEvent(onEvent);
    LOGI(TAG, "WebSocket on port 81");
}

void wsServerLoop() {
    ws.loop();
}
