#pragma once
#include <string>
#include "drowsy_types.h"

void initLogger(const std::string& filePath);
void logEvent(EventType type, float ear, float mar, int durationFrames);
void closeLogger();
