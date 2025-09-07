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
