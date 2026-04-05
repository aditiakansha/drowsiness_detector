#include <opencv2/opencv.hpp>
#include <opencv2/tracking.hpp>
#include <dlib/opencv.h>
#include <dlib/image_processing.h>
#include <dlib/image_processing/frontal_face_detector.h>
#include <iostream>
#include <cmath>

#include "config.h"
#include "drowsy_types.h"
#include "utils.h"
#include "alert_phone.h"
#include "audio_alert.h"
#include "event_logger.h"
#include "dashboard_ui.h"
#include "head_pose.h"

int main() {

    dlib::shape_predictor predictor;
    try {
        dlib::deserialize("shape_predictor_68_face_landmarks.dat") >> predictor;
    } catch (...) {
        std::cerr << "Model load failed\n";
        return 1;
    }

    auto detector = dlib::get_frontal_face_detector();

    cv::VideoCapture cap(0, cv::CAP_AVFOUNDATION);
    if (!cap.isOpened()) { std::cerr << "Camera failed\n"; return -1; }

    cap.set(cv::CAP_PROP_FRAME_WIDTH,  320);
    cap.set(cv::CAP_PROP_FRAME_HEIGHT, 240);

    initLogger(LOG_FILE_PATH);
    logEvent(EventType::TRIP_START, 0, 0, 0);

    cv::Mat frame, gray;
    cv::Ptr<cv::Tracker> tracker;
    cv::Rect bbox;
    bool tracking    = false;
    int  frameCount  = 0;
    int  drownFrames = 0;
    int  yawnFrames  = 0;

    // Head pose state — kept outside the try block so HUD always gets values
    bool nodding    = false;
    bool lookingAway = false;

    std::cout << "Running... Press Q to quit\n";

    while (true) {
        if (!cap.read(frame) || frame.empty()) continue;

        int fW = frame.cols, fH = frame.rows;
        cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);

        float ear = 0.3f, mar = 0.0f;

        if (!tracking || frameCount % 10 == 0) {
            dlib::cv_image<unsigned char> img(gray);
            auto faces = detector(img);
            if (!faces.empty()) {
                auto f = faces[0];
                bbox = clampRect(cv::Rect(f.left(), f.top(), f.width(), f.height()), fW, fH);
                if (bbox.width > 0 && bbox.height > 0) {
                    tracker = cv::TrackerKCF::create();
                    tracker->init(frame, bbox);
                    tracking = true;
                }
            } else {
                tracking = false;
            }
        } else {
            tracking = tracker->update(frame, bbox);
            if (tracking) {
                bbox = clampRect(bbox, fW, fH);
                if (bbox.width <= 0 || bbox.height <= 0) tracking = false;
            }
        }

        if (tracking) {
            cv::rectangle(frame, bbox, cv::Scalar(255, 0, 0), 2);
            cv::Mat faceROI = gray(bbox);
            dlib::cv_image<unsigned char> dlibFace(faceROI);

            try {
                dlib::rectangle rect(0, 0, faceROI.cols - 1, faceROI.rows - 1);
                auto shape = predictor(dlibFace, rect);

                float earL = computeEAR(shape, 36);
                float earR = computeEAR(shape, 42);
                ear = (earL + earR) / 2.0f;
                mar = computeMAR(shape);

                // Draw landmarks
                for (int i = 0; i < (int)shape.num_parts(); i++) {
                    int x = shape.part(i).x() + bbox.x;
                    int y = shape.part(i).y() + bbox.y;
                    if (x >= 0 && x < fW && y >= 0 && y < fH)
                        cv::circle(frame, cv::Point(x, y), 2, cv::Scalar(0, 255, 0), -1);
                }

                // Head pose — updates nodding/lookingAway for HUD
                auto pose    = estimateHeadPose(shape, fW, fH);
                nodding      = pose.isNodding;
                lookingAway  = pose.isLookingAway;

                // Boost drowsy score if head is nodding
                if (nodding) drownFrames += 2;

                // EAR / MAR counters
                if (ear < EAR_THRESHOLD) drownFrames++;
                else                     drownFrames = 0;

                if (mar > MAR_THRESHOLD) yawnFrames++;
                else                     yawnFrames  = 0;

                // Audio alert
                triggerAudioAlert(drownFrames >= DROWSY_CONSEC,
                                  yawnFrames  >= YAWN_CONSEC);

                // Phone alert + log (fire once on threshold crossing)
                if (drownFrames == DROWSY_CONSEC) {
                    sendPhoneAlert(AlertType::DROWSY);
                    logEvent(EventType::DROWSY_START, ear, mar, drownFrames);
                }
                if (yawnFrames == YAWN_CONSEC) {
                    sendPhoneAlert(AlertType::YAWNING);
                    logEvent(EventType::YAWN_DETECTED, ear, mar, yawnFrames);
                }

            } catch (...) {
                tracking    = false;
                nodding     = false;
                lookingAway = false;
            }
        } else {
            // Reset head pose when face is lost
            nodding     = false;
            lookingAway = false;
        }

        frameCount++;

        // Render HUD — now includes head pose
        renderHUD(frame, ear, mar, drownFrames, yawnFrames,
                  tracking, nodding, lookingAway);

        cv::imshow("Drowsiness Detector", frame);
        if (cv::waitKey(1) == 'q') break;
    }

    closeLogger();
    cap.release();
    cv::destroyAllWindows();
    return 0;
}
