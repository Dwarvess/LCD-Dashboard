# Steampunk LCD PC Monitor ⚙️

This project is a hardware/software integration that transmits real-time PC data (active media playback, system time, and live weather) to an Arduino via serial communication, displaying it on an I2C 16x2 LCD screen.

## 🌟 Features
- **Media Integration:** Fetches real-time song, artist, duration, and playback status from Windows `winsdk` (supports Spotify, Chrome, etc.).
- **Giant Custom Clock:** Overcomes the 8-custom-character limit (CGRAM) of the LCD using a "building block" logic to draw massive numbers spanning 2 rows.
- **Independent Dual-Scroll Display:** The left and right sections of the LCD scroll independently during weather modes.
- **Feels-Like Temperature:** Displays real-time temperature and "feels-like" data retrieved from the OpenWeather API.
- **Hardware Mode Switching:** Smooth transitions between 4 different UI modes using a single push button connected to Arduino pin D2.

## 🛠️ Hardware Requirements
- Arduino Nano / Uno
- 16x2 I2C LCD Display
- 1 Push Button (Between Pin D2 and GND)

## 💻 Software Requirements & Setup
To run the Python script on your PC, install the following libraries:
```bash
pip install requests winsdk pyserial