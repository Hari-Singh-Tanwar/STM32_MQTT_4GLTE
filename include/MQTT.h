#ifndef __MQTT_H
#define __MQTT_H

#include "main.h"
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

#define MQTT_BROKER "broker.hivemq.com" // Replace with your broker address
#define MQTT_PORT "1883"
#define MQTT_QOS 1 // Quality of service
#define MQTT_CLIENT_ID "STM32_Device"
#define MQTT_USERNAME "your_username" //(OPTIONAL)      // Replace with your credentials(optional )
#define MQTT_PASSWORD "your_password" //(OPTIONAL)      //(*NOTE) if username and password then uncomment the  line no.942 and comment 944
#define MQTT_TOPIC_PUBLISH "STMQTT"   // Replace with the topic
#define MQTT_TOPIC_SUBSCRIBE "Hari"
#define APN "airtelgprs.com" // jionet


UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

// void net_config(void);
// bool sendCommand(const char *command, int maxRetries);
bool sendMessage(const char *command, const char *message, int maxRetries);
bool MQTT_Init(void);
bool MQTT_Subscribe(const char *topic);
bool isMQTTconnected(void);
bool MQTT_Publish(const char *topic, const char *message);
bool MQTTreceive(void);
void MQTTcallback(char *topic, char *payload, int payload_len);

#endif