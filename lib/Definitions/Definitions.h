#ifndef DEFINITIONS_H
#define DEFINITIONS_H

#include <Arduino.h>
#include <TFT_eSPI.h> // Hardware-specific library
#include <stdint.h>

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
constexpr uint8_t  Plot5Day=2; //Plot the QHr chart
constexpr uint8_t Plot100Day=3; //Plot the Day chart


extern uint16_t YearlyData[366][4]; //Array to hold daily data for a year, four times a day.
extern uint16_t DayofYear; //Day of the year index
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

extern bool UpdateFlag; //flag to allow updating YearlyLevelData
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


struct SlotTime {
  int hour;
  int minute;
  int slot;
};

const SlotTime slotTimes[] = {
  {0, 15, 0},
  {6, 0, 1},
  {12, 5, 2},
  {18, 0, 3}
};

const uint8_t numSlots = sizeof(slotTimes) / sizeof(SlotTime);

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

// --- Daily battery log configuration ---

// Half-hour samples from 00:30 to 23:30, skipping 00:00 → 47 entries
constexpr uint8_t NUM_BATT_SAMPLES_PER_DAY = 47;

// One entry: date, time, voltage
struct BattLogEntry
{
    char Date[9];   // "mm/dd/yy" + '\0'
    char Time[6];   // "hh:mm"   + '\0'
    float Voltage;  // dd.dd
};

// Array to hold one day's readings
extern BattLogEntry BattLog[NUM_BATT_SAMPLES_PER_DAY];

// Current index into BattLog (0..NUM_BATT_SAMPLES_PER_DAY-1)
extern uint8_t BattLogIndex;

// --- Sampling control ---

// True when we are allowed to take a sample at hh:00 or hh:30 once
extern bool BattSampleArmed;

// Optional: last minute seen, to help with edge detection if you want it later
extern int8_t LastMinuteChecked;



#endif // DEFINITIONS_H