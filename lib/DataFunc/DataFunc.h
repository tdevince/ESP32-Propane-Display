#ifndef DATAFUNC_H
#define DATAFUNC_H
#include <Arduino.h>
#include <WebServer.h>
#include <FS.h>
#include <LittleFS.h>

extern WebServer myServer;

void SetLastRefill();
float TrendAnalysis();
void updateLevelData();
void handleGetData();
void handleLevelRequest();
void ReadLevelData();
// Convert raw ADC count to volts using BattConv
float ConvertBattCountToVolts(uint32_t adcCount);
void handleGetBattData();


#endif // DATAFUNC_H