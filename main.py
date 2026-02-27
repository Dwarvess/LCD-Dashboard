"""
PC to Arduino LCD Monitor - Python Data Bridge
This script fetches active media info (Spotify, browsers, etc.) via Windows winsdk,
system time, and weather data via OpenWeather API, sending them to the Arduino via Serial port.

Requirements: pip install requests winsdk pyserial
"""

import asyncio
from winsdk.windows.media.control import GlobalSystemMediaTransportControlsSessionManager, GlobalSystemMediaTransportControlsSessionPlaybackStatus
import serial
import time
import requests
import datetime

# --- USER SETTINGS (EDIT THESE ACCORDING TO YOUR SYSTEM) ---
ARDUINO_PORT = 'COM4'       # Arduino COM port (e.g., COM3, /dev/ttyUSB0)
BAUD_RATE = 115200          # Serial communication speed
API_KEY = "YOUR_API_KEY_HERE" # OpenWeatherMap API Key
CITY_1 = "Isparta"          # Weather City 1
CITY_2 = "Kumluca"          # Weather City 2

def fix_turkish_chars(text):
    """Replaces Turkish characters with English equivalents to prevent LCD display errors."""
    if not text:
        return ""
    source = "şŞıİçÇöÖüÜğĞ"
    target = "sSiIcCoOuUgG"
    translation_table = str.maketrans(source, target)
    return text.translate(translation_table)

def get_weather(city):
    """Fetches weather description, temperature, and feels-like temperature from OpenWeather API."""
    try:
        url = f"http://api.openweathermap.org/data/2.5/weather?q={city}&appid={API_KEY}&units=metric&lang=tr"
        r = requests.get(url).json()
        temp = str(int(r['main']['temp']))
        feels_like = str(int(r['main']['feels_like'])) 
        desc = r['weather']['description'].title()
        return fix_turkish_chars(desc), temp, feels_like
    except Exception as e:
        print(f"Failed to fetch weather data ({city}): {e}")
        return "Error", "0", "0"

async def get_media_info():
    """Asynchronously fetches active media information from the Windows session."""
    try:
        manager = await GlobalSystemMediaTransportControlsSessionManager.request_async()
        sessions = manager.get_sessions()
        
        valid_apps = ["spotify.exe", "chrome.exe", "msedge.exe", "opera.exe", "firefox.exe", "brave.exe"]
        target_session = None
        
        for session in sessions:
            try:
                app_id = session.source_app_user_model_id.lower()
                if any(app in app_id for app in valid_apps):
                    target_session = session
                    break 
            except:
                continue
                
        if not target_session:
            return "Waiting...", "No Media", "00:00", "0"

        try:
            info = await target_session.try_get_media_properties_async()
            artist = info.artist if info.artist else "Unknown"
            title = info.title if info.title else "Media"
            
            # Title parsing for platforms like YouTube (Artist - Song)
            if artist == "Unknown" and "-" in title:
                parts = title.split("-", 1)
                artist = parts.strip()
                title = parts.strip()

            timeline = target_session.get_timeline_properties()
            if timeline and timeline.end_time:
                duration_secs = int(timeline.end_time.total_seconds())
            else:
                duration_secs = 0
                
            dur_m = duration_secs // 60
            dur_s = duration_secs % 60
            duration_str = f"{dur_m:02d}:{dur_s:02d}"
            
            play_info = target_session.get_playback_info()
            status = play_info.playback_status
            state = "1" if status == GlobalSystemMediaTransportControlsSessionPlaybackStatus.PLAYING else "0"
            
            return artist, title, duration_str, state
            
        except Exception as e:
            return "Error", "Cannot Read", "00:00", "0"

    except Exception as e:
        return "Connection", "None", "00:00", "0"

def main():
    # Initialize Arduino Connection
    try:
        ser = serial.Serial(ARDUINO_PORT, BAUD_RATE, timeout=1)
        time.sleep(2) # Wait for Arduino to boot
        print(f"Connected to Arduino on {ARDUINO_PORT}.")
    except Exception as e:
        print(f"Arduino not found! Please check the port. Error: {e}")
        return

    print("System starting. Data flow initiated...")

    last_weather_update = 0
    w1_desc, w1_temp, w1_his = "...", "0", "0"
    w2_desc, w2_temp, w2_his = "...", "0", "0"

    while True:
        current_time = time.time()

        # Update weather every 10 minutes (600 sec) to avoid API rate limits
        if current_time - last_weather_update > 600:
            w1_desc, w1_temp, w1_his = get_weather(CITY_1)
            w2_desc, w2_temp, w2_his = get_weather(CITY_2)
            last_weather_update = current_time
            print("Weather data updated.")

        # Get system time
        now = datetime.datetime.now()
        hour_str = now.strftime("%H")
        minute_str = now.strftime("%M")
        date_str = now.strftime("%d.%m") 
        
        # Get media data
        artist, song, duration, state = asyncio.run(get_media_info())
        
        # 1. Send Media Package
        msg_media = f"M:{fix_turkish_chars(song)} - {fix_turkish_chars(artist)}|{state}\n"
        ser.write(msg_media.encode('utf-8'))
        time.sleep(0.1) # Brief pause for Arduino buffer safety
        
        # 2. Send Clock Package
        msg_clock = f"T:{hour_str}{minute_str}|{date_str}\n"
        ser.write(msg_clock.encode('utf-8'))
        time.sleep(0.1) 
        
        # 3. Send Weather Package (City 1)
        msg_w1 = f"W1:{CITY_1}|{w1_desc}|{w1_temp}|0|{w1_his}\n"
        ser.write(msg_w1.encode('utf-8'))
        time.sleep(0.1) 

        # 4. Send Weather Package (City 2)
        msg_w2 = f"W2:{CITY_2}|{w2_desc}|{w2_temp}|0|{w2_his}\n"
        ser.write(msg_w2.encode('utf-8'))
        
        # End of loop delay
        time.sleep(0.7) 

if __name__ == "__main__":
    main()