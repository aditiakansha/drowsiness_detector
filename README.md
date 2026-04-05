# Drowsiness Detector — In-Car Safety System

Real-time driver drowsiness detection using OpenCV + dlib. 
Runs on macOS M1 (Apple Silicon).

## Features

| File | Feature | Owner |
|------|---------|-------|
| `alert_phone.cpp` | Push notification to phone/family (Pushover) | Aditi Akansha |
| `audio_alert.cpp` | In-cabin buzzer + voice alarm (3-stage) | Shaurya Jha |
| `event_logger.cpp` | Trip event logging to CSV | Avni Jain |
| `dashboard_ui.cpp` | Live HUD with EAR/MAR bars + risk gauge | Aarna Singh |
| `head_pose.cpp` | Head nod / drop detection via solvePnP | Niveditha |

## Setup

### Dependencies
```bash
brew install opencv dlib curl
```

Download the dlib face landmarks model:
```bash
wget http://dlib.net/files/shape_predictor_68_face_landmarks.dat.bz2
bunzip2 shape_predictor_68_face_landmarks.dat.bz2
```

### Phone Alerts
Sign up at https://pushover.net (free), then edit `config.h`:
```cpp
constexpr const char* PUSHOVER_APP_TOKEN = "your_token";
constexpr const char* PUSHOVER_USER_KEY  = "your_key";
```

### Build
```bash
mkdir build && cd build
cmake ..
make -j4
./drowsy_detector
```

## Git Workflow

Each team member works on their own branch:
```bash
git checkout -b feature/alert-phone     # member 1
git checkout -b feature/audio-alert     # member 2
git checkout -b feature/event-logger    # member 3
git checkout -b feature/dashboard-ui    # member 4
git checkout -b feature/head-pose       # member 5
```

Only touch your own `.cpp/.h` pair + shared headers if needed.
Open a pull request into `main` when ready.

## Thresholds (tunable in config.h)

| Parameter | Default | Meaning |
|-----------|---------|---------|
| `EAR_THRESHOLD` | 0.25 | Eye aspect ratio below this = eyes closing |
| `MAR_THRESHOLD` | 0.60 | Mouth aspect ratio above this = yawning |
| `DROWSY_CONSEC` | 20 | Frames below EAR threshold before alert |
| `YAWN_CONSEC` | 15 | Frames above MAR threshold before alert |
