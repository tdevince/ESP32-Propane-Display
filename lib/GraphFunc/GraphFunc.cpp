
#include <Arduino.h>
#include <TFT_eSPI.h> // Hardware-specific library
#include <Definitions.h> // Definitions header file
#include <GraphFunc.h> // Graph functions header file
#include <DataFunc.h> // Data functions header file
#include<NTPClient.h> // NTP Client header file



extern TFT_eSPI tft;       // Invoke custom library
extern NTPClient timeClient;       //Initialize timeClient


/**
 * @brief Draws a refill marker on the gauge display.
 *
 * This function draws a triangular marker on the gauge display to indicate a refill level.
 *
 * @param MarkerValue The value of the marker, ranging from 0 to 100.
 * @param MarkerColor The color of the marker in 32-bit RGB format.
 */
void DrawRefillMarker(uint8_t MarkerValue, uint32_t MarkerColor)
{
  uint32_t MeterXC = MeterWidth/2 + MeterX;
  uint32_t MeterYC = 2*MeterHeight/3 + MeterY-20;

  float angle=float(MarkerValue)*260/100;
  float sx=cos((angle-220)*arcFactor);
  float sy=sin((angle-220)*arcFactor);
  uint16_t x0=sx*138+MeterXC;
  uint16_t y0=sy*138+MeterYC;
  uint16_t MarkerLeg=15;
  sx=cos((angle-190)*arcFactor);
  sy=sin((angle-190)*arcFactor);
  uint16_t x1=x0+(sx*MarkerLeg);
  uint16_t y1=y0+(sy*MarkerLeg);
  sx=cos((angle-250)*arcFactor);
  sy=sin((angle-250)*arcFactor);
  uint16_t x2=x0+(sx*MarkerLeg);
  uint16_t y2=y0+(sy*MarkerLeg);
  tft.fillTriangle(x0,y0,x1,y1,x2,y2,MarkerColor);
}

/**
 * @brief Draws the scale details of the analog meter.  This is called
 * in the plotneedle and analogMeter procedures to provide smooth
 * updates to the meter scale
 * 
 */
void analogScale()
{
  // Meter outline
  uint16_t arcLen = 100;  //thickness of tick marks
  int T1=35; //Initial tick mark scale length

  uint32_t MeterXC = MeterWidth/2 + MeterX;
  uint32_t MeterYC = 2*MeterHeight/3 + MeterY-20;

  tft.setTextColor(MeterFG);  // Text colour

  // Draw ticks every 13 degrees from -130 to +130 degrees (260 deg. FSD swing)
  for (int i = -130; i < 131; i += 13) {
    // Long scale tick length
    int tl = T1;

    // Coodinates of tick to draw
    float sx = cos((i - 90) * arcFactor);
    float sy = sin((i - 90) * arcFactor);
    uint16_t x0 = sx * (arcLen + tl) + MeterXC;
    uint16_t y0 = sy * (arcLen + tl) + MeterYC;
    uint16_t x1 = sx * arcLen + MeterXC;
    uint16_t y1 = sy * arcLen + MeterYC;

    // Coordinates of next tick for zone fill
    float sx2 = cos((i + 13 - 90) *arcFactor);
    float sy2 = sin((i + 13 - 90) *arcFactor);
    int x2 = sx2 * (arcLen + tl) + MeterXC;
    int y2 = sy2 * (arcLen + tl) + MeterYC;
    int x3 = sx2 * arcLen + MeterXC;
    int y3 = sy2 * arcLen + MeterYC;
   
    // Green zone limits
    if (i >= -78 && i < 91) {
      tft.fillTriangle(x0, y0, x1, y1, x2, y2, TFT_GREEN);
      tft.fillTriangle(x1, y1, x2, y2, x3, y3, TFT_GREEN);
    }
    // Red zone Low limits
    if (i >= -130 && i < -78) {
      tft.fillTriangle(x0, y0, x1, y1, x2, y2, TFT_RED);
      tft.fillTriangle(x1, y1, x2, y2, x3, y3, TFT_RED);
    }

    // Yellow zone HIgh limits
    if (i >= 91 && i < 130) {
      tft.fillTriangle(x0, y0, x1, y1, x2, y2, TFT_YELLOW);
      tft.fillTriangle(x1, y1, x2, y2, x3, y3, TFT_YELLOW);
    }
 
    // Short scale tick length
    if (i % 65 != 0) tl = 15;

    // Recalculate coords incase tick length changed
    x0 = sx * (arcLen + tl) + MeterXC;
    y0 = sy * (arcLen + tl) + MeterYC;
    x1 = sx * arcLen + MeterXC;
    y1 = sy * arcLen + MeterYC;

    // Draw tick
    tft.drawLine(x0, y0, x1, y1, MeterBG);

    // Now draw the inside arc of the scale
    sx = cos((i + 13 - 90) * arcFactor);
    sy = sin((i + 13 - 90) * arcFactor);
    x0 = sx * arcLen + MeterXC;
    y0 = sy * arcLen + MeterYC;
    // Draw scale arc, don't draw the last part
    if (i < 130) tft.drawLine(x0, y0, x1, y1, MeterFG);
    // Now draw the inside arc of the scale
    sx = cos((i  - 90) * arcFactor);
    sy = sin((i  - 90) * arcFactor);
    x0 = sx * (arcLen+T1) + MeterXC;
    y0 = sy * (arcLen+T1) + MeterYC;
    if (i < 130) tft.drawLine(x0, y0, x2, y2, MeterFG);

  }
  //Draw refill marker
  DrawRefillMarker(RefillData.RefillLevel,TFT_GREENYELLOW);
}

/**
 * @brief Update needle position.  This function is blocking while needle moves, 
 * time depends on ms_delay 10ms minimises needle flicker if text is drawn within 
 * needle sweep area. Smaller values OK if text not in sweep area, zero for instant 
 * movement but does not look realistic... (note: 100 increments for full scale deflection)
 * 
 * @param value - integer value of meter value
 * @param ms_delay 
 */
void plotNeedle(int value, byte ms_delay)
{
  int minAng=-130;
  int maxAng=130;
  uint8_t needleLen=130;

  uint32_t MeterXC = MeterWidth/2 + MeterX;
  uint32_t MeterYC = 2*MeterHeight/3 + MeterY-20;

  tft.setTextColor(MeterFG, MeterBG);

  if (value < minAng-5) value = 0; // Limit value to emulate needle end stops
  if (value > maxAng) value = 100;

  // Move the needle util new value reached
  while (!(value == old_analog)) {
    if (old_analog < value) old_analog++;
    else old_analog--;

    if (ms_delay == 0) old_analog = value; // Update immediately if delay is 0

    float sdeg = map(old_analog, 0, 100, -220, 40); // Map value to angle
    // Calcualte tip of needle coords
    float sx = cos(sdeg * arcFactor);
    float sy = sin(sdeg * arcFactor);

    // Erase old needle image
    tft.drawLine(MeterXC   , MeterYC , osx - 1, osy, MeterBG);
    tft.drawLine(MeterXC , MeterYC , osx, osy, MeterBG);
    tft.drawLine(MeterXC  , MeterYC , osx + 1, osy, MeterBG);

    analogScale();

    // Store new needle end coords for next erase
    osx = sx * needleLen + MeterXC;
    osy = sy * needleLen + MeterYC;

    // Draw the needle in the new postion, magenta makes needle a bit bolder
    // draws 3 lines to thicken needle
    tft.drawLine(MeterXC  , MeterYC , osx - 1, osy, TFT_RED);
    tft.drawLine(MeterXC , MeterYC , osx, osy, TFT_MAGENTA);
    tft.drawLine(MeterXC , MeterYC , osx + 1, osy, TFT_RED);

    // Slow needle down slightly as it approaches new postion
    if (abs(old_analog - value) < 10) ms_delay += ms_delay / 5;

    // Wait before next update
    delay(ms_delay);
  }
  tft.fillCircle(MeterXC,MeterYC+20,65,MeterBG);
  tft.drawCentreString(String(LevelData.Level), MeterXC, MeterYC-20, 8); 
}

/**
 * @brief Draw the analogue meter on the screen
 * 
 */
void analogMeter()
{
  // Meter outline
  uint32_t MeterBorder=10;
  uint16_t arcLen = 100;  //thickness of tick marks

  uint32_t MeterXC = MeterWidth/2 + MeterX;
  uint32_t MeterYC = 2*MeterHeight/3 + MeterY-20;
  float CalcVolts;
  String RefillDaysto20String;
  String BatVolts;

  
  if(FirstDraw)
  {
    CalcVolts=BatConv*float(LevelData.BattCount);
    BatVolts=String(CalcVolts) + "V";
    tft.fillRect(MeterX, MeterY, MeterWidth, MeterHeight, TFT_SILVER);
    tft.fillRect(MeterX+MeterBorder, MeterY+MeterBorder, MeterX+MeterWidth-2*MeterBorder, MeterY + MeterHeight-2*MeterBorder, MeterBG);
   
    tft.setTextColor(MeterFG);  // Text colour

    tft.drawString("Last Fill:",MeterX+MeterBorder+5,MeterY+MeterBorder+5,4);
    tft.drawString(RefillTimeString,MeterX+MeterBorder+5,MeterY+MeterBorder+29,4);
    tft.drawString(RefillVolString,MeterX+MeterBorder+5,MeterY+MeterBorder+51,4);
    tft.drawString("Time to 20%:",MeterX+MeterWidth-2*MeterBorder-140,MeterY+MeterBorder+5,4);
    if(Daysto20 > 100.){RefillDaysto20String = ">100 days";} else {RefillDaysto20String = String(Daysto20) + " days";}
    tft.drawString(RefillDaysto20String,MeterX+MeterWidth-2*MeterBorder-130,MeterY+MeterBorder+29,4);
        
    String RefillTimeString;
    String RefillVolString;
    RefillTimeString = String(RefillData.RefillMon)+"/"+String(RefillData.RefillDay)+"/"+String(RefillData.RefillYear);
    RefillVolString=String(RefillData.FillVol)+" gal";
    tft.setTextColor(MeterFG);  // Text color
    tft.drawString(RefillTimeString,MeterX+MeterBorder+5,MeterY+MeterBorder+29,4);
    tft.drawString(RefillVolString,MeterX+MeterBorder+5,MeterY+MeterBorder+51,4);

    analogScale();

    tft.drawString("Batt:",MeterX+MeterBorder+5,MeterY+MeterHeight-MeterBorder-45,4); 
    tft.drawString(BatVolts,MeterX+MeterBorder+5,MeterY+MeterHeight-MeterBorder-20,4); 

    // Draw ticks every 5 degrees from -50 to +50 degrees (100 deg. FSD swing)
    for (int i = -130; i < 131; i += 13) {
      // Long scale tick length
      int tl = 35;

      // Coodinates of tick to draw
      float sx = cos((i - 90) * arcFactor);
      float sy = sin((i - 90) * arcFactor);
      uint16_t x0 = sx * (arcLen + tl) + MeterXC;
      uint16_t y0 = sy * (arcLen + tl) + MeterYC;

  
      // Recalculate coords incase tick lenght changed
      x0 = sx * (100 + tl) + MeterXC;
      y0 = sy * (100 + tl) + MeterYC;


      // Check if labels should be drawn, with position tweaks
      if (i % 65 == 0) {
        // Calculate label positions
        x0 = sx * (100 + tl + 10) + MeterXC;
        y0 = sy * (100 + tl + 10) + MeterYC;
        switch (i / 65) {
          case -2: tft.drawCentreString("0", x0 - 25, y0 - 10, 4); break;
          case -1: tft.drawCentreString("25", x0 - 25, y0 - 15, 4); break;
          case 0: tft.drawCentreString("50", x0, y0 - 20, 4); break;
          case 1: tft.drawCentreString("75", x0 + 25, y0 - 15, 4); break;
          case 2: tft.drawCentreString("100", x0 + 35, y0 - 10, 4); break;
        }
      }

    }
    plotNeedle(0,0);
    if(LevelData.Level > 0){plotNeedle(LevelData.Level,10);}
  } else //FirstDraw = false, so we are updating, only change updated info
  {
    if(RefillData.RefillDay != OldRefillData.RefillDay && RefillData.RefillMon != OldRefillData.RefillMon && RefillData.RefillYear != OldRefillData.RefillYear)
    {//update Refill info:
      String OldRefillTimeString;
      String OldRefillVolString;
      OldRefillTimeString = String(OldRefillData.RefillMon)+"/"+String(OldRefillData.RefillDay)+"/"+String(OldRefillData.RefillYear);
      OldRefillVolString=String(OldRefillData.FillVol)+" gal";
      //black out existing text:
      tft.setTextColor(MeterBG);  // Text color
      tft.drawString(OldRefillTimeString,MeterX+MeterBorder+5,MeterY+MeterBorder+29,4);
      tft.drawString(OldRefillVolString,MeterX+MeterBorder+5,MeterY+MeterBorder+51,4);
      //write new text:
      tft.setTextColor(MeterFG);  // Text color
      tft.drawString("Last Fill:",MeterX+MeterBorder+5,MeterY+MeterBorder+5,4);
      tft.drawString(RefillTimeString,MeterX+MeterBorder+5,MeterY+MeterBorder+29,4);
      tft.drawString(RefillVolString,MeterX+MeterBorder+5,MeterY+MeterBorder+51,4);
      //update Refill marker
      DrawRefillMarker(OldRefillData.RefillLevel,MeterBG);
      DrawRefillMarker(RefillData.RefillLevel,TFT_GREENYELLOW);
    }
    float diff=Daysto20-OldDaysto20;
    if(abs(diff) > 0.01)
    {//update Days to 20% data:
      String OldRefillDaysto20String;
      if(OldDaysto20 > 100){OldRefillDaysto20String = ">100 days";} else {OldRefillDaysto20String = String(OldDaysto20) + " days";}
      //black out existing text:
      tft.setTextColor(MeterBG);  // Text color
      tft.drawString(OldRefillDaysto20String,MeterX+MeterWidth-2*MeterBorder-130,MeterY+MeterBorder+29,4);
      //write new text:
      tft.setTextColor(MeterFG);  // Text color
      if(Daysto20 > 100){RefillDaysto20String = ">100 days";} else {RefillDaysto20String = String(Daysto20) + " days";}
      tft.drawString(RefillDaysto20String,MeterX+MeterWidth-2*MeterBorder-130,MeterY+MeterBorder+29,4);
    }
    if(LevelData.BattCount != OldLevelData.BattCount)
    {
      CalcVolts=BatConv*float(OldLevelData.BattCount);
      BatVolts=String(CalcVolts) + "V";
      //black out existing text:
      tft.setTextColor(MeterBG);  // Text color
      tft.drawString(BatVolts,MeterX+MeterBorder+5,MeterY+MeterHeight-MeterBorder-20,4); 
      //write new text:
      tft.setTextColor(MeterFG);  // Text color
      CalcVolts=BatConv*float(LevelData.BattCount);
      BatVolts=String(CalcVolts) + "V";
      tft.drawString(BatVolts,MeterX+MeterBorder+5,MeterY+MeterHeight-MeterBorder-20,4); 
    }
    if(LevelData.Level != OldLevelData.Level)
    {//update level indicator
      if(LevelData.Level > 0 ){plotNeedle(LevelData.Level,10);}
    }
  }
    OldLevelData.BattCount=LevelData.BattCount;
    OldLevelData.Level=LevelData.Level;
    OldRefillData.FillVol=RefillData.FillVol;
    OldRefillData.RefillDay=RefillData.RefillDay;
    OldRefillData.RefillLevel=RefillData.RefillLevel;
    OldRefillData.RefillMon=RefillData.RefillMon;
    OldRefillData.RefillYear=RefillData.RefillYear;
    OldDaysto20=Daysto20;


  //tft.drawRect(MeterX+MeterBorder/2, MeterY+MeterBorder/2, MeterX+MeterWidth-MeterBorder, MeterY+MeterHeight-MeterBorder, MeterFG); // Draw bezel line

  //plotNeedle(0, 0); // Put meter needle at 0
}

/**
 * @brief Draws the Level vs Day chart axes
 * 
 */
void plotChart()
{
  uint16_t tickLen=30;
  uint16_t tickDiv;
  uint16_t tickY;
  uint16_t tickX;
  uint16_t xOff;

  tft.fillScreen(TFT_WHITE);
  //Draw Axes
  tft.drawLine(grXMin,grYMax,grXMax,grYMax,MeterBG);//Horiz axis
  tft.drawLine(grXMin,grYMin,grXMin,grYMax,MeterBG);//Vert axis
  //Vert Ticks
  tickDiv=(grYMax-grYMin)/15;
  xOff=tickLen+13;
  for (int i=0; i <= 15; i++)
  {
    tickY = grYMin + i * tickDiv;
    tft.drawLine(grXMin-tickLen/2,tickY,grXMin+tickLen/2,tickY,MeterBG);
    if (i % 2 ==0)
    {
      tft.setTextFont(4); tft.setTextColor(MeterBG); tft.setCursor(grXMin-xOff,tickY+9);
      tft.print(90-i*5);      
    }

  }

  //Horiz Ticks
  switch (PlotType)
  {
  case Plot5Day:
    tickDiv=(grXMax-grXMin)/5;
    for (int i=0; i <= 5; i++)
    {
      tickX = grXMin + i * tickDiv;
      tft.drawLine(tickX,grYMax-tickLen/2,tickX,grYMax+tickLen/2,MeterBG);
      tft.setTextFont(4); tft.setTextColor(MeterBG); tft.setCursor(tickX-8,grYMax+tickLen-10);
      tft.print(0 + i );      
    }
    break;
  
    case Plot100Day:
    tickDiv=(grXMax-grXMin)/10;
    for (int i=1; i <= 10; i++)
    {
      if(i < 10){xOff = 12;} else {xOff = 20;}
      tickX = grXMin + i * tickDiv;
      tft.drawLine(tickX,grYMax-tickLen/2,tickX,grYMax+tickLen/2,MeterBG);
      tft.setTextFont(4); tft.setTextColor(MeterBG); tft.setCursor(tickX-xOff,grYMax+tickLen-10);
      tft.print( 10*i );      
    }
    break;
  }
  tft.setCursor((grXMax-grXMin)/2 + grXMin-100,grYMin-10);
  tft.print("Level vs #Days");

}

/**
 * @brief plots the Level data on a daily basis for both the QHrArray or DayArray
 * 
 */
void plotData()
{
  uint16_t X1pos = 0, X2pos = 0;
  uint16_t Y1pos = 0, Y2pos = 0;

  const uint8_t daysToPlot = (PlotType == Plot5Day) ? 5 : 100;
  const uint8_t slotsPerDay = (PlotType == Plot5Day) ? 4 : 1;
  const uint16_t totalPoints = daysToPlot * slotsPerDay;

  uint16_t plotValues[100]; // Max needed: 100 points for 100-day chart

  uint16_t dayIndex;
  uint16_t plotIndex = 0;

  // Extract data from YearlyData
  for (uint8_t i = 0; i < daysToPlot; i++) {
      if (DayofYear > i) {
          dayIndex = DayofYear - 1 - i;
      } else {
          time_t epochTime = timeClient.getEpochTime();
          struct tm *ptm = localtime((time_t *)&epochTime);
          int year = ptm->tm_year + 1900;
          bool isLeapYear = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
          dayIndex = (isLeapYear ? 366 : 365) - (i - DayofYear + 1);
      }

      if (PlotType == Plot5Day) {
          for (uint8_t slot = 0; slot < 4; slot++) {
              plotValues[plotIndex++] = YearlyData[dayIndex][slot];
          }
      } else {
          plotValues[plotIndex++] = YearlyData[dayIndex][0];
      }
  }

  // Plot lines from right to left
  for (uint16_t i = 0; i < totalPoints - 1; i++) {
      uint16_t val1 = plotValues[i];
      uint16_t val2 = plotValues[i + 1];

      if (val1 == 0 || val2 == 0) continue; // Skip zero data

      // Map X positions: latest data is far right
      X1pos = map(i, 0, totalPoints - 1, grXMax, grXMin);
      X2pos = map(i + 1, 0, totalPoints - 1, grXMax, grXMin);

      // Map Y positions: level percent from 20 to 95
      Y1pos = map(val1, 20, 95, grYMax, grYMin);
      Y2pos = map(val2, 20, 95, grYMax, grYMin);

      tft.drawLine(X1pos, Y1pos, X2pos, Y2pos, TFT_RED);
  }
}

/**
 * @brief updates the currently selected chart
 * 
 */
void updatePlot()
{
  switch (PlotType)
  {
    case PlotGauge:
      Daysto20=TrendAnalysis();
      Serial.println(Daysto20);
      analogMeter();
      FirstDraw=false;
      break;
    case Plot5Day:
      plotChart();
      plotData();
      FirstDraw=false;
      break;
    case Plot100Day:
      plotChart();
      plotData();
      FirstDraw=false;
      break;
  }
}
