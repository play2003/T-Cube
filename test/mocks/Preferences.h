#pragma once
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <map>

// In-memory NVS mock: namespace + key -> byte blob.
// Persists across begin()/end() cycles within one test binary.
class Preferences {
public:
    Preferences() {}

    bool begin(const char *ns, bool readOnly) {
        (void)readOnly;
        _ns = ns ? ns : "";
        _ns = "ns:" + _ns;
        return true;
    }

    void end() { _ns.clear(); }

    uint8_t getUChar(const char *key, uint8_t def) {
        std::string v = _get(key);
        if (v.empty()) return def;
        return (uint8_t)(unsigned char)v[0];
    }

    size_t putUChar(const char *key, uint8_t val) {
        std::string v(1, (char)val);
        _set(key, v);
        return 1;
    }

    uint32_t getUInt(const char *key, uint32_t def) {
        std::string v = _get(key);
        if (v.size() < 4) return def;
        return *(const uint32_t *)v.data();
    }
    size_t putUInt(const char *key, uint32_t val) {
        _set(key, std::string((const char *)&val, sizeof(val)));
        return sizeof(val);
    }

    size_t getBytes(const char *key, void *buf, size_t maxLen) {
        std::string v = _get(key);
        if (v.empty()) return 0;
        if (buf == nullptr) return v.size();
        size_t n = v.size() < maxLen ? v.size() : maxLen;
        memcpy(buf, v.data(), n);
        return n;
    }
    size_t putBytes(const char *key, const void *data, size_t len) {
        _set(key, std::string((const char *)data, len));
        return len;
    }

    // Test helper: wipe all namespaces (fresh device state)
    static void mockWipeAll() {
        _store = std::make_unique<Store>();
    }

private:
    using Store = std::map<std::string, std::map<std::string, std::string>>;
    inline static std::unique_ptr<Store> _store = std::make_unique<Store>();
    std::string _ns;

    std::string _get(const char *key) const {
        if (!_store || _ns.empty()) return "";
        auto nsIt = _store->find(_ns);
        if (nsIt == _store->end()) return "";
        auto it = nsIt->second.find(key ? key : "");
        if (it == nsIt->second.end()) return "";
        return it->second;
    }
    void _set(const char *key, const std::string &v) {
        (*_store)[_ns][key ? key : ""] = v;
    }
};