IoT Based Hit-and-Run Mitigation System

IoT Based Hit-and-Run Mitigation System > An Intelligent "Black Box" & Emergency Response Solution for Modern Vehicles.

Abstract
IoT Based Hit-and-Run Mitigation System is a cutting-edge Internet of Things (IoT) solution engineered to revolutionize road safety by addressing two critical challenges: the delayed response of emergency services during the "Golden Hour" and the lack of forensic evidence in hit-and-run incidents. By integrating advanced sensor fusion with cloud-based automation, FOIDS functions as an autonomous "Black Box" and intelligent first responder for modern vehicles.
At the heart of the system lies the ESP32 microcontroller, which serves as the central processing unit. It continuously monitors vehicle dynamics using an MPU6050 accelerometer to detect high G-force impacts (>2.0G) indicative of crashes, and an HC-SR04 ultrasonic sensor to identify proximity collisions (<15cm). Precise geolocation is maintained via a NEO-6M GPS module. Crucially, an independent ESP32-CAM module acts as a visual "Black Box," capturing high-resolution burst photos immediately upon impact and storing them locally on a tamper-proof SD card for forensic analysis.
When an accident is detected, the system instantly uploads critical telemetry to a Google Firebase Realtime Database and triggers an n8n automation workflow to dispatch SOS alerts via WhatsApp with live Google Maps coordinates. The system features a unified Web Command Center with role-specific interfaces for Drivers, Police, Hospitals, and RTOs, ensuring a rapid, coordinated response.


Key Features
1. Instant Crash Detection: Uses 6-axis IMU sensor fusion to detect impacts with <100ms latency.
2. Automated SOS: Sends WhatsApp/SMS alerts with exact GPS coordinates to emergency contacts without user intervention.
3. Visual Black Box: Captures forensic-grade images of the accident scene, stored locally on an SD card.
4. False Alarm Prevention: 60-second "Cooldown Window" allows drivers to cancel accidental triggers via a Chatbot.
5. Hospital Triage Integration: Dashboard displays victim's blood type and allergies for incoming trauma teams.
6. Tactical Police Map: Live tracking dashboard for law enforcement to navigate directly to the crash site.

Hardware Specifications
Component
1. ESP32-WROOM-32
2. MPU6050
3. NEO-6M GPS
4. HC-SR04
5. ESP32-CAM
6. SIM800L
7. MicroSD Card


Tech Stack
1. Firmware: C++ (PlatformIO)
2. Backend: Google Firebase Realtime Database
3. Automation: n8n (Workflow Automation Tool)
4. Messaging: Twilio API (WhatsApp/SMS)
5. Frontend: HTML5, CSS3 (Tailwind), JavaScript (Leaflet.js for Maps, Chart.js for Telemetry)

Installation & Setup
1. Hardware Connections
Wire the components according to the pinout defined in src/main.cpp:
MPU6050: SDA(21), SCL(22)
GPS: RX(16), TX(17)
Ultrasonic: Trig(33), Echo(35)
ESP32-CAM Trigger: Connect WROOM Pin 32 -> CAM Pin 13.

2. Firmware Flashing
Clone this repository.
Open the folder in VS Code with the PlatformIO extension.
Update src/main.cpp with your credentials:

const char* WIFI_SSID = "Your_SSID";
const char* WIFI_PASSWORD = "Your_Password";
#define API_KEY "Your_Firebase_API_Key"

Connect ESP32 via USB and click Upload.

4. Cloud Configuration
Create a Firebase Project.
Import the schema from Database/schema.json to Realtime Database.
Set up n8n workflows by importing the JSON files from the Automation/ folder.
Link n8n to your Twilio Sandbox.

Usage Guide
1. The Dashboard
Open index.html in any browser. Use the top-right toggle to switch views:
Driver View: Monitor speed and system status.
Police View: Track the vehicle on a tactical map.
Hospital View: View critical patient medical data.

2. The Chatbot
Send these commands to the Twilio number:
STATUS: Get live system telemetry.
LOCATION: Get a Google Maps link.
FALSE: Cancel an active alarm.
HELP: Escalates the alarm to emergency services instantly.

Future Scope
V2V Communication: Broadcasting accident data to nearby vehicles to prevent pile-ups.
AI Edge Computing: Implementing TinyML on ESP32 to distinguish potholes from crashes.

Blockchain Storage: Storing accident logs on a blockchain for immutable legal evidence.

📄 License

This project is open-source and licensed under the MIT License.
