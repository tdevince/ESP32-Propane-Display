#ifndef TIMEFUNC_H
#define TIMEFUNC_H
#include <Arduino.h>
#include <NTPClient.h>
#include <WiFiUdp.h>

extern WiFiUDP ntpUDP;                     //Setup ntp WiFi connection

extern NTPClient timeClient;       //Initialize timeClient

bool DST();
void UpdateTime();
String formatDate(uint16_t day, uint16_t month, uint16_t year); 

#endif // TIMEFUNC_H