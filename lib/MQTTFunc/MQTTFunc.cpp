#include <Arduino.h>
#include "MQTTFunc.h"
#include "Definitions.h"
#include <ArduinoJson.h>
#include <PubSubClient.h>  //MQTT publish library
#include <WebServer.h>




/**
 * @brief Publish configuration information to Home Assistant MQTT for Propane Level
 * 
 */
void publishLevelConfig() 
{
  JsonDocument root;
  root["name"] = LEVEL_NAME;
  root["stat_t"] = TOPIC_STATE;
  root["unit_of_meas"] ="%";
  root["val_tpl"] = "{{value_json.level}}";
  root["pl_avail"] = "online";
  root["pl_not_avail"] = "offline";
  root["uniq_id"] = "propane_level";
  serializeJsonPretty(root, Serial); //Prints it out Prettily!
  Serial.println();
  char message[1024];  
  serializeJson(root, message);
  Serial.println(message); //Prints it out on one line.
  client.publish(TOPIC_LEVEL_CONF, message, true);
}

/**
 * @brief Publish configuration information to Home Assistant MQTT for Batter Level
 * 
 */
void publishBatteryConfig() 
{
  JsonDocument root;
  root["name"] = BATTERY_NAME;
  root["stat_t"] = TOPIC_STATE;
  root["unit_of_meas"] = "V";
  root["val_tpl"] = "{{value_json.battery}}";
  root["pl_avail"] = "online";
  root["pl_not_avail"] = "offline";
  //root["uniq_id"] = "salt_percent";
  root["uniq_id"] = "propane_battery";
  serializeJsonPretty(root, Serial); //Prints it out Prettily!
  Serial.println();
  char message[1024];  
  serializeJson(root, message);
  Serial.println(message); //Prints it out on one line.
  client.publish(TOPIC_BATTERY_CONF, message, true);

}

/**
 * @brief Publishes Level and Percent information to MQTT topic
 * 
 * @param LevelStrIN 
 * @param BatStrIN 
 */
void publishData(char LevelStrIN[4], char BatStrIN[6]) 
{
  JsonDocument root;
  root["level"] = LevelStrIN;
  root["battery"] =  BatStrIN;
  serializeJsonPretty(root, Serial); //Prints it out Prettily!
  Serial.println("");
  char data[1024]; 
  serializeJson(root, data);
  Serial.println(data);
  client.publish(TOPIC_STATE, data, true);
  Serial.print("Data sent = ");Serial.println(data);
}

/**
 * @brief loop to reconnect to MQTT broker
 * 
 */
 bool reconnect() {

  if (client.connect(mqtt_clientId, MQTTData.MQTTuser, MQTTData.MQTTpass)) {  //use this overload of client.connect if MQTT user name and password is required
        MQTTExists=true;
        LastMQTTConnect=millis();
  //if (client.connect(mqtt_client)) {
    // Once connected, print an announcement...
      Serial.println("connected");
      delay(1000);
      publishLevelConfig();
      delay(1000);
      publishBatteryConfig();
      delay(500);
  } else {
    Serial.println("Not connected");
  }
  return client.connected();
}
