/*
 * I2C_Scanner
 * This sketch tests the I2C bus (SDA/SCL lines).
 * It will scan for any devices connected and print their address.
 * * For the MPU6050, you are looking for address 0x68.
 * * Make sure your wiring is:
 * MPU VCC -> ESP32 3.3V
 * MPU GND -> ESP32 GND
 * MPU SDA -> ESP32 Pin 21 (SDA)
 * MPU SCL -> ESP32 Pin 22 (SCL)
 */

 #include <Arduino.h>
 #include <Wire.h>
 
 // --- Pin Definitions (MASTER) ---
 #define MPU_SCL 22
 #define MPU_SDA 21
 
 void setup() {
   Wire.begin(MPU_SDA, MPU_SCL);
   Serial.begin(115200);
   Serial.println("\nI2C Scanner");
   Serial.println("Scanning...");
 }
 
 void loop() {
   byte error, address;
   int nDevices;
 
   nDevices = 0;
   for (address = 1; address < 127; address++) {
     // The i2c_scanner uses the return value of
     // the Write.endTransmisstion to see if
     // a device acknowledged the address.
     Wire.beginTransmission(address);
     error = Wire.endTransmission();
 
     if (error == 0) {
       Serial.print("I2C device found at address 0x");
       if (address < 16)
         Serial.print("0");
       Serial.print(address, HEX);
       Serial.println("  !");
       nDevices++;
     } else if (error == 4) {
       Serial.print("Unknown error at address 0x");
       if (address < 16)
         Serial.print("0");
       Serial.println(address, HEX);
     }
   }
   if (nDevices == 0)
     Serial.println("No I2C devices found\n");
   else
     Serial.println("Scan complete.\n");
 
   delay(5000); // wait 5 seconds for next scan
 }