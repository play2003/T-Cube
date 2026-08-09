#pragma once
#include <functional>
#include <string>
#include <vector>
#include "Arduino.h"

#define HTTP_GET 1
#define HTTP_POST 2

struct MockRoute {
    std::string path;
    int method;
    std::function<void()> handler;
};

// Minimal WebServer stub: captures registered routes, no network.
class WebServer {
public:
    explicit WebServer(int port) { (void)port; }

    void on(const String &uri, int method, std::function<void()> handler) {
        _routes.push_back({std::string(uri.c_str()), method, handler});
    }
    void on(const char *uri, int method, std::function<void()> handler) {
        _routes.push_back({std::string(uri), method, handler});
    }

    void send(int code, const char *ctype, const String &body) {
        (void)code; (void)ctype; (void)body;
    }

    size_t routeCount() const { return _routes.size(); }
    bool hasRoute(const char *uri) const {
        for (auto &r : _routes)
            if (r.path == uri) return true;
        return false;
    }

private:
    std::vector<MockRoute> _routes;
};