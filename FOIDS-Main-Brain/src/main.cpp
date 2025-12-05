#include <Arduino.h>
#include <Wire.h>
#include <HardwareSerial.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h> 
#include <TinyGPS++.h>
#include <Firebase_ESP_Client.h>
#include <addons/TokenHelper.h> 
#include <addons/RTDBHelper.h> 

const String DEVICE_ID = "MH12-AB-1234"; 
const String OWNER_PHONE = "+919960182405"; 

const char* WIFI_SSID = "Apuroziee";      
const char* WIFI_PASSWORD = "233366666"; 

const float THRESHOLD_FORCE = 2.00; 
const float THRESHOLD_DIST = 15.0;  

const float DEMO_LAT = 18.619401;
const float DEMO_LNG = 73.863169;

#define API_KEY "AIzaSyA4iFTl_bnvkbPvvCGYogyJoZOI3vMaq5Y"
#define DATABASE_URL "https://hit-and-run-system-default-rtdb.asia-southeast1.firebasedatabase.app/"
String N8N_WEBHOOK = "https://apurva2010.app.n8n.cloud/webhook/crash-trigger"; 

#define TRIG_PIN 33
#define ECHO_PIN 35 
#define CAM_TRIGGER_PIN 32
#define GPS_RX_PIN 16
#define GPS_TX_PIN 17
#define SIM_RX_PIN 26
#define SIM_TX_PIN 27
#define MPU_SDA 21
#define MPU_SCL 22
#define MPU_ADDR 0x68

TinyGPSPlus gps;
HardwareSerial SerialGPS(2);
HardwareSerial SerialSIM(1);
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

int16_t ax, ay, az;
double gForce = 0;
float distance = 0;
long duration = 0; 

unsigned long lastPrintTime = 0;
unsigned long lastUploadTime = 0;
unsigned long cooldownStart = 0;
bool inCooldown = false;
bool firebaseReady = false;
bool wifiConnected = false;
int logCounter = 0; 

void initMPU() {
  Wire.begin(MPU_SDA, MPU_SCL);
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B); Wire.write(0); Wire.endTransmission(true);
}

void readMPU() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B); Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 6, 1);
  if (Wire.available() == 6) {
    ax = Wire.read()<<8 | Wire.read();
    ay = Wire.read()<<8 | Wire.read();
    az = Wire.read()<<8 | Wire.read();
    gForce = sqrt(pow(ax, 2) + pow(ay, 2) + pow(az, 2)) / 16384.0;
  }
}

void sendSMS(String msg) {
  SerialSIM.println("AT+CMGF=1"); delay(200);
  SerialSIM.print("AT+CMGS=\""); SerialSIM.print(OWNER_PHONE); SerialSIM.println("\""); delay(200);
  SerialSIM.print(msg); delay(100);
  SerialSIM.write(26); 
}

void sendToN8n(float force, String type) {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    client.setInsecure(); 
    
    HTTPClient http;
    http.setTimeout(15000); 
    http.setReuse(false);   

    if (http.begin(client, N8N_WEBHOOK)) {
        http.addHeader("Content-Type", "application/json");
        
        float lat = DEMO_LAT;
        float lng = DEMO_LNG;
        
        String jsonPayload = "{";
        jsonPayload += "\"g_force\": " + String(force, 4) + ",";
        jsonPayload += "\"type\": \"" + type + "\",";
        jsonPayload += "\"lat\": " + String(lat, 6) + ",";
        jsonPayload += "\"lng\": " + String(lng, 6) + ",";
        jsonPayload += "\"device_id\": \"" + DEVICE_ID + "\"";
        jsonPayload += "}";
        
        int responseCode = http.POST(jsonPayload);
        
        if (responseCode > 0) {
            Serial.println("[N8N] Sending Alert... SUCCESS (" + String(responseCode) + ")");
        } else {
            Serial.println("[N8N] Sending Alert... FAILED (" + http.errorToString(responseCode) + ")");
        }
        http.end();
    } else {
        Serial.println("[N8N] FAILED (Connection refused)");
    }
  }
}

void uploadToFirebase(String type, float force, float lat, float lng) {
  if (!firebaseReady) {
    if (Firebase.ready()) {
       firebaseReady = true;
       Serial.println("[Firebase] Reconnected.");
    } else {
       Serial.println("[Firebase] Not ready. Retrying...");
       return;
    }
  }
  
  String accidentID = String(millis());
  String crashTime = "12:30:00"; 
  if (gps.time.isValid()) {
    crashTime = String(gps.time.hour()) + ":" + String(gps.time.minute()) + ":" + String(gps.time.second());
  }

  String path = "/accidents/" + accidentID;
  Firebase.RTDB.setString(&fbdo, path + "/vehicle_id", DEVICE_ID);
  Firebase.RTDB.setString(&fbdo, path + "/type", type);
  Firebase.RTDB.setFloat(&fbdo, path + "/force", force);
  Firebase.RTDB.setFloat(&fbdo, path + "/lat", lat);
  Firebase.RTDB.setFloat(&fbdo, path + "/lng", lng);
  Firebase.RTDB.setString(&fbdo, path + "/time", crashTime);
  Firebase.RTDB.setString(&fbdo, path + "/status", "PENDING"); 
  Firebase.RTDB.setString(&fbdo, "/live/" + DEVICE_ID + "/status", "CRASH DETECTED");
  
  if (fbdo.httpCode() > 0) {
      Serial.println("[CLOUD] Upload ID: " + accidentID + " ... DONE.");
  } else {
      Serial.println("[CLOUD] Upload FAILED: " + fbdo.errorReason());
  }
  fbdo.clear(); 
}

void handleCrash(String type, float force) {
    Serial.println("\n");
    Serial.println("====================================================");
    Serial.println("           ⚠️  CRITICAL INCIDENT REPORT  ⚠️");
    Serial.println("====================================================");
    Serial.print  ("   TYPE:       "); Serial.println(type);
    Serial.print  ("   G-FORCE:    "); Serial.print(force, 2); Serial.println(" G");
    Serial.print  ("   LOCATION:   "); Serial.print(DEMO_LAT, 6); Serial.print(", "); Serial.println(DEMO_LNG, 6);
    Serial.println("   ACTION:     Alert sent to Cloud & WhatsApp");
    Serial.println("====================================================");
    Serial.println();
    
    digitalWrite(CAM_TRIGGER_PIN, HIGH); delay(100); digitalWrite(CAM_TRIGGER_PIN, LOW);
    
    float lat = DEMO_LAT;
    float lng = DEMO_LNG;

    delay(100); 
    uploadToFirebase(type, force, lat, lng);

    if(wifiConnected) {
       delay(2000); 
       sendToN8n(force, type);
    }
    
    if(!wifiConnected) {
       String link = "http://maps.google.com/?q=" + String(lat,6) + "," + String(lng,6);
       sendSMS("CRASH! " + type + " " + link);
    }

    Serial.println("--- ENTERING COOLDOWN (60s) ---");
    inCooldown = true;
    cooldownStart = millis();
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== FOIDS SYSTEM BOOT ===");
  Serial.println("Initializing Hardware...");
  
  pinMode(TRIG_PIN, OUTPUT); pinMode(ECHO_PIN, INPUT);
  pinMode(CAM_TRIGGER_PIN, OUTPUT); digitalWrite(CAM_TRIGGER_PIN, LOW);
  
  initMPU();
  SerialGPS.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  SerialSIM.begin(9600, SERIAL_8N1, SIM_RX_PIN, SIM_TX_PIN);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("[WiFi] Connecting to ");
  Serial.print(WIFI_SSID);
  
  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 30) { 
      delay(500);
      Serial.print(".");
      retry++;
  }

  if(WiFi.status() != WL_CONNECTED) {
      Serial.println("\n[WiFi] Failed. Offline Mode.");
      wifiConnected = false;
  } else {
      Serial.println("\n[WiFi] Connected.");
      Serial.print("IP Address: ");
      Serial.println(WiFi.localIP());
      wifiConnected = true;
      
      config.api_key = API_KEY;
      config.database_url = DATABASE_URL;
      
      config.timeout.serverResponse = 45 * 1000; 
      config.timeout.socketConnection = 45 * 1000;
      config.timeout.wifiReconnect = 10 * 1000;
      config.timeout.rtdbKeepAlive = 45 * 1000;
      
      fbdo.setBSSLBufferSize(1024, 1024); 
      fbdo.setResponseSize(1024);
      config.token_status_callback = tokenStatusCallback;
      
      Serial.print("[Firebase] Signing up... ");
      delay(3000); 
      
      if (Firebase.signUp(&config, &auth, "", "")) {
        Serial.println("Success.");
        firebaseReady = true;
        Firebase.begin(&config, &auth);
        Firebase.reconnectWiFi(true);
      } else {
        Serial.printf("Failed. Error: %s\n", config.signer.signupError.message.c_str());
        firebaseReady = false;
      }
  }
  
  Serial.println("\n| TIME (ms) | DIST (cm) | G-FORCE | LATITUDE  | LONGITUDE  | SAT | STATUS    |");
  Serial.println("|-----------|-----------|---------|-----------|------------|-----|-----------|");
}

void loop() {
  while (SerialGPS.available() > 0) gps.encode(SerialGPS.read());
  readMPU(); 

  if (gForce > THRESHOLD_FORCE && !inCooldown) {
      handleCrash("IMPACT", gForce);
  }

  if (millis() - lastPrintTime > 1000) {
    
    digitalWrite(TRIG_PIN, LOW); delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH); delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);
    duration = pulseIn(ECHO_PIN, HIGH, 25000); 
    distance = duration * 0.034 / 2.0;
    
    if (distance > 0 && distance < THRESHOLD_DIST && !inCooldown) {
         handleCrash("COLLISION", gForce); 
    }

    if (logCounter > 20) {
        Serial.println("|-----------|-----------|---------|-----------|------------|-----|-----------|");
        Serial.println("| TIME (ms) | DIST (cm) | G-FORCE | LATITUDE  | LONGITUDE  | SAT | STATUS    |");
        Serial.println("|-----------|-----------|---------|-----------|------------|-----|-----------|");
        logCounter = 0;
    }

    Serial.print("| ");
    Serial.print(millis()); Serial.print("\t| ");
    Serial.print(distance, 1); Serial.print("\t| ");
    Serial.print(gForce, 2); Serial.print(" G  | ");
    Serial.print(DEMO_LAT, 6); Serial.print(" | ");
    Serial.print(DEMO_LNG, 6); Serial.print("  | ");
    Serial.print(gps.satellites.value()); Serial.print("   | ");
    
    if(inCooldown) Serial.println("COOLDOWN  |");
    else Serial.println("ARMED     |");
    
    logCounter++;

    if(firebaseReady && wifiConnected && !inCooldown && (millis() - lastUploadTime > 5000)) {
       Firebase.RTDB.setFloat(&fbdo, "/live/" + DEVICE_ID + "/lat", DEMO_LAT);
       Firebase.RTDB.setFloat(&fbdo, "/live/" + DEVICE_ID + "/lng", DEMO_LNG);
       Firebase.RTDB.setFloat(&fbdo, "/live/" + DEVICE_ID + "/speed", 45.5); 
       Firebase.RTDB.setString(&fbdo, "/live/" + DEVICE_ID + "/status", "NORMAL");
       fbdo.clear();
       lastUploadTime = millis();
    }
    
    if (inCooldown && (millis() - cooldownStart > 60000)) { 
        inCooldown = false;
        Serial.println("\n--- SYSTEM RE-ARMED ---");
    }

    lastPrintTime = millis();
  }
}