#include <Arduino.h>

#include <WiFiOTAHelper.h> // WiFi OTA Helper library


/**WARNING*********************************************************
 * *******WARNING**************************************************
 * **************WARNING******************************************
 * Warning:  Before flashing a new ESP32, first upload code with 
 * "FORMAT_LITTLEFS_IF_FAILED" set to "true"  Then reflash with 
 * "FORMAT_LITTLEFS_IF_FAILED" set to "false".  Otherwise the file system
 * will not be formatted, and will not properly store login information.  The
 * ESP32 may then no  longer be able to connect via WiFi.  If a USB is not
 * available, the ESP32 may then become trash!!!
 * 
 */

#define FORMAT_LITTLEFS_IF_FAILED true//only need to format FS the first time

uint32_t updateInterval=10000; // Update interval for OTA updates
uint32_t lastUpdate=0; // Last update time for OTA updates

uint16_t FileDataTest=0; // Test variable for file data

WiFiManager wifiManager;  //start wifiManager

String ESPHostName="ESP32_Wifimngr_Demo";


void setup() 
{
  Serial.begin(115200);

  // Initialize LittleFS
  prepareLittleFS(FORMAT_LITTLEFS_IF_FAILED);

  // Initialize WiFi and OTA
  initWiFi(ESPHostName, wifiManager);
  initOTA();
  
}

void loop() 
{
  ArduinoOTA.handle();  //handles Over The Air updates
  if(millis() - lastUpdate > updateInterval) {
    lastUpdate = millis(); // Update the last update time
    Serial.println("Updating...");
  
  getFileData("/dataFile.txt", FileDataTest); // Get the file data from the file system
  FileDataTest++;
  File myFile=LittleFS.open("/dataFile.txt",FILE_WRITE);
  myFile.write((byte *)&FileDataTest, sizeof(FileDataTest));
  myFile.close();
  }
  
}