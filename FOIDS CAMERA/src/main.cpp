#include "esp_camera.h"
#include "Arduino.h"
#include "FS.h"                // SD Card ESP32
#include "SD_MMC.h"            // SD Card ESP32
#include "soc/soc.h"           // Disable brownout problems
#include "soc/rtc_cntl_reg.h"  // Disable brownout problems
#include "driver/rtc_io.h"

// --- AI THINKER PIN MAP ---
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// TRIGGER PIN (Input from WROOM)
// Pin 13 is safe to use ONLY when SD Card is in 1-Bit Mode
#define TRIGGER_PIN 13 

void configCamera(){
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  
  // --- CRITICAL STABILITY SETTINGS ---
  config.xclk_freq_hz = 10000000; // Low speed (10MHz) for stability
  
  // --- FORMAT: GRAYSCALE (Safe Mode) ---
  // Use this if JPEG fails. It is raw data (no compression).
  config.pixel_format = PIXFORMAT_GRAYSCALE; 

  // --- RESOLUTION: LOW (QVGA) ---
  // Grayscale uses 1 byte per pixel. High res will run out of RAM.
  // QVGA = 320x240 pixels
  config.frame_size = FRAMESIZE_QVGA; 
  config.fb_count = 1;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("❌ Camera init failed with error 0x%x\n", err);
    // Error Blinks
    for(int i=0; i<5; i++){ 
      digitalWrite(4, HIGH); delay(100); digitalWrite(4, LOW); delay(100); 
    }
    return;
  }
}

void initSDCard(){
  // --- CRITICAL: 1-BIT MODE ---
  // 'true' forces 1-bit mode, freeing Pin 13 for the Trigger
  if(!SD_MMC.begin("/sdcard", true)){ 
    Serial.println("❌ SD Card Mount Failed");
    return;
  }
  
  uint8_t cardType = SD_MMC.cardType();
  if(cardType == CARD_NONE){
    Serial.println("❌ No SD Card attached");
    return;
  }
  Serial.println("✅ SD Card Mounted (1-Bit Mode)");
}

void takePhoto() {
  camera_fb_t * fb = NULL;
  
  // Flash LED to indicate capture
  digitalWrite(4, HIGH); 
  delay(50);
  
  fb = esp_camera_fb_get();
  
  digitalWrite(4, LOW);

  if(!fb) {
    Serial.println("❌ Camera capture failed");
    return;
  }

  // File extension is .dat because it is raw grayscale data
  String path = "/evidence_" + String(millis()) + ".dat";

  fs::FS &fs = SD_MMC;
  File file = fs.open(path.c_str(), FILE_WRITE);
  if(!file){
    Serial.println("❌ Failed to write to SD Card");
  }
  else {
    file.write(fb->buf, fb->len); 
    Serial.printf("💾 Saved Raw Data: %s\n", path.c_str());
  }
  file.close();
  esp_camera_fb_return(fb);
}

void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0); 
  Serial.begin(115200);
  
  pinMode(TRIGGER_PIN, INPUT_PULLDOWN); 
  pinMode(4, OUTPUT); digitalWrite(4, LOW); // Flash LED

  Serial.println("\n--- BLACK BOX INIT (SAFE MODE) ---");

  configCamera();
  initSDCard();
  
  Serial.println("✅ SYSTEM READY. Send HIGH to Pin 13.");
}

void loop() {
  if (digitalRead(TRIGGER_PIN) == HIGH) {
    Serial.println("\n💥 TRIGGER RECEIVED! RECORDING RAW DATA...");
    
    // Take 3 photos
    for(int i=0; i<3; i++){
        takePhoto();
        delay(200);
    }
    
    Serial.println("✅ Sequence Complete.");
    delay(5000); // Cooldown
  }
}