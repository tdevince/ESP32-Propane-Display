#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <NetworkUdp.h>
#include <ArduinoOTA.h>
#include <FS.h>
#include <LittleFS.h>  //File system on ESP32
#include <WiFiManager.h> 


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

String ESPHostName="ESP32_Demo";


/**
 * @brief start the LittleFS file system.  For first time, set FORMAT_LITTLEFS_IF_FAILED to true
 * to format memory the first time.  Otherwise, set to false.
 * 
 */
void prepareLittleFS()
{
  if(!LittleFS.begin(FORMAT_LITTLEFS_IF_FAILED)){
    Serial.print("LittleFS mount failed");
    return;
  }
}



/**
 * @brief Initializes the WiFi Connection
 * 
 */
void initWiFi()
{
  Serial.println("Booting");
  WiFi.hostname(ESPHostName.c_str());
  WiFi.mode(WIFI_STA);

  wifiManager.setTimeout(120);
  //wifiManager.resetSettings();  //For testing, reset credentials
 

  // Automatically connect using saved credentials,
  // if connection fails, it starts an access point with the specified name ( "Salt Monitor"),
  // if empty will auto generate SSID, if password is blank it will be anonymous AP (wm.autoConnect())
  // then goes into a blocking loop awaiting configuration and will return success result
 
  bool res;
  // res = wifiManager.autoConnect(); // auto generated AP name from chipid
  res = wifiManager.autoConnect("ESP32 Demo"); // anonymous ap
  //res = wifiManager.autoConnect("Feed Monitor"); // anonymous ap
  

  //res = wifiManager.autoConnect("Salt Monitor","password"); // password protected ap

if(!res) 
{
  Serial.println("Failed to connect");
  ESP.restart();
} else 
{
  //if you get here you have connected to the WiFi    
  Serial.println("connected... :)");
}   
/*
  while (WiFi.waitForConnectResult() != WL_CONNECTED) {
    Serial.println("Connection Failed! Rebooting...");
    delay(5000);
    ESP.restart();
  }
*/
}

/**
 * @brief Initializes ArduinoOTA, Keep this code to allow WiFi updates
 *   
 * // Port defaults to 3232
  // ArduinoOTA.setPort(3232);

  // Hostname defaults to esp3232-[MAC]
  // ArduinoOTA.setHostname("myesp32"); note use WiFi.HostName() in initWiFi instead

  // No authentication by default
  // ArduinoOTA.setPassword("admin");

  // Password can be set with it's md5 value as well
  // MD5(admin) = 21232f297a57a5a743894a0e4a801fc3
  // ArduinoOTA.setPasswordHash("21232f297a57a5a743894a0e4a801fc3");
 */
void initOTA()
{

  ArduinoOTA
    .onStart([]() {
      String type;
      if (ArduinoOTA.getCommand() == U_FLASH) {
        type = "sketch";
      } else {  // U_SPIFFS
        type = "filesystem";
      }
      // NOTE: if updating SPIFFS this would be the place to unmount SPIFFS using SPIFFS.end()
      Serial.println("Start updating " + type);
    })
    .onEnd([]() {
      Serial.println("\nEnd");
    })
    .onProgress([](unsigned int progress, unsigned int total) {
      Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
    })
    .onError([](ota_error_t error) {
      Serial.printf("Error[%u]: ", error);
      if (error == OTA_AUTH_ERROR) {
        Serial.println("Auth Failed");
      } else if (error == OTA_BEGIN_ERROR) {
        Serial.println("Begin Failed");
      } else if (error == OTA_CONNECT_ERROR) {
        Serial.println("Connect Failed");
      } else if (error == OTA_RECEIVE_ERROR) {
        Serial.println("Receive Failed");
      } else if (error == OTA_END_ERROR) {
        Serial.println("End Failed");
      }
    });
    

  ArduinoOTA.begin();


  Serial.println("Ready");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  Serial.println(WiFi.getHostname());

}

/**
 * @brief Get the Sys Mode object from the file system.  If the file does not exist, write Mode_Normal to the file system.
 * 
 */
void getFileData()
{

  //Read SysMode from Flash, if file does not exist, write Mode_Normal.
  if(LittleFS.exists("/dataFile.txt"))
  {
    File myFile=LittleFS.open("/dataFile.txt",FILE_READ);
    myFile.read((byte *)&FileDataTest, sizeof(FileDataTest));
    myFile.close();
    char buffer[20];
    sprintf(buffer, "File Data Test = %d", FileDataTest); // Convert the integer to a string
    Serial.println(buffer);
  //  myFile.close();
  } else {
    FileDataTest=10;
    File myFile=LittleFS.open("/dataFile.txt",FILE_WRITE);
    myFile.write((byte *)&FileDataTest, sizeof(FileDataTest));
    myFile.close();
  }

}

void setup() 
{
  Serial.begin(115200);
  prepareLittleFS();

  initWiFi();
  initOTA();
  
}

void loop() 
{
  ArduinoOTA.handle();  //handles Over The Air updates
  if(millis() - lastUpdate > updateInterval) {
    lastUpdate = millis(); // Update the last update time
    Serial.println("Updating...");
  
  getFileData(); // Get the file data from the file system
  FileDataTest++;
  File myFile=LittleFS.open("/dataFile.txt",FILE_WRITE);
  myFile.write((byte *)&FileDataTest, sizeof(FileDataTest));
  myFile.close();
  }
  
}