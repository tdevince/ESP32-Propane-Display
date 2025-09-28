#include <Arduino.h>
#include <DataFunc.h>
#include <Definitions.h>
#include <GraphFunc.h>
#include <WebServer.h>
#include <WiFi.h>
#include <NTPClient.h>

extern NTPClient timeClient;       //Initialize timeClient

/**
 * @brief Updates RefillTimeString and REfillVolString for new data
 * 
 */
void SetLastRefill()
{
    time_t epochTime = timeClient.getEpochTime();
    struct tm *ptm = localtime((time_t *)&epochTime); // Local time already adjusted

    RefillData.RefillDay   = ptm->tm_mday;
    RefillData.RefillMon   = ptm->tm_mon + 1;
    RefillData.RefillYear  = ptm->tm_year + 1900;
    RefillData.RefillLevel = LevelData.Level;

    // Calculate yesterday's index
    uint16_t yesterdayIndex;
    if (DayofYear > 1) {
        yesterdayIndex = DayofYear - 2;
    } else {
        int year = ptm->tm_year + 1900;
        bool isLeapYear = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
        yesterdayIndex = isLeapYear ? 365 : 364;
    }

    // Use slot 0 (0:15) for previous level
    uint16_t previousLevel = YearlyData[yesterdayIndex][0];
    uint16_t currentLevel  = LevelData.Level;

    // Compute fill volume in gallons
    int16_t levelChange = currentLevel - previousLevel;
    RefillData.FillVol = (levelChange > 0) ? levelChange * 10 : 0;

    // Write to flash
    File file = LittleFS.open("/Refill.txt", FILE_WRITE);
    if (file) {
        file.write((byte *)&RefillData, sizeof(RefillData));
        file.close();
    }
 
}

/**
 * @brief Determines the number of days to 20% fill
 * 
 * @return uint16_t number of days to 20%, set to 101 days or less.
 */
float TrendAnalysis() {
    // Prepare 8 data points: slots 0–3 for today and yesterday
    uint16_t todayIndex = DayofYear - 1;
    uint16_t yesterdayIndex;

    time_t epochTime = timeClient.getEpochTime();
    struct tm *ptm = localtime((time_t *)&epochTime);
    int year = ptm->tm_year + 1900;
    bool isLeapYear = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);

    yesterdayIndex = (DayofYear > 1) ? DayofYear - 2 : (isLeapYear ? 365 : 364);

    float x[8], y[8];
    uint8_t count = 0;

    // Assign time indices: 0 to 7 (older to newer)
    for (uint8_t i = 0; i < 4; i++) {
        if (YearlyData[yesterdayIndex][i] > 0) {
            x[count] = count;
            y[count] = YearlyData[yesterdayIndex][i];
            count++;
        }
    }
    for (uint8_t i = 0; i < 4; i++) {
        if (YearlyData[todayIndex][i] > 0) {
            x[count] = count;
            y[count] = YearlyData[todayIndex][i];
            count++;
        }
    }

    if (count < 2) return 101.0f; // Not enough data for trend

    // Least squares fit: y = mx + b
    float sumX = 0, sumY = 0, sumXY = 0, sumXX = 0;
    for (uint8_t i = 0; i < count; i++) {
        sumX += x[i];
        sumY += y[i];
        sumXY += x[i] * y[i];
        sumXX += x[i] * x[i];
    }

    float slope = (count * sumXY - sumX * sumY) / (count * sumXX - sumX * sumX);
    float intercept = (sumY - slope * sumX) / count;

    // Predict when level will reach 20%
    if (slope >= 0) return 101.0f; // No decline

    float daysRemaining = (20.0f - intercept) / slope / 4.0f; // 4 slots per day

    return (daysRemaining > 100.0f) ? 101.0f : daysRemaining;
}

/**
 * @brief When called, will update the YearlyData with the current leveldata.
 * if necessary will also call the SetLastRefill
 * 
 */
void updateLevelData()
{
    // Determine which slot to update
    int slot = -1;

    time_t epochTime = timeClient.getEpochTime();
    struct tm *ptm = localtime((time_t *)&epochTime); // Local time already adjusted

    int hour = ptm->tm_hour;
    int minute = ptm->tm_min;

    // Use SlotTime structure to find matching slot
    for (uint8_t i = 0; i < numSlots; i++) {
        if (hour == slotTimes[i].hour && minute == slotTimes[i].minute) {
            slot = slotTimes[i].slot;
            break;
        }
    }

    // Update YearlyData if we're at a valid slot and DayofYear is in range
    if (slot >= 0 && DayofYear >= 1 && DayofYear <= 366) 
    {
      YearlyData[DayofYear - 1][slot] = LevelData.Level;
      File myFile=LittleFS.open("/Level.txt",FILE_WRITE);
      myFile.write((byte *)&YearlyData, sizeof(YearlyData));
      myFile.close();
      UpdateFlag = false; // Reset the update flag after updating
    }

 
  //Check to see if we need to reset the Refill Time (only reset for greater than 5% change)
// 🔍 Refill logic with rollover and leap year awareness
uint16_t yesterdayIndex;

if (DayofYear > 1) {
    yesterdayIndex = DayofYear - 2; // Normal case
} else {
    // DayofYear == 1 → Jan 1 → wrap to Dec 31
    // Check if current year is leap year
    time_t epochTime = timeClient.getEpochTime();
    struct tm *ptm = localtime((time_t *)&epochTime);
    int year = ptm->tm_year + 1900;

    bool isLeapYear = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    yesterdayIndex = isLeapYear ? 365 : 364;
}

// Use slot 0 (00:15) for comparison
uint16_t previousLevel = YearlyData[yesterdayIndex][0];
uint16_t currentLevel = LevelData.Level;

if (previousLevel > 10) {
    float increasePercent = ((float)(currentLevel - previousLevel) / previousLevel) * 100.0;

    if (increasePercent > 5.0) {
        SetLastRefill(); // ✅ Significant refill detected
    }
  }
   updatePlot();
}

/**
 * @brief handles incoming POST data from the web server. for BattCount and Level
 * and stores these in the LevelData structure. Calls updatePlot()
 * 
 */
void handleGetData() {
  if (myServer.hasArg("value1") && myServer.hasArg("value2")) {
    LevelData.BattCount = myServer.arg("value1").toInt();
    LevelData.Level = myServer.arg("value2").toInt();

    Serial.printf("Received BattCount: %u, Level: %d\n", LevelData.BattCount, LevelData.Level);

    // Process the data here (e.g., update state, trigger logic, etc.)
    myServer.send(200, "text/plain", "Data received");
    updatePlot(); // Update the plot with new data
  } else {
    myServer.send(400, "text/plain", "Missing parameters");
  }
}

/**
 * @brief returns the BattCount and Level data to the web server request
 * 
 */
void handleLevelRequest() {
  // Format response as plain text or JSON
  String response = "BattCount=" + String(LevelData.BattCount) +
                    "; Level=" + String(LevelData.Level) +"/r/n";

  myServer.send(200, "text/plain", response);
}

/**
 * @brief Reads the Level data from the LittleFS file system into the YearlyData array.
 * If the file does not exist, it initializes the array to zero and creates the file.
 * 
 */
void ReadLevelData()
{
    if(LittleFS.exists("/Level.txt"))
  {
    File myFile=LittleFS.open("/Level.txt",FILE_READ);
    myFile.read((byte *)&YearlyData, sizeof(YearlyData));
    myFile.close();
  } else {
    memset(YearlyData, 0, sizeof(YearlyData));
    File myFile=LittleFS.open("/Level.txt",FILE_WRITE);
    myFile.write((byte *)&YearlyData, sizeof(YearlyData));
    myFile.close();
  }
}