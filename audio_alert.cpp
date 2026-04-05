// Feature: In-cabin audio alert - beep then voice warning
// Team member: assign one person to own this file
// macOS M1: uses built-in 'say' command, no extra libs needed

#include "audio_alert.h"
#include <cstdlib>
#include <chrono>
#include <thread>
#include <iostream>

static int consecutiveDrowsyFrames = 0;

void triggerAudioAlert(bool isDrowsy, bool isYawning) {

    if (!isDrowsy && !isYawning) {
        consecutiveDrowsyFrames = 0;
        return;
    }

    consecutiveDrowsyFrames++;

    // Stage 1: beep after 20 frames (~0.6s)
    if (consecutiveDrowsyFrames == 20) {
        std::thread([]() {
            system("afplay /System/Library/Sounds/Basso.aiff");
        }).detach();
        std::cout << "[AUDIO] Stage 1: Beep triggered\n";
    }

    // Stage 2: voice warning after 60 frames (~2s)
    if (consecutiveDrowsyFrames == 60) {
        std::string voice_cmd;
        if (isDrowsy)
            voice_cmd = "say -v Samantha 'Wake up! You are falling asleep.'";
        else
            voice_cmd = "say -v Samantha 'You are yawning. Take a break soon.'";

        std::thread([voice_cmd]() {
            system(voice_cmd.c_str());
        }).detach();
        std::cout << "[AUDIO] Stage 2: Voice warning triggered\n";
    }

    // Stage 3: repeat voice every 5 seconds if still drowsy
    if (consecutiveDrowsyFrames > 60 && consecutiveDrowsyFrames % 150 == 0) {
        std::thread([]() {
            system("say -v Samantha 'Please pull over safely and rest.'");
        }).detach();
        std::cout << "[AUDIO] Stage 3: Repeat warning\n";
    }
}
