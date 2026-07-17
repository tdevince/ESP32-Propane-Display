#include <Arduino.h>
#include "TimeFunc.h"
#include "Definitions.h"
#include <NTPClient.h>
#include <WiFiUdp.h>


/**
 * @brief Check to see if time is Daylignt Savings time
 * 
 * @return true if DST
 * @return false if Standard time
 */
bool DST()
{
  bool dst=false;
  time_t epochTime = timeClient.getEpochTime();
  //Get a time structure
  struct tm *ptm = gmtime ((time_t *)&epochTime); 
  int thisDay = ptm->tm_mday;
  int thisMonth = ptm->tm_mon+1;
  int thisWeekday = timeClient.getDay()+1;//Set Sunday to 1 instead of NTPClinet using 0 for Sunday
  int thisHour = timeClient.getHours();

  if(thisMonth == 11 && thisDay < 8 && thisDay < thisWeekday)
  {
    dst=true;
  }
  if(thisMonth == 11 && thisDay < 8 && thisWeekday == 1 && thisHour < 1)
  {
    dst=true;
  }

  if(thisMonth < 11 && thisMonth > 3) dst = true;
  
  if(thisMonth == 3 && thisDay > 7 && thisDay >= (thisWeekday + 7))
  {
    if(!(thisWeekday == 1 && thisHour < 2)) dst = true;
  }
  
  return dst;
}


/**
 * @brief checks for DST and updates timeClient
 * 
 */
void UpdateTime() {
  if (DST()){
    utcOffsetInSeconds=-18000;
  } else{
    utcOffsetInSeconds=-21600;
  }
  timeClient.setTimeOffset(utcOffsetInSeconds);
  timeClient.update();
  //update the DayofYear  based upon the local time from timeClient
  time_t epochTime = timeClient.getEpochTime();
  struct tm *ptm = localtime((time_t *)&epochTime);
  DayofYear = ptm->tm_yday + 1; // tm_yday is 0-based, so add 1 to make it 1-based
}


  /**
   * @brief Returns a string of the date in the format MM/DD/YYYY
   * 
   * @param day The day as a uint16_t
   * @param month The month as a uint16_t
   * @param year The year as a uint16_t
   * @return String The formatted date string
   */
  String formatDate(uint16_t day, uint16_t month, uint16_t year) {
    char dateStr[11];
    sprintf(dateStr, "%02d/%02d/%04d", month, day, year);
    return String(dateStr);
  
  }

// ------------------------------------------------------------
// Returns true when the current time is hh:00 or hh:30,
// EXCEPT 00:00 which is intentionally skipped.
// ------------------------------------------------------------
bool IsHalfHourSampleTime()
{
    int hr  = timeClient.getHours();
    int min = timeClient.getMinutes();

    if (hr == 0 && min == 0)
        return false;   // skip midnight

    return (min == 0 || min == 30);
}

// ------------------------------------------------------------
// Returns true only ONCE per hh:00 or hh:30 event.
// Uses BattSampleArmed + LastMinuteChecked from Definitions.cpp
// ------------------------------------------------------------
bool ShouldSampleNow()
{
    int min = timeClient.getMinutes();

    // If minute changed, re-arm the sample flag
    if (min != LastMinuteChecked)
    {
        BattSampleArmed = true;
        LastMinuteChecked = min;
    }

    // Only fire once per event
    if (BattSampleArmed && IsHalfHourSampleTime())
    {
        BattSampleArmed = false;   // consume the event
        return true;
    }

    return false;
}

// ------------------------------------------------------------
// Optional explicit re-arm (not usually needed)
// ------------------------------------------------------------
void ArmNextSample()
{
    BattSampleArmed = true;
}

#include "TimeFunc.h"
#include "Definitions.h"

// ------------------------------------------------------------
// Returns "mm/dd/yy" in outDate8 (must be char[9])
// ------------------------------------------------------------
void GetDateString(char* outDate8)
{
    time_t epoch = timeClient.getEpochTime();
    struct tm* ptm = localtime(&epoch);

    uint16_t year  = ptm->tm_year + 1900;
    uint8_t  month = ptm->tm_mon + 1;
    uint8_t  day   = ptm->tm_mday;

    sprintf(outDate8, "%02d/%02d/%02d", month, day, year % 100);
}

// ------------------------------------------------------------
// Returns "hh:mm" in outTime6 (must be char[6])
// ------------------------------------------------------------
void GetTimeString(char* outTime6)
{
    time_t epoch = timeClient.getEpochTime();
    struct tm* ptm = localtime(&epoch);

    uint8_t hour   = ptm->tm_hour;
    uint8_t minute = ptm->tm_min;

    sprintf(outTime6, "%02d:%02d", hour, minute);
}


