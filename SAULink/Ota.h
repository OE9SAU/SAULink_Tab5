#pragma once
#include <Arduino.h>
#include <vector>

using OtaProgress = void (*)(unsigned percent);
using OtaBeforeWrite = bool (*)();

bool validOtaRequest(const String& url, const String& hash);
const char* installOta(const String& url, const String& hash, OtaProgress progress, OtaBeforeWrite beforeWrite);
const char* fetchGithubReleases(std::vector<String>& versions);
String githubOtaUrl(const String& version);
void confirmRunningImage();
