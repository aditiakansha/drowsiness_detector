#pragma once

// Alert thresholds

constexpr float EAR_THRESHOLD   = 0.25f;
constexpr float MAR_THRESHOLD   = 0.60f;
constexpr int   DROWSY_CONSEC   = 10;
constexpr int   YAWN_CONSEC     = 15;

// Phone alert (Pushover) — get free keys at https://pushover.net
constexpr const char* PUSHOVER_APP_TOKEN = "axdvtenoitf3jwx62d8e7j16a58y1e";
constexpr const char* PUSHOVER_USER_KEY  = "uqjb4n6e9n845cxtgtqrsiyw3j6xh7";

// Log file path
constexpr const char* LOG_FILE_PATH = "drowsy_log.csv";
