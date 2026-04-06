cmake_minimum_required(VERSION 3.20)
project(DrowsinessDetector)
set(CMAKE_CXX_STANDARD 17)

find_package(OpenCV REQUIRED)
find_package(dlib   REQUIRED)
find_package(CURL   REQUIRED)

add_executable(drowsy_detector
    main.cpp
    alert_phone.cpp
    audio_alert.cpp
    event_logger.cpp
    dashboard_ui.cpp
    head_pose.cpp
)

target_link_libraries(drowsy_detector
    ${OpenCV_LIBS}
    dlib::dlib
    CURL::libcurl
)
