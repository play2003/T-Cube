#pragma once
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <ctime>

typedef uint8_t boolean;
typedef uint8_t byte;
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2

// ===== time helpers (mock) =====
inline unsigned long &mockMillisRef() {
    static unsigned long v = 0;
    return v;
}
inline unsigned long millis() { return mockMillisRef(); }
inline void mockAdvanceMillis(unsigned long ms) { mockMillisRef() += ms; }
inline void mockSetMillis(unsigned long v) { mockMillisRef() = v; }

inline bool &mockFailTimeRef() {
    static bool v = true;
    return v;
}
inline void mockFailLocalTime(bool fail) { mockFailTimeRef() = fail; }
inline bool mockGetsLocalTime() { return !mockFailTimeRef(); }

// getLocalTime mock: returns 0 when time fails, else fixed clock
inline int getLocalTime(struct tm *ti, int tz) {
    (void)tz;
    if (mockFailTimeRef()) return 0;
    ti->tm_hour = 0;
    ti->tm_min = 34;
    ti->tm_sec = 56;
    ti->tm_wday = 0;
    return 1;
}

// ===== GPIO / ADC mocks =====
inline void pinMode(uint8_t pin, uint8_t mode) { (void)pin; (void)mode; }
inline int &mockAnalogRef(uint8_t pin) {
    static int vals[256] = {0};
    return vals[pin];
}
inline int analogReadMilliVolts(uint8_t pin) { return mockAnalogRef(pin); }
inline void mockSetAnalogMilliVolts(uint8_t pin, int mv) { mockAnalogRef(pin) = mv; }

class String {
public:
    String() : _len(0), _buf(nullptr) {}
    String(const char *s) { _copy(s ? s : ""); }
    String(const String &o) { _copy(o._buf ? o._buf : ""); }
    String(int v) { char tmp[16]; snprintf(tmp, sizeof(tmp), "%d", v); _copy(tmp); }
    ~String() { if (_buf) free(_buf); }

    String &operator=(const String &o) { _copy(o._buf ? o._buf : ""); return *this; }
    String &operator+=(const char *s) { _cat(s ? s : ""); return *this; }
    String &operator+=(const String &o) { _cat(o._buf ? o._buf : ""); return *this; }
    String &operator+=(char c) { char t[2] = {c, 0}; _cat(t); return *this; }
    String &operator+=(int v) { char t[16]; snprintf(t, sizeof(t), "%d", v); _cat(t); return *this; }

    const char *c_str() const { return _buf ? _buf : ""; }
    unsigned int length() const { return _len; }
    char operator[](unsigned int i) const { return (_buf && i < _len) ? _buf[i] : 0; }
    void clear() { _len = 0; if (_buf) _buf[0] = '\0'; }

private:
    char *_buf = nullptr;
    unsigned int _len = 0;

    void _copy(const char *src) {
        _len = strlen(src);
        _buf = (char *)realloc(_buf, _len + 1);
        memcpy(_buf, src, _len + 1);
    }
    void _cat(const char *s) {
        unsigned int sl = strlen(s);
        _buf = (char *)realloc(_buf, _len + sl + 1);
        memcpy(_buf + _len, s, sl + 1);
        _len += sl;
    }
};

int strcmp_P(const char *a, const char *b);
uint16_t pgm_read_word(const void *p);
uint8_t pgm_read_byte(const void *p);

// ===== Serial mock =====
class SerialClass {
public:
    void begin(int) {}
    void print(const char *s) { (void)s; }
    void print(const String &s) { (void)s; }
    void println(const char *s) { (void)s; }
    void println(const String &s) { (void)s; }
};
inline SerialClass serialMockInstance;
// compatibility alias used by logger.cpp etc.
static SerialClass &Serial = serialMockInstance;