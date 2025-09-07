#include <Arduino.h>
#include "Definitions.h"

uint32_t updateInterval=10000; // Update interval for OTA updates
uint32_t lastUpdate=0; // Last update time for OTA updates
uint16_t FileDataTest=0; // Test variable for file data
String ESPHostName="Propane_Display";

//#define LED_PIN 18
const uint8_t DisplayPin=36; //pin for pressing the cycle button

//Analog Meter Constants
const uint32_t MeterFG=TFT_WHITE;
const uint32_t MeterBG=TFT_BLACK;
const uint32_t MeterX=0;
const  uint32_t MeterY=0;
const  uint32_t MeterWidth=480;
const  uint32_t MeterHeight=320;
const  float arcFactor = 0.0174532925; //Conversion Degrees to Radians

const float BatConv=0.0045586;  //conversion factor ADC counts to volts
const uint32_t bounceinterval=1000; //interval to wait before rearming switch to avoid bouncing.

uint16_t YearlyData[365][4]; //Array to hold daily data for a year, four times a day.
uint16_t DayofYear=0; //Day of the year index
uint32_t DayArray[DaysMax];//array to hold date and level for 100 days
uint32_t QHrArray[QHMax]; //array to hold quarter hour readings, enough for 5 days
uint16_t QHrIndex=0;  //Index for current Qhr array place
uint16_t DayIndex=0;  //Index for current Day Array place
uint8_t PlotType=PlotGauge; //Variable to determine what to plot
uint8_t OldPlotType = 0; //variable to track a change in chart type
uint16_t grXMax=MeterWidth-20; //X max dimension of chart
uint16_t grXMin=MeterX+45; // X Min dimension of chart
uint16_t grYMax=MeterHeight-45; //Y Max dimension of chart
uint16_t grYMin=MeterY+20; // Y Min dimensino of chart
String RefillTimeString; //display string for the last refill time
String RefillVolString;//string for refill volume
float Daysto20=101; //number of days left to 20% fill.
float OldDaysto20=0;
uint32_t BounceTime=0; //time when switch was pressed, used to create timer to stop switch bounce.

float bLR12 = 0;//trendline slope for 12hr data
float bLR24 = 0;//trendline slope for 24hr data
float bLR48 = 0;//trendline slope for 48hr data
float bLR120 = 0;//trendline slope for 120hr data
float bLR30 = 0;//trendline slope for 30day data

bool QHAlarmFlag=true; //Set Flag to true to record next Qhr reading
bool DayAlarmFlag=true; //Set Flag to true to record next Day reading
bool FirstDraw=true; //flag to see if we need to redraw entire screen

uint16_t osx = 240, osy = 160; // Saved x & y coords for analog meter needle
int old_analog =  -999; // Value last displayed on the meter


volatile bool CycleDisplay=true; //Flag to cycle display

DataStruct LevelData;
DataStruct OldLevelData;
ROMStruct RefillData;
ROMStruct OldRefillData;
MQTT MQTTData;


char daysOfTheWeek[7][12] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
long utcOffsetInSeconds = -18000; //Number of seconds from UTC (-18000=-5hrs)

uint16_t mqtt_port;
/************WiFi Variables************** */
bool WiFiExits = false;  // flag to see if we should have a WiFi connection
bool MQTTExists=false;  // flag to see if we should have a MQTT connection

/**************Timing Variables*************** */
uint32_t lastReconnectAttempt = 0;  //Last time reconnect to MQTT broker attempted
uint32_t lastPublishTime=0;         //Last time Data published to MQTT broker
uint32_t ReconnectInterval=30000;   //interval to try MQTT reconnection attempt
uint32_t PublishInterval=60000;   //interval to publish on MQTT broker
uint32_t LastTimeUpdate=0;         //Last time time was updated
uint32_t UpdateTimeInterval=60000; //Frequency to update time in milliseconds
uint32_t RebootInterval=10*60*1000;  //time interval without WiFi or MQTT connection to force reboot
uint32_t LastWifiConnect=0;      // Time we last had WiFi connection
uint32_t LastMQTTConnect=0;      //Time we last had MQTT connection

/*************Wifi Manager On Demand Variables */
bool OnDemandFlag=false;   //if true turn on Config AP

