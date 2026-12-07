#pragma once
#include "Config.h"
#include "Link.h"
#include <lvgl.h>

namespace ui {
extern bool touchPtt;
extern unsigned page;
bool begin();
void home(const Profile& profile);
void refresh(const Profile& profile, const Link& link, bool transmitting, bool usable, int battery);
void message(const char* text);
}

namespace app {
extern Profile profile;
extern unsigned active;
void apply(unsigned index, const Profile& next);
void selectTg(uint32_t group);
void digit(char value);
void level(bool volume, unsigned value, bool save);
void startOta(const String& url, const String& sha);
}
