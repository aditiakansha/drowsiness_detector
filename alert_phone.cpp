// Feature: Push alert to driver's phone and/or family contact
// Team member: assign one person to own this file
// Dependency: libcurl  ->  brew install curl

#include "alert_phone.h"
#include "config.h"
#include <curl/curl.h>
#include <string>
#include <chrono>
#include <iostream>

static auto lastAlertTime = std::chrono::steady_clock::now();

void sendPhoneAlert(AlertType type) {

    // Rate-limit: don't spam alerts (min 30s between sends)
    auto now = std::chrono::steady_clock::now();
    if (std::chrono::duration_cast<std::chrono::seconds>(now - lastAlertTime).count() < 30)
        return;
    lastAlertTime = now;

    std::string message = (type == AlertType::DROWSY)
        ? "Warning: Driver is drowsy! Please check in."
        : "Warning: Driver is yawning repeatedly. Stay alert.";

    // Pushover API call
    CURL* curl = curl_easy_init();
    if (!curl) { std::cerr << "curl init failed\n"; return; }

    std::string postFields =
        "token="    + std::string(PUSHOVER_APP_TOKEN) +
        "&user="    + std::string(PUSHOVER_USER_KEY)  +
        "&title=DrowsyDriver Alert"                    +
        "&message=" + message                          +
        "&priority=1";

    curl_easy_setopt(curl, CURLOPT_URL, "https://api.pushover.net/1/messages.json");
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postFields.c_str());
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 5L);

    CURLcode res = curl_easy_perform(curl);
    if (res != CURLE_OK)
        std::cerr << "Alert send failed: " << curl_easy_strerror(res) << "\n";

    curl_easy_cleanup(curl);
}
