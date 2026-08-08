#pragma once

#include <Arduino.h>
#include <Preferences.h>

class WebContent {
public:
    void init();

    void getSchedule(char *buf, size_t len);
    void setSchedule(const char *text);

    void getPet(char *name, size_t nameLen, char *emoji, size_t emojiLen, char *photoPath, size_t pathLen);
    void setPet(const char *name, const char *emoji);

    void getStickers(char *buf, size_t len);
    void setStickers(const char *text);

    int getMessageCount();
    void getMessage(int index, char *buf, size_t len);
    void getMessageParts(int index, char *sender, size_t senderLen, char *content, size_t contentLen);
    void addMessage(const char *sender, const char *content);
    void clearMessages();

    void getRecipe(char *title, size_t titleLen, char *detail, size_t detailLen);
    void setRecipe(const char *title, const char *detail);

    void getWeather(char *temp, size_t tempLen, char *cond, size_t condLen, char *location, size_t locLen);
    void setWeather(const char *temp, const char *cond, const char *location);

    // Web page HTML generation
    String renderHomePage();
    String renderSchedulePage();
    String renderPetPage();
    String renderStickersPage();
    String renderMessagesPage();
    String renderRecipePage();
    String renderWeatherPage();

private:
    Preferences _prefs;
    String _get(const char *key);
    void _set(const char *key, const char *val);
    void _loadMessages();
    void _saveMessages();
    struct Message {
        String sender;
        String content;
    };
    static const int MAX_MESSAGES = 20;
    Message _messages[MAX_MESSAGES];
    int _messageCount = 0;
};

extern WebContent webContent;