// Feature: Log all drowsiness events to a timestamped CSV
// Team member: assign one person to own this file
// No extra libs - uses standard C++ file I/O

#include "event_logger.h"
#include <fstream>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <iostream>

static std::ofstream logFile;

static std::string currentTimestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::ostringstream ss;
    ss << std::put_time(std::localtime(&t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

void initLogger(const std::string& filePath) {
    logFile.open(filePath, std::ios::app);
    if (!logFile.is_open()) {
        std::cerr << "Could not open log file: " << filePath << "\n";
        return;
    }
    logFile.seekp(0, std::ios::end);
    if (logFile.tellp() == 0)
        logFile << "timestamp,event_type,ear_value,mar_value,duration_frames\n";

    std::cout << "[LOGGER] Log file ready: " << filePath << "\n";
}

void logEvent(EventType type, float ear, float mar, int durationFrames) {
    if (!logFile.is_open()) return;

    std::string eventStr;
    switch (type) {
        case EventType::DROWSY_START:  eventStr = "DROWSY_START";  break;
        case EventType::DROWSY_END:    eventStr = "DROWSY_END";    break;
        case EventType::YAWN_DETECTED: eventStr = "YAWN_DETECTED"; break;
        case EventType::TRIP_START:    eventStr = "TRIP_START";    break;
        case EventType::TRIP_END:      eventStr = "TRIP_END";      break;
    }

    logFile << currentTimestamp()  << ","
            << eventStr            << ","
            << std::fixed << std::setprecision(3) << ear << ","
            << mar                 << ","
            << durationFrames      << "\n";
    logFile.flush();
}

void closeLogger() {
    if (logFile.is_open()) {
        logEvent(EventType::TRIP_END, 0, 0, 0);
        logFile.close();
    }
}
