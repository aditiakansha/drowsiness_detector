// Feature: Live HUD overlay with EAR/MAR bars, risk gauge and head pose
// Team member: assign one person to own this file
// Dependency: OpenCV (already linked)

#include "dashboard_ui.h"
#include <opencv2/opencv.hpp>
#include <string>
#include <chrono>
#include <cmath>

static auto tripStart = std::chrono::steady_clock::now();

static void drawBar(cv::Mat& frame, cv::Point origin,
                    int width, float value, float threshold,
                    const std::string& label) {
    int barH = 12;
    float clamped = std::min(1.0f, std::max(0.0f, value));
    int filled = static_cast<int>(clamped * width);

    cv::rectangle(frame, origin,
                  {origin.x + width, origin.y + barH},
                  {60, 60, 60}, -1);

    cv::Scalar barColor = (value > threshold)
        ? cv::Scalar(0, 0, 220)
        : cv::Scalar(0, 180, 60);

    cv::rectangle(frame, origin,
                  {origin.x + filled, origin.y + barH},
                  barColor, -1);

    int tx = origin.x + static_cast<int>(threshold * width);
    cv::line(frame, {tx, origin.y - 2}, {tx, origin.y + barH + 2},
             {255, 255, 0}, 1);

    cv::putText(frame, label,
                {origin.x, origin.y - 4},
                cv::FONT_HERSHEY_SIMPLEX, 0.45,
                {220, 220, 220}, 1);
}

void renderHUD(cv::Mat& frame, float ear, float mar,
               int drowsyFrames, int yawnFrames,
               bool faceDetected,
               bool isNodding,
               bool isLookingAway) {

    // Semi-transparent sidebar
    cv::Mat overlay = frame.clone();
    cv::rectangle(overlay, {0, 0}, {200, frame.rows},
                  {20, 20, 20}, -1);
    cv::addWeighted(overlay, 0.45, frame, 0.55, 0, frame);

    // EAR bar
    float earNorm = std::min(ear / 0.5f, 1.0f);
    drawBar(frame, {10, 30}, 180, earNorm, 0.5f, "EAR  (eye open)");

    // MAR bar
    float marNorm = std::min(mar / 1.2f, 1.0f);
    drawBar(frame, {10, 65}, 180, marNorm, 0.5f, "MAR  (mouth open)");

    // Risk level
    std::string riskLabel;
    cv::Scalar riskColor;

    if (drowsyFrames > 60)      { riskLabel = "CRITICAL";   riskColor = {0,   0, 255}; }
    else if (drowsyFrames > 20) { riskLabel = "HIGH RISK";  riskColor = {0, 100, 255}; }
    else if (yawnFrames  > 15)  { riskLabel = "YAWNING";    riskColor = {0, 180, 255}; }
    else                        { riskLabel = "ALERT";      riskColor = {0, 200,  80}; }

    cv::putText(frame, riskLabel,
                {10, 110}, cv::FONT_HERSHEY_SIMPLEX, 0.65,
                riskColor, 2);

    // Trip timer
    auto elapsed = std::chrono::steady_clock::now() - tripStart;
    int secs = static_cast<int>(std::chrono::duration_cast<std::chrono::seconds>(elapsed).count());
    int mins  = secs / 60; secs %= 60;

    char timer[16];
    snprintf(timer, sizeof(timer), "Trip  %02d:%02d", mins, secs);
    cv::putText(frame, timer,
                {10, 145}, cv::FONT_HERSHEY_SIMPLEX, 0.45,
                {180, 180, 180}, 1);

    // Face status
    cv::putText(frame,
                faceDetected ? "Face: OK" : "Face: lost",
                {10, 168},
                cv::FONT_HERSHEY_SIMPLEX, 0.4,
                faceDetected ? cv::Scalar(0,200,80) : cv::Scalar(0,0,220), 1);

    // Head pose status
    std::string headStatus = "Head: OK";
    cv::Scalar  headColor  = {0, 200, 80};

    if (isNodding)     { headStatus = "Head: NODDING!";   headColor = {0,   0, 255}; }
    if (isLookingAway) { headStatus = "Head: LOOK AWAY!"; headColor = {0, 165, 255}; }

    cv::putText(frame, headStatus,
                {10, 188},
                cv::FONT_HERSHEY_SIMPLEX, 0.4,
                headColor, 1);
}
