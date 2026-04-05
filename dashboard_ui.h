#pragma once
#include <opencv2/opencv.hpp>

void renderHUD(cv::Mat& frame, float ear, float mar,
               int drowsyFrames, int yawnFrames,
               bool faceDetected,
               bool isNodding = false,
               bool isLookingAway = false);
