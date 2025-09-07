#ifndef DATAFUNC_H
#define DATAFUNC_H
#include <Arduino.h>
#include <WebServer.h>

extern WebServer myServer;

void SetLastRefill();
void TrendLineDay(uint16_t numDays);
void TrendLineQHr(uint16_t numhrs);
float TrendAnalysis();
void updateLevelData();
void updateDayData();
void handleGetData();
void handleLevelRequest();

#endif // DATAFUNC_H