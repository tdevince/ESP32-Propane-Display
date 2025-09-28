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
void updateDayData();
void handleGetData();
void handleLevelRequest();
void ReadLevelData();

#endif // DATAFUNC_H