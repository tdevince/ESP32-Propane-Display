#include <Arduino.h>
#include <DataFunc.h>
#include <Definitions.h>
#include <GraphFunc.h>
#include <WebServer.h>
#include <WiFi.h>


/**
 * @brief Updates RefillTimeString and REfillVolString for new data
 * 
 */
void SetLastRefill()
{
  /*
  time_t t = now();
  RefillData.RefillDay=day(t);
  RefillData.RefillMon=month(t);
  RefillData.RefillYear=year(t);
  RefillData.FillVol=(LevelData.Level-QHrArray[QHrIndex-3]) * 10;
  RefillData.RefillLevel=LevelData.Level;
  RefillTimeString = String(RefillData.RefillMon)+"/"+String(RefillData.RefillDay)+"/"+String(RefillData.RefillYear);
  RefillVolString=String(RefillData.FillVol)+" gal";

  
  // Enter code here to send ReFillData structure to EEPROM
  AT24C32.put(eepromAdd,RefillData.RefillMon); AT24C32.put(eepromAdd+2,RefillData.RefillDay); AT24C32.put(eepromAdd+4,RefillData.RefillYear); 
  AT24C32.put(eepromAdd+6,RefillData.RefillLevel);  AT24C32.put(eepromAdd+8,RefillData.FillVol);
  */
}

/**
 * @brief perform a trendline for the DayArray data and store intercept and slope
 * values in global variables
 * 
 * @param numDays is the number of previous days to evaluate 
 */
void TrendLineDay(uint16_t numDays)
{
  float xbar=0.;
  float ybar=0.;
  float SSxx=0.;
  float SSxy=0.;


  //calculate average x and y values
  for (int i=(DayIndex-(numDays-1)); i<=DayIndex; i++)
  {
    if(i<DaysMax-1) // Check to make sure data is same or reducing if "i" is not the last datapoint
    {
      if(float(DayArray[i+1])-float(DayArray[i]) > 3.){return;} //the next datapoint is greater than this by more than 3% (thus a refill, so do not recalculate)
    }
    xbar=xbar + float(i);
    ybar=ybar+float(DayArray[i]);
  }
  xbar=xbar/float(numDays);
  ybar=ybar/float(numDays);
  //go through again and calculate the SSxx and SSxy values
  for (int i=(DayIndex-(numDays-1)); i<=DayIndex; i++)
  {
    SSxx = SSxx + sq(float(i) - xbar);
    SSxy = SSxy + (float(i)-xbar) * (float(DayArray[i])-ybar);
  }
  bLR30=SSxy/SSxx;
}

/**
 * @brief returns the intercept and slope of trendline of QHr data and
 * stores the data in global trendline variables.
 * 
 * @param numhrs is the number of previous hours to perform trendline evaluation for
 * options are 12, 24, 48 and 120 hours (1/2, 1, 2 and 5 days)
 */
void TrendLineQHr(uint16_t numhrs)
{
  float xbar=0.;
  float ybar=0.;
  float SSxx=0.;
  float SSxy=0.;

  //calculate average x and y values
  for (int i=(QHrIndex-(numhrs*4-1)); i<=QHrIndex; i++)
  {
    if(i < QHMax-1) // Check to make sure data is same or reducing if "i" is not the last datapoint
    {
      if(float(QHrArray[i+1])-float(QHrArray[i]) > 3.){return;} //the next datapoint is greater than this by more than 3% (thus a refill, so do not recalculate)
    }
    xbar=xbar + float(i);
    ybar=ybar+float(QHrArray[i]);
  }
  xbar=xbar/(float(numhrs)*4.);
  ybar=ybar/(float(numhrs)*4.);
  //go through again and calculate the SSxx and SSxy values

  for (int i=(QHrIndex-(numhrs*4-1)); i<=QHrIndex; i++)
  {
    SSxx = SSxx + sq(float(i) - xbar);
    SSxy = SSxy + (float(i)-xbar) * (float(QHrArray[i])-ybar);
  }
  //Calculate  slope for trendlines
  switch (numhrs)
  {
  case 12:
    bLR12=SSxy/SSxx;
    break;
  case 24:
    bLR24=SSxy/SSxx;
    break;
  case 48:
    bLR48=SSxy/SSxx;
   break;
  case 120:
    bLR120=SSxy/SSxx;
    break;
  }
}

/**
 * @brief Determines the number of days to 20% fill
 * 
 * @return uint16_t number of days to 20%, set to 101 days or less.
 */
float TrendAnalysis()
{
  float QHr12=15000.;
  float QHr24=15000.;
  float QHr48=15000.;
  float QHr120=15000.;
  float Day30=999.;
  float TrendResult=101;
  float TrendQR=TrendResult*96.;

  if(QHrIndex >= 12*4-1){TrendLineQHr(12);}
  if(QHrIndex >= 24*4-1){TrendLineQHr(24);}
  if(QHrIndex >= 48*4-1){TrendLineQHr(48);}
  if(QHrIndex == 120*4-1){TrendLineQHr(120);}
  if(DayIndex>=30-1){TrendLineDay(30);}

  if(bLR12<0) //if trend slope is decreasing determine time to 20%
  {
    QHr12=(20.-float(LevelData.Level))/bLR12;
  }
  if(bLR24<0) //if trend slope is decreasing determine time to 20%
  {
    QHr24=(20.-float(LevelData.Level))/bLR24;
  }
  if(bLR48<0) //if trend slope is decreasing determine time to 20%
  {
    QHr48=(20.-float(LevelData.Level))/bLR48;
  }
  if(bLR120<0) //if trend slope is decreasing determine time to 20%
  {
    QHr120=(20.-float(LevelData.Level))/bLR120;
  }
  if(bLR30<0) //if trend slope is decreasing determine time to 20%
  {
    Day30=(20.-float(LevelData.Level))/bLR30;
  }

  if(QHr12 < TrendQR){TrendQR=QHr12;}
  if(QHr24 < TrendQR){TrendQR=QHr24;}
  if(QHr48 < TrendQR){TrendQR=QHr48;}
  if(QHr120 < TrendQR){TrendQR=QHr120;}
  TrendResult=TrendQR/96.;
  if(Day30 < TrendResult){TrendResult=Day30;}

  return TrendResult;
}

/**
 * @brief When called, will update the QHrArray with the current leveldata.
 * if necessary will also call the SetLastRefill
 * 
 */
void updateLevelData()
{
  if(QHrIndex==QHMax-1)
  { //if we are at the end of the array, back all data up one space (overwrite old data)
    if(QHrArray[QHrIndex] != 0) //last data space is not empty, reorder array before recording data
    {
      for (int i=1; i <= QHrIndex; i++)
      {
        QHrArray[i-1] = QHrArray[i];
      }        
    }
    QHrArray[QHrIndex]=LevelData.Level; //record data into index location
  } else 
  {
    //if QHrIndex =0 and Level>0, record data
    if(QHrIndex==0)
    {
      if(QHrArray[QHrIndex]==0)
      {//The first value of the array is empty so record withouth incrementing QHrIndex first
        QHrArray[QHrIndex]=LevelData.Level;
      } else
      {// the first value has already been recorded so increment QHrIndex before recording data
        QHrIndex++;
        QHrArray[QHrIndex]=LevelData.Level;

      }
    } else
    { //We are past the first data point, but less than the max index value, so increment and record
      QHrIndex++;
      QHrArray[QHrIndex]=LevelData.Level;
    }
  }
  updatePlot();
  //Check to see if we need to reset the Refill Time (only reset for greater than 3% change)
  if(QHrIndex > 3) //only check if we have 4 data points or more
  {
    if(float(QHrArray[QHrIndex])-float(QHrArray[QHrIndex-3]) > 3.0){SetLastRefill();} //compare to the reading an hour ago, if increase by more than 3% setlastrefill
  }
}

/**
 * @brief Updates the daily data array with the current level data.
 * 
 * This function manages the DayArray by either appending new data or shifting
 * existing data to make room for new entries. It ensures that the array does not
 * exceed its maximum size (DaysMax) and maintains the order of data.
 * 
 * The function performs the following steps:
 * 1. If the array is full (DayIndex == DaysMax - 1):
 *    - If the last element is not empty, it shifts all elements one position to the left.
 *    - Records the current level data at the last position.
 * 2. If the array is not full:
 *    - If the first position is empty, it records the current level data without incrementing DayIndex.
 *    - If the first position is not empty, it increments DayIndex and records the current level data.
 *    - If DayIndex is greater than 0, it increments DayIndex and records the current level data.
 * 
 * After updating the array, the function calls updatePlot() to refresh the display.
 */
void updateDayData()
{
  if(DayIndex==DaysMax-1) //if we are at the end of the array, back all data up one space (overwrite old data)
  {
    if(DayArray[DayIndex] != 0)
    {//last data space is not empty, reorder array before recording data
      for (int i=1; i <= DayIndex; i++)
      {
        DayArray[i-1] = DayArray[i];
      }        
    }
    DayArray[DayIndex]=LevelData.Level; //record data into index location
  } else // We are not at the end of the array, check if we are at the first data point
  {
    if(DayIndex == 0)  //we are on the first position of the array
    {  
      if(DayArray[DayIndex]==0)  //first position is empty, record data without incrementing
      {
        DayArray[DayIndex]=LevelData.Level;
      }
      else  //first position is not empty, increase index and record
      {
        DayIndex++;
        DayArray[DayIndex]=LevelData.Level;
      }
    } else //we are past the first data location, increment and record
    {
      DayIndex++;
      DayArray[DayIndex]=LevelData.Level;
    }
  }
  updatePlot();
}

/**
 * @brief handles incoming POST data from the web server. for BattCount and Level
 * and stores these in the LevelData structure.
 * 
 */
void handleGetData() {
  if (myServer.hasArg("value1") && myServer.hasArg("value2")) {
    LevelData.BattCount = myServer.arg("value1").toInt();
    LevelData.Level = myServer.arg("value2").toInt();

    Serial.printf("Received BattCount: %u, Level: %d\n", LevelData.BattCount, LevelData.Level);

    // Process the data here (e.g., update state, trigger logic, etc.)
    myServer.send(200, "text/plain", "Data received");
  } else {
    myServer.send(400, "text/plain", "Missing parameters");
  }
}


void handleLevelRequest() {
  // Format response as plain text or JSON
  String response = "BattCount=" + String(LevelData.BattCount) +
                    "; Level=" + String(LevelData.Level) +"/r/n";

  myServer.send(200, "text/plain", response);
}
