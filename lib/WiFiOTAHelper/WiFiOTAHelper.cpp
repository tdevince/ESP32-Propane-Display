#include <Arduino.h>
#include "WiFiOTAHelper.h"
#include <Definitions.h>  
#include <TimeFunc.h>

extern WiFiManager wifiManager;  //start wifiManager

/**
 * @brief start the LittleFS file system.  For first time, set FORMAT_LITTLEFS_IF_FAILED to true
 * to format memory the first time.  Otherwise, set to false.
 * 
 */
void prepareLittleFS(bool formatIfFailed) {
    if (!LittleFS.begin(formatIfFailed)) {
        Serial.println("LittleFS mount failed");
        return;
    }
    Serial.println("LittleFS mounted successfully");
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

//Read Refill values from Flash, if file does not exist, write 0,0 to file.
  if(LittleFS.exists("/refill.txt"))
  {
    File myFile=LittleFS.open("/refill.txt",FILE_READ);
    myFile.read((byte *)&RefillData, sizeof(RefillData));
    myFile.close();
  } else {
    RefillData.RefillDay=01;
    RefillData.RefillLevel=0;
    RefillData.FillVol=0;
    RefillData.RefillMon=01;
    RefillData.RefillYear=2000;
    File myFile=LittleFS.open("/refill.txt",FILE_WRITE);
    myFile.write((byte *)&RefillData, sizeof(RefillData));
    myFile.close();
  }
/*
    RefillData.RefillDay = 9;
    RefillData.RefillLevel=87;
    RefillData.FillVol=330;
    RefillData.RefillMon=6;
    RefillData.RefillYear=2026;
    File myFile=LittleFS.open("/refill.txt",FILE_WRITE);
    myFile.write((byte *)&RefillData, sizeof(RefillData));
    myFile.close();
 */   

  //Read mqtt values from Flash, if the file does not exist, write blank to file
  if(LittleFS.exists("/MQTT.txt"))
  {
    File myFile=LittleFS.open("/MQTT.txt",FILE_READ);
    myFile.read((byte *)&MQTTData, sizeof(MQTTData));
    myFile.close();
  } else {
    strcpy(MQTTData.MQTTserver,"192.168.0.222");
    strcpy(MQTTData.MQTTport,"1883");
    strcpy(MQTTData.MQTTuser,"mqtt_username");
    strcpy(MQTTData.MQTTpass,"mqtt_password");
    File myFile=LittleFS.open("/MQTT.txt",FILE_WRITE);
    myFile.write((byte *)&MQTTData, sizeof(MQTTData));
    myFile.close();
   }

  wifiManager.setTimeout(120);
  //wifiManager.resetSettings();  //For testing, reset credentials

  // Define a text box, 10 characters maximum for alarm setpoints
  String RefillDate=formatDate(RefillData.RefillDay, RefillData.RefillMon, RefillData.RefillYear);
  WiFiManagerParameter RefillDateBox("ReFillDate_textbox", "Date of Last Refill",RefillDate.c_str(),11);
  WiFiManagerParameter RefillVolhBox("RefillVol_textbox", "Volumne refilled (gal)",String(RefillData.FillVol).c_str(),4);
  WiFiManagerParameter RefillLevelBox("RefillLevel_textbox", "Level after Refill (%)",String(RefillData.RefillLevel).c_str(),4);
  //Define text box for mqqt server, port, user name, password
  WiFiManagerParameter mqtt_serverBox("server", "HA server IP Address", MQTTData.MQTTserver, 40);
  WiFiManagerParameter mqtt_portBox("port", "mqtt port", MQTTData.MQTTport, 6);
  WiFiManagerParameter mqtt_usernameBox("HAusername", "HA username (39char max)", MQTTData.MQTTuser, 40);
  WiFiManagerParameter mqtt_passwordBox("HApassword","HA password (28char max)",MQTTData.MQTTpass,29);

  // Add custom parameter
  wifiManager.addParameter(&RefillDateBox);
  wifiManager.addParameter(&RefillVolhBox);
  wifiManager.addParameter(&RefillLevelBox);
  wifiManager.addParameter(&mqtt_serverBox);
  wifiManager.addParameter(&mqtt_portBox);
  wifiManager.addParameter(&mqtt_usernameBox);
  wifiManager.addParameter(&mqtt_passwordBox);


  // Automatically connect using saved credentials,
  // if connection fails, it starts an access point with the specified name ( "Salt Monitor"),
  // if empty will auto generate SSID, if password is blank it will be anonymous AP (wm.autoConnect())
  // then goes into a blocking loop awaiting configuration and will return success result
 
  bool res;
  // res = wifiManager.autoConnect(); // auto generated AP name from chipid
  res = wifiManager.autoConnect("Propane Display"); // anonymous ap
  //res = wifiManager.autoConnect("Feed Monitor"); // anonymous ap
  

  //res = wifiManager.autoConnect("Salt Monitor","password"); // password protected ap

if(!res) 
{
  Serial.println("Failed to connect");
  ESP.restart();
} else 
{
  //if you get here you have connected to the WiFi    
  WiFiExits=true;
  LastWifiConnect=millis();
  Serial.println("connected... :)");
}   
//if any refill values have changed, update file.
if((String(RefillDateBox.getValue()) != RefillDate)||(String(RefillVolhBox.getValue())!=String(RefillData.FillVol))||(String(RefillLevelBox.getValue()) !=String(RefillData.RefillLevel)))
{
  RefillData.RefillDay=String(RefillDateBox.getValue()).substring(3,5).toInt();
  RefillData.RefillMon=String(RefillDateBox.getValue()).substring(0,2).toInt();
  RefillData.RefillYear=String(RefillDateBox.getValue()).substring(6,10).toInt();
  RefillData.FillVol=String(RefillVolhBox.getValue()).toInt();
  RefillData.RefillLevel=String(RefillLevelBox.getValue()).toInt();
  File myFile=LittleFS.open("/refill.txt",FILE_WRITE);
  myFile.write((byte *)&RefillData, sizeof(RefillData));
  myFile.close();
}

//if MQTT data has changed, update file:
  if((mqtt_serverBox.getValue()!=MQTTData.MQTTserver)||(mqtt_portBox.getValue()!=MQTTData.MQTTport)||
    (mqtt_usernameBox.getValue()!=MQTTData.MQTTuser)||(mqtt_passwordBox.getValue()!=MQTTData.MQTTpass))
    {
    strcpy(MQTTData.MQTTserver,mqtt_serverBox.getValue());
    strcpy(MQTTData.MQTTport,mqtt_portBox.getValue());
    strcpy(MQTTData.MQTTuser,mqtt_usernameBox.getValue());
    strcpy(MQTTData.MQTTpass,mqtt_passwordBox.getValue());
    File myFile=LittleFS.open("/MQTT.txt",FILE_WRITE);
    myFile.write((byte *)&MQTTData, sizeof(MQTTData));
    myFile.close();
    }
   return;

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
void initOTA() {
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
 * @brief Get the filData from the file system.  If the file does not exist, write "10" to the file system.
 * 
 */
void getFileData(const String& filePath, uint16_t& fileData) {
    if (LittleFS.exists(filePath)) {
        File myFile = LittleFS.open(filePath, FILE_READ);
        myFile.read((byte*)&fileData, sizeof(fileData));
        myFile.close();
        Serial.printf("File Data: %d\n", fileData);
    } else {
        fileData = 10; // Default value
        File myFile = LittleFS.open(filePath, FILE_WRITE);
        myFile.write((byte*)&fileData, sizeof(fileData));
        myFile.close();
        Serial.println("File created with default data");
    }
}