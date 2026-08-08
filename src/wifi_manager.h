#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <WebServer.h>
#include <DNSServer.h>

#define MAX_WIFI_SAVED 5

struct WiFiEntry {
    char ssid[64];
    char pass[64];
};

class WiFiManager {
public:
    void init();
    void startWebServer();
    void handleClient();
    void startConfigPortal();
    void stopConfigPortal();
    bool isPortalActive() { return _apActive; }
    void portalTick();
    bool connect();
    bool connect(int index);
    void reconnect();
    bool isConnected();
    bool hasSavedCredentials();
    int savedCount();
    WiFiEntry getEntry(int index);
    bool addEntry(const char *ssid, const char *pass);
    void removeEntry(int index);
    void clearAll();
    void disconnect();
    String localIP();
    int currentIndex() { return _currentIndex; }
    bool wasPortalClosed() { return _portalClosed; }

    WiFiEntry _entries[MAX_WIFI_SAVED];
    int _count = 0;
    int _currentIndex = -1;
    bool _connected = false;
    bool _portalClosed = false;
    WebServer _server;
    DNSServer _dns;

private:
    Preferences _prefs;
    bool _apActive = false;
    unsigned long _portalStart = 0;
    void _loadAll();
    void _saveAll();
    void _registerRoutes();
};

extern WiFiManager wifiManager;