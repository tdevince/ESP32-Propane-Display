#ifndef MQTTFUNC_H
#define MQTTFUNC_H
#include <Arduino.h>
#include <WebServer.h>
#include <PubSubClient.h>  //MQTT publish library

extern WebServer myServer;  //use server to respond to browser requests on port 80 of WiFi network
extern WiFiClient espClient;    //use client to publish on MQTT broker
extern PubSubClient client;  //MQTT client initialization

void publishLevelConfig();
void publishBatteryConfig();
void publishData(char LevelStrIN[4], char BatStrIN[6]); 
bool reconnect();

#endif // MQTTFUNC_H