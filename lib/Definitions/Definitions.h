#ifndef DEFINITIONS_H
#define DEFINITIONS_H

#include <Arduino.h>
#include <TFT_eSPI.h> // Hardware-specific library

extern uint32_t updateInterval; // Update interval for OTA updates
extern uint32_t lastUpdate; // Last update time for OTA updates
extern uint16_t FileDataTest; // Test variable for file data
extern String ESPHostName;

//#define LED_PIN 18
extern const uint8_t DisplayPin; //pin for pressing screen cycle button

//Analog Meter Constants
extern const uint32_t MeterFG;
extern const uint32_t MeterBG;
extern const uint32_t MeterX;
extern const uint32_t MeterY;
extern const uint32_t MeterWidth;
extern const uint32_t MeterHeight;
extern const float arcFactor; //Conversion Degrees to Radians
extern const float BatConv;  //conversion factor ADC counts to volts
extern const uint32_t bounceinterval; //interval to wait before rearming switch to avoid bouncing.

constexpr uint8_t PlotGauge=1; // Plot the level gauge
constexpr uint8_t  PlotQH=2; //Plot the QHr chart
constexpr uint8_t PlotDay=3; //Plot the Day chart
constexpr uint16_t QHMax=480;  // maximum number of quart hours in QHArray
constexpr uint16_t DaysMax=100;  //maximum number of days in DayArray


extern uint16_t YearlyData[][4]; //Array to hold daily data for a year, four times a day.
extern uint16_t DayofYear; //Day of the year index
extern uint32_t DayArray[DaysMax];//array to hold date and level for 100 days
extern uint32_t QHrArray[QHMax]; //array to hold quarter hour readings, enough for 5 days
extern uint16_t QHrIndex;  //Index for current Qhr array place
extern uint16_t DayIndex;  //Index for current Day Array place
extern uint8_t PlotType; //Variable to determine what to plot
extern uint8_t OldPlotType; //variable to track a change in chart type
extern uint16_t grXMax; //X max dimension of chart
extern uint16_t grXMin; // X Min dimension of chart
extern uint16_t grYMax; //Y Max dimension of chart
extern uint16_t grYMin; // Y Min dimensino of chart
extern String RefillTimeString; //display string for the last refill time
extern String RefillVolString;//string for refill volume
extern float Daysto20; //number of days left to 20% fill.
extern float OldDaysto20;
extern uint32_t BounceTime; //time when switch was pressed, used to create timer to stop switch bounce.

extern float bLR12;//trendline slope for 12hr data
extern float bLR24;//trendline slope for 24hr data
extern float bLR48;//trendline slope for 48hr data
extern float bLR120;//trendline slope for 120hr data
extern float bLR30;//trendline slope for 30day data

extern bool QHAlarmFlag; //Set Flag to true to record next Qhr reading
extern bool DayAlarmFlag; //Set Flag to true to record next Day reading
extern bool FirstDraw; //flag to see if we need to redraw entire screen

extern uint16_t osx, osy; // Saved x & y coords for analog meter needle
extern int old_analog; // Value last displayed on the meter

extern volatile bool CycleDisplay; //Flag to cycle display

struct DataStruct  //structure of incoming data
{
  uint32_t BattCount;  //ADC count of Battery voltage
  uint8_t Level; //Calculated level

};

struct ROMStruct //structure for file data
{
  uint16_t RefillDay;
  uint16_t RefillMon;
  uint16_t RefillYear;
  uint16_t FillVol;
  uint8_t RefillLevel;
};

//Structure for MQTT credentials
struct MQTT{
  char MQTTserver[40];
  char MQTTuser[40];
  char MQTTpass[29];
  char MQTTport[6];
};

extern DataStruct LevelData;
extern DataStruct OldLevelData;

extern ROMStruct RefillData;
extern ROMStruct OldRefillData;
extern MQTT MQTTData;

extern char daysOfTheWeek[][12];
extern long utcOffsetInSeconds; //Number of seconds from UTC (-18000=-5hrs)


//MQTT settings:
// Propane Level MQTT Settings
#define mqtt_clientId "propane-sensor"
#define TOPIC_LEVEL_CONF "homeassistant/sensor/propane_level/config"
#define TOPIC_BATTERY_CONF "homeassistant/sensor/propane_battery/config"
#define TOPIC_STATE "homeassistant/sensor/propane/state"

#define LEVEL_NAME "Propane Level"
#define BATTERY_NAME "Prpane Battery"

extern uint16_t mqtt_port;

/************WiFi Variables************** */
extern bool WiFiExits;  // flag to see if we should have a WiFi connection
extern bool MQTTExists;  // flag to see if we should have a MQTT connection

/**************Timing Variables*************** */
extern uint32_t lastReconnectAttempt;  //Last time reconnect to MQTT broker attempted
extern uint32_t lastPublishTime;         //Last time Data published to MQTT broker
extern uint32_t ReconnectInterval;   //interval to try MQTT reconnection attempt
extern uint32_t PublishInterval;   //interval to publish on MQTT broker
extern uint32_t LastTimeUpdate;         //Last time time was updated
extern uint32_t UpdateTimeInterval; //Frequency to update time in milliseconds
extern uint32_t RebootInterval;  //time interval without WiFi or MQTT connection to force reboot
extern uint32_t LastWifiConnect;      // Time we last had WiFi connection
extern uint32_t LastMQTTConnect;      //Time we last had MQTT connection

/*************Wifi Manager On Demand Variables */
extern bool OnDemandFlag;   //if true turn on Config AP


#endif // DEFINITIONS_H