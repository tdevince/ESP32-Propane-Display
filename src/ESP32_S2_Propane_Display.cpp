#include <Arduino.h>
#include <Definitions.h> // Definitions header file
#include "WiFiOTAHelper.h" // WiFi OTA Helper library
#include <TFT_eSPI.h> // Hardware-specific library
#include <LittleFS.h>  //File system on ESP32
#include <PubSubClient.h>  //MQTT publish library
#include <ArduinoJson.h>
#include <NTPClient.h>
#include <MQTTFunc.h>
#include <TimeFunc.h>
#include <GraphFunc.h>
#include <DataFunc.h>
#include <WebServer.h>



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

#define FORMAT_LITTLEFS_IF_FAILED false//only need to format FS the first time

WiFiUDP ntpUDP;                     //Setup ntp WiFi connection
WiFiManager wifiManager;  //start wifiManager
NTPClient timeClient(ntpUDP);       //Initialize timeClient
TFT_eSPI tft = TFT_eSPI();       // Invoke custom library
WebServer myServer(80);  //use server to respond to browser requests on port 80 of WiFi network
WiFiClient espClient;    //use client to publish on MQTT broker
PubSubClient client(espClient);  //MQTT client initialization


/**
 * @brief looks to see if the DetectCycle button is pressed 
 * 
 * Note: IRAM_ATTR should be used with ESP32 chips.  This places the interupt routine
 * in RAM.  This is faster than keeping it in flash.  Also, the interrupt may be 
 * missed if flash is being used at the time of interrupt if it's not placed in RAM
 */
void IRAM_ATTR DetectCycle()
{
  if (CycleDisplay)
  {
    CycleDisplay=false;
    BounceTime=millis();
    PlotType++;
  }
}



void setup() 
{
  Serial.begin(115200);

  // Initialize LittleFS
  prepareLittleFS(FORMAT_LITTLEFS_IF_FAILED);

  // Initialize WiFi and OTA
  initWiFi();
  initOTA();


/*********Time Client Begin***** */
  timeClient.setTimeOffset(utcOffsetInSeconds);
  timeClient.begin();
  timeClient.update();

/**********WiFi Server Begin *****/
/*
  myServer.on("/LEVEL", handle_Level);
  myServer.on("/CAL",handle_Cal);
*/  
  myServer.on("/get_data", HTTP_GET, handleGetData);
  myServer.on("/LEVEL", HTTP_GET, handleLevelRequest);
  myServer.begin();
  Serial.println("Server started");



/**********MQATT Client Begin */
String tport=MQTTData.MQTTport;
mqtt_port=tport.toInt();
client.setServer(MQTTData.MQTTserver, mqtt_port);
//client.setCallback(callback);

//initialize data arrays to 0
memset(QHrArray,0,sizeof(QHrArray));
memset(DayArray,0,sizeof(DayArray));

tft.init();
Serial.println("tft init");
tft.setRotation(1);
tft.fillScreen(TFT_BLACK);

/*
    //For testing, the following procedures loads test data into the QHr and Day arrays
    TestQHrData();
    TestDayData();
*/


pinMode(DisplayPin,INPUT_PULLUP); //Pin to cycle display
attachInterrupt(digitalPinToInterrupt(DisplayPin),DetectCycle,FALLING);
  
}

void loop() 
{
  ArduinoOTA.handle();  //handles Over The Air updates  
  myServer.handleClient();  //handle requests to Server (i.e., "/LEVEL")


//Force reboot if lose connection after RebootInterval
if(WiFiExits)  //if we should have WiFi, check last time connected.  Reboot if too long
{
  if(WiFi.isConnected())
  {
    LastWifiConnect=millis();
  } else {
    if(millis()-LastWifiConnect>RebootInterval){ESP.restart();}
  }
}

if(MQTTExists)  // if we should have MQTT, check last time connected, Reboot if too long
{
  if(client.connected())
  {
    LastMQTTConnect=millis();
  } else {
    if(millis()-LastMQTTConnect>RebootInterval){ESP.restart();}
  }
}
if((timeClient.getHours()<1) && (millis()>10800000)){ESP.restart();} //Each midnight reboot

//Update time every UpdateTimeInterval in milliseconds
  if (millis()-LastTimeUpdate>UpdateTimeInterval)
  {
    LastTimeUpdate=millis();
    UpdateTime();
  }
  
  /* MQTT Code to publish to client*/

  //Connect to MQTT broker
  if (!client.connected()) {
    if ( millis() - lastReconnectAttempt > ReconnectInterval) {
      // Attempt to reconnect
      if (reconnect()) {
        lastReconnectAttempt = 0;
      }
    }
  } else {
    // Client connected
    LastMQTTConnect=millis();
    client.loop();
  }
  if(millis()-lastPublishTime>PublishInterval && client.connected())
  {
    lastPublishTime=millis();
    char LevelString[4];
    sprintf(LevelString,"%u",LevelData.Level);
    char BattVolts[6];
    dtostrf(BatConv*float(LevelData.BattCount),5,2,BattVolts);
    publishData(LevelString,BattVolts);
   }

   
  if (PlotType > PlotDay){PlotType = PlotGauge;}//if the plot type is out of range, reset it
  if (OldPlotType != PlotType) //if we have a new Plottype, update the display appropriately.
  {
    FirstDraw=true;  //if we're changing plot types, need to set FirstDraw to true
    OldPlotType = PlotType;
    updatePlot();
  }
  if(!CycleDisplay) // rearm Cycle display button after bounceinterval delay
  {
    if(millis()-BounceTime > bounceinterval){CycleDisplay=true;}
  }

  
}