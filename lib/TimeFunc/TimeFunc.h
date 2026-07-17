#ifndef TIMEFUNC_H
#define TIMEFUNC_H

#include <Arduino.h>
#include <NTPClient.h>
#include <WiFiUdp.h>

extern WiFiUDP ntpUDP;
extern NTPClient timeClient;

bool DST();
void UpdateTime();
String formatDate(uint16_t day, uint16_t month, uint16_t year);

// NEW
void GetDateString(char* outDate8);
void GetTimeString(char* outTime6);

bool IsHalfHourSampleTime();
bool ShouldSampleNow();
void ArmNextSample();

#endif // TIMEFUNC_H
