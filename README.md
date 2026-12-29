esp32 p10 led matrix notice board

An ESP32-based digital notice board built with two P10 LED matrix panels and a DS3231 Real-Time Clock (RTC). The system displays scrolling announcements alongside the current time and date, with wireless message control through a built-in web interface.

Features

- Scrolling Text Display: Displays custom announcements across two horizontally connected P10 LED panels.
- Real-Time Clock: Displays the current time and date using a DS3231 RTC module.
- Wi-Fi Access Point: Creates its own wireless network, eliminating the need for an external router.
- Web-Based Control: Provides a browser interface for updating the displayed announcement.
- Automatic Message Refresh: Rebuilds the scrolling message with updated RTC information after each scrolling cycle.
- Non-Blocking Scrolling: Uses "millis()"-based timing for continuous marquee movement.
- Hardware Timer Interrupts: Uses timer-driven display scanning for refreshing the LED matrix.

Hardware Requirements

- ESP32 development board.
- Two P10 LED matrix panels (32 × 16 pixels each).
- DS3231 RTC module.
- Suitable power supply.
- Connecting wires.

Software Requirements

- Arduino IDE.
- ESP32 board support package.
- DMD32 library.
- RTClib library.

The "Wire", "WiFi" and "WebServer" libraries are provided by the ESP32 Arduino environment.

System Configuration

The display consists of two horizontally connected P10 panels, providing a combined resolution of 64 × 16 pixels.

The DS3231 communicates with the ESP32 through I2C using the following pin assignments:

Signal| ESP32 Pin
SDA| GPIO 25
SCL| GPIO 26

How It Works

1. The ESP32 initializes the RTC, LED matrix and hardware timer.
2. It creates a Wi-Fi access point.
3. Users connect to the access point using a Wi-Fi-enabled device.
4. They open the web interface using the IP address printed in the Serial Monitor.
5. A custom announcement can be submitted through the webpage.
6. The ESP32 combines the announcement with the current RTC time and date.
7. The complete message scrolls across the LED panels.

Web Interface

The built-in web interface allows users to:

- View the current announcement.
- Enter a new notice.
- Update the display remotely through a browser.

Libraries

- DMD32
- RTClib
- Wire
- WiFi
- WebServer

Author

Onofan Prosper Ude
