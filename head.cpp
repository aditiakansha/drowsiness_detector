#include <opencv2/opencv.hpp>
#include <dlib/opencv.h>
#include <dlib/image_processing.h>
#include <dlib/image_processing/frontal_face_detector.h>
#include <iostream>
#include <cmath>
#include <deque>
#include <algorithm>

// ─── Constants ────────────────────────────────────────────────
static const float EAR_THRESHOLD = 0.25f;
static const float MAR_THRESHOLD = 0.60f;

// ─── STRUCT ───────────────────────────────────────────────────
struct HeadPoseResult {
    float pitch;
    float yaw;
    bool isNodding;
    bool isLookingAway;
    bool isHeadDrop;
};

// ─── Utility ─────────────────────────────────────────────────
float dist(dlib::point a, dlib::point b) {
    return std::sqrt(pow(a.x()-b.x(),2) + pow(a.y()-b.y(),2));
}

float computeEAR(const dlib::full_object_detection& s, int i) {
    float A = dist(s.part(i+1), s.part(i+5));
    float B = dist(s.part(i+2), s.part(i+4));
    float C = dist(s.part(i),   s.part(i+3));
    return (A+B)/(2*C);
}

float computeMAR(const dlib::full_object_detection& s) {
    float A = dist(s.part(51), s.part(59));
    float B = dist(s.part(52), s.part(58));
    float C = dist(s.part(53), s.part(57));
    float D = dist(s.part(48), s.part(54));
    return (A+B+C)/(3*D);
}

// ─── Head Movement Detection ─────────────────────────────────
class HeadMovement {
private:
    std::deque<double> history;
    int maxSize = 20;
    int dropCount = 0;

public:
    bool detectNod(double pitch) {
        history.push_back(pitch);
        if (history.size() > maxSize) history.pop_front();

        if (history.size() < maxSize) return false;

        double minP = *std::min_element(history.begin(), history.end());
        double maxP = *std::max_element(history.begin(), history.end());

        return (maxP - minP) > 15.0;
    }

    bool detectDrop(double pitch) {
        if (pitch > 20.0) dropCount++;
        else dropCount = 0;

        return dropCount > 15;
    }
};

// ─── Head Pose Estimation ────────────────────────────────────
class HeadPose {
private:
    std::vector<cv::Point3f> modelPoints;

public:
    HeadPose() {
        modelPoints = {
            {0.0f, 0.0f, 0.0f},
            {0.0f, -330.0f, -65.0f},
            {-225.0f, 170.0f, -135.0f},
            {225.0f, 170.0f, -135.0f},
            {-150.0f, -150.0f, -125.0f},
            {150.0f, -150.0f, -125.0f}
        };
    }

    cv::Vec3d getAngles(const dlib::full_object_detection& shape, cv::Mat& frame) {

        std::vector<cv::Point2f> imgPts = {
            {(float)shape.part(30).x(), (float)shape.part(30).y()},
            {(float)shape.part(8).x(),  (float)shape.part(8).y()},
            {(float)shape.part(36).x(), (float)shape.part(36).y()},
            {(float)shape.part(45).x(), (float)shape.part(45).y()},
            {(float)shape.part(48).x(), (float)shape.part(48).y()},
            {(float)shape.part(54).x(), (float)shape.part(54).y()}
        };

        double focal = frame.cols;
        cv::Point2d center(frame.cols/2, frame.rows/2);

        cv::Mat camMat = (cv::Mat_<double>(3,3) <<
            focal,0,center.x,
            0,focal,center.y,
            0,0,1);

        cv::Mat distCoeffs = cv::Mat::zeros(4,1,CV_64F);

        cv::Vec3d rot, trans;
        cv::solvePnP(modelPoints, imgPts, camMat, distCoeffs, rot, trans);

        cv::Mat R;
        cv::Rodrigues(rot, R);

        double sy = sqrt(R.at<double>(0,0)*R.at<double>(0,0) +
                         R.at<double>(1,0)*R.at<double>(1,0));

        bool singular = sy < 1e-6;

        double x,y,z;

        if (!singular) {
            x = atan2(R.at<double>(2,1), R.at<double>(2,2));
            y = atan2(-R.at<double>(2,0), sy);
            z = atan2(R.at<double>(1,0), R.at<double>(0,0));
        } else {
            x = atan2(-R.at<double>(1,2), R.at<double>(1,1));
            y = atan2(-R.at<double>(2,0), sy);
            z = 0;
        }

        return cv::Vec3d(
            x * 180.0 / CV_PI, // pitch
            y * 180.0 / CV_PI, // yaw
            z * 180.0 / CV_PI
        );
    }

    HeadPoseResult getHeadPose(
        const dlib::full_object_detection& shape,
        cv::Mat& frame,
        HeadMovement& movement
    ) {
        cv::Vec3d ang = getAngles(shape, frame);

        float pitch = ang[0];
        float yaw   = ang[1];

        HeadPoseResult result;
        result.pitch = pitch;
        result.yaw   = yaw;

        result.isNodding = movement.detectNod(pitch);
        result.isHeadDrop = movement.detectDrop(pitch);
        result.isLookingAway = (std::abs(yaw) > 30.0f);

        return result;
    }
};

// ─── MAIN ────────────────────────────────────────────────────
int main() {

    dlib::shape_predictor predictor;
    dlib::deserialize("shape_predictor_68_face_landmarks.dat") >> predictor;

    auto detector = dlib::get_frontal_face_detector();

    cv::VideoCapture cap(0);
    if (!cap.isOpened()) return -1;

    HeadPose headPose;
    HeadMovement movement;

    cv::Mat frame, gray;

    while (true) {

        cap >> frame;
        if (frame.empty()) continue;

        cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);

        dlib::cv_image<unsigned char> img(gray);
        auto faces = detector(img);

        for (auto face : faces) {

            cv::Rect bbox(face.left(), face.top(), face.width(), face.height());
            cv::rectangle(frame, bbox, {255,0,0}, 2);

            auto shape = predictor(img, face);

            // EAR & MAR
            float ear = (computeEAR(shape,36)+computeEAR(shape,42))/2.0;
            float mar = computeMAR(shape);

            // Head Pose
            HeadPoseResult pose = headPose.getHeadPose(shape, frame, movement);

            // ─── Display ─────────────────────────
            cv::putText(frame,"EAR:"+std::to_string(ear),{10,30},0,0.5,{255,255,255});
            cv::putText(frame,"MAR:"+std::to_string(mar),{10,60},0,0.5,{255,255,255});
            cv::putText(frame,"Pitch:"+std::to_string(pose.pitch),{10,90},0,0.5,{0,255,255});
            cv::putText(frame,"Yaw:"+std::to_string(pose.yaw),{10,120},0,0.5,{0,255,255});

            // Alerts
            if (ear < EAR_THRESHOLD)
                cv::putText(frame,"DROWSY!",{200,30},0,0.7,{0,0,255},2);

            if (mar > MAR_THRESHOLD)
                cv::putText(frame,"YAWNING!",{200,60},0,0.7,{0,0,255},2);

            if (pose.isNodding)
                cv::putText(frame,"HEAD NOD!",{200,90},0,0.7,{0,0,255},2);

            if (pose.isHeadDrop)
                cv::putText(frame,"HEAD DROP!",{200,120},0,0.7,{0,0,255},2);

            if (pose.isLookingAway)
                cv::putText(frame,"LOOKING AWAY!",{200,150},0,0.7,{0,0,255},2);
        }

        cv::imshow("Driver Monitor", frame);

        if (cv::waitKey(1) == 'q') break;
    }

    cap.release();
    cv::destroyAllWindows();
    return 0;
}
