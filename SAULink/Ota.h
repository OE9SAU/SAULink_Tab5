#pragma once
#include <Arduino.h>

bool validOtaRequest(const String& url, const String& hash);
const char* installOta(const String& url, const String& hash);
void confirmRunningImage();
