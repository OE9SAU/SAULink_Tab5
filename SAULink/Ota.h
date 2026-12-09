#pragma once
#include <Arduino.h>

using OtaProgress = void (*)(unsigned percent);

bool validOtaRequest(const String& url, const String& hash);
const char* installOta(const String& url, const String& hash, OtaProgress progress);
const char* installGithubOta(OtaProgress progress);
void confirmRunningImage();
