#include "main.h"
// #include "main.c"
#include "MQTT.h"

// bool sendCommand(const char *command, int maxRetries);


bool sendMessage(const char *command, const char *message, int maxRetries)
{
  int attempt = 0;
  char response[100] = {0}; // Buffer for response
  bool receivedOk = false;
  // Transmit command with CR+LF
  HAL_UART_Transmit(&huart2, (uint8_t *)"Sending command: ", 17, HAL_MAX_DELAY); // Debug log
  HAL_UART_Transmit(&huart2, (uint8_t *)command, strlen(command), HAL_MAX_DELAY);
  HAL_UART_Transmit(&huart2, (uint8_t *)"\r\n", 2, HAL_MAX_DELAY); // Newline for debug clarity

  HAL_UART_Transmit(&huart1, (uint8_t *)command, strlen(command), HAL_MAX_DELAY); // Send to target UART
  HAL_UART_Transmit(&huart1, (uint8_t *)"\r", 1, HAL_MAX_DELAY);

  HAL_Delay(5000);

  HAL_UART_Transmit(&huart1, (uint8_t *)message, strlen(message), HAL_MAX_DELAY); // Send to target UART
  HAL_UART_Transmit(&huart1, (uint8_t *)"\r", 1, HAL_MAX_DELAY);

  uint32_t startTime = HAL_GetTick();
  int index = 0;
  uint8_t rxByte = {0};
  // Receive response until timeout or "OK" is detected
  while ((HAL_GetTick() - startTime) < 3000)
  { // 3 seconds timeout

    if (HAL_UART_Receive(&huart1, &rxByte, 1, 10) == HAL_OK)
    { // 10 ms timeout foAT+CMQTTCONNECT?r each byte
      if (index < sizeof(response) - 1)
      { // Avoid overflow
        response[index++] = rxByte;
      }
      // Early exit if "OK" is detected
      if (strstr(response, "OK"))
      {
        receivedOk = true;
        break;
      }
    }
  }
  response[index] = '\0'; // Null-terminate the response

  if (receivedOk)
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)"OK received.\r\n", 14, HAL_MAX_DELAY);
  }
  else
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)"No OK received. Retrying...\r\n", 29, HAL_MAX_DELAY);
    attempt++;
    HAL_Delay(500); // Delay before retry
  }

  if (receivedOk)
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)"Command succeeded.\r\n", 20, HAL_MAX_DELAY);
  }
  else
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)"Max retries reached. No OK received.\r\n", 39, HAL_MAX_DELAY);
  }
  return receivedOk; // Send CR
}



bool MQTT_Init(void)
{
  char cmdBuffer[256] = {0};
  char debugMsg[] = "Initializing MQTT...\r\n";
  HAL_UART_Transmit(&huart2, (uint8_t *)debugMsg, strlen(debugMsg), HAL_MAX_DELAY);

  // Start MQTT service

  if (!sendCommand("AT+CMQTTSTART\r\n", 1))
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)"MQTT start failed\r\n", 18, HAL_MAX_DELAY);
    return false;
  }
  else
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)"MQTT service started\r\n", 23, HAL_MAX_DELAY);
  }
  HAL_Delay(1000);

  // Create MQTT client instance
  snprintf(cmdBuffer, sizeof(cmdBuffer), "AT+CMQTTACCQ=0,\"%s\",0\r\n", MQTT_CLIENT_ID);
  if (!sendCommand(cmdBuffer, 5))
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)"MQTT client creation failed\r\n", 28, HAL_MAX_DELAY);
    return false;
  }
  else
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)"MQTT client created\r\n", 22, HAL_MAX_DELAY);
  }

  // Configure connection parameters with username and password
  // snprintf(cmdBuffer, sizeof(cmdBuffer), "AT+CMQTTCONNECT=0,\"tcp://%s:%s\",60,1,\"%s\",\"%s\"\r\n", MQTT_BROKER, MQTT_PORT, MQTT_USERNAME, MQTT_PASSWORD);

  snprintf(cmdBuffer, sizeof(cmdBuffer), "AT+CMQTTCONNECT=0,\"tcp://%s:%s\",60,1\r\n", MQTT_BROKER, MQTT_PORT);

  if (!sendCommand(cmdBuffer, 5))
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)"MQTT connection failed\r\n", 23, HAL_MAX_DELAY);
    return false;
  }
  else
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)"MQTT connection success\r\n", 24, HAL_MAX_DELAY);
  }

  HAL_Delay(2000); // Wait for connection to establish

  return true;
}

bool MQTT_Subscribe(const char *topic)
{
  char cmdBuffer[128];
  char message[128];
  snprintf(cmdBuffer, sizeof(cmdBuffer), "AT+CMQTTSUBTOPIC=0,%d,%d\r\n", strlen(topic), MQTT_QOS);
  // sendCommand(cmdBuffer, 5);
  // HAL_UART_Transmit(&huart2, (uint8_t *)cmdBuffer, sizeof(cmdBuffer), HAL_MAX_DELAY); // Debug log
  snprintf(message, sizeof(message), "%s\r\n", topic);
  sendMessage(cmdBuffer, message, 5);

  snprintf(cmdBuffer, sizeof(cmdBuffer), "AT+CMQTTSUB=0,%d\r\n", MQTT_QOS);

  if (!sendCommand(cmdBuffer, 5))
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)"MQTT subscribe failed\r\n", 22, HAL_MAX_DELAY);
    return false;
  }
  else
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)"MQTT subscribed to topic\r\n", 28, HAL_MAX_DELAY);
  }

  return true;
}

bool MQTT_Publish(const char *topic, const char *message)
{
  char cmdBuffer[128];
  char message_1[280];
  // Set topic
  snprintf(cmdBuffer, sizeof(cmdBuffer), "AT+CMQTTTOPIC=0,%d\r\n", strlen(topic)); // Set the topic for publish message
  // sendCommand(cmdBuffer, 5);
  // HAL_UART_Transmit(&huart2, (uint8_t *)cmdBuffer, sizeof(cmdBuffer), HAL_MAX_DELAY); // Debug log
  snprintf(message_1, sizeof(message_1), "%s\r\n", topic);
  sendMessage(cmdBuffer, message_1, 5);

  // Setting Payload
  snprintf(cmdBuffer, sizeof(cmdBuffer), "AT+CMQTTPAYLOAD=0,%d\r\n", strlen(message)); //
  // sendCommand(cmdBuffer, 5);
  // HAL_UART_Transmit(&huart2, (uint8_t *)cmdBuffer, sizeof(cmdBuffer), HAL_MAX_DELAY); // Debug log                                                         // sending the payload
  snprintf(message_1, sizeof(message_1), "%s\r\n", message);
  sendMessage(cmdBuffer, message_1, 5);

  snprintf(cmdBuffer, sizeof(cmdBuffer), "AT+CMQTTPUB=0,1,60\r\n"); // Publishing the message

  if (!sendCommand(cmdBuffer, 1))
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)"MQTT publish command failed\r\n", 28, HAL_MAX_DELAY);
    return false;
  }
  else
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)"MQTT message published\r\n", 28, HAL_MAX_DELAY);
  }

  return true;
}

bool isMQTTconnected(void)
{
  char RX_buff[256];
  // uint32_t startTime;
  uint32_t startTime = HAL_GetTick();
  int index = 0;
  uint8_t rxByte = {0};
  // Send AT command to check connection status
  HAL_UART_Transmit(&huart1, (uint8_t *)"AT+CMQTTCONNECT?\r\n", strlen("AT+CMQTTCONNECT?\r\n"), HAL_MAX_DELAY);

  startTime = HAL_GetTick();
  while ((HAL_GetTick() - startTime) < 1000) // 1 second timeout
  {

    if (HAL_UART_Receive(&huart1, &rxByte, 1, 10) == HAL_OK)
    { // 10 ms timeout foAT+CMQTTCONNECT?r each byte
      if (index < sizeof(RX_buff) - 1)
      { // Avoid overflow
        RX_buff[index++] = rxByte;
      }
    }
  }
  // Early exit if "OK" is detected
  if (strstr(RX_buff, "+CMQTTCONNECT: 1"))
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)"MQTT is connected to the server.\r\n", 35, HAL_MAX_DELAY);
    return true;
  }
  // Check for disconnection or error
  if (strstr(RX_buff, "+CMQTTCONNECT: 0"))
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)"MQTT is disconnected.\r\n", 25, HAL_MAX_DELAY);
    HAL_UART_Transmit(&huart2, (uint8_t *)"Reconnecting MQTT...\r\n", 24, HAL_MAX_DELAY);
    MQTT_Init();
    return false;
  }

  // Timeout occurred
  HAL_UART_Transmit(&huart2, (uint8_t *)"MQTT connection check timeout.\r\n", 31, HAL_MAX_DELAY);
  return false;
}

bool MQTTreceive(void)
{
  uint8_t rx_byte = {0};
  if (HAL_UART_Receive(&huart1, &rx_byte, 1, 100) == HAL_OK)
  {
    uint32_t startTime = HAL_GetTick();
    int index = 0;
    uint8_t rxByte = {0};
    // int attempt = 0;
    char response[300] = {0}; // Buffer for response

    while ((HAL_GetTick() - startTime) < 3000)
    { // 3 seconds timeout

      if (HAL_UART_Receive(&huart1, &rxByte, 1, 10) == HAL_OK)
      { // 10 ms timeout foAT+CMQTTCONNECT?r each byte
        if (index < sizeof(response) - 1)
        { // Avoid overflow
          response[index++] = rxByte;
        }
      }
    }

    // HAL_UART_Transmit(&huart2, (uint8_t *)response, strlen(response), HAL_MAX_DELAY);

    // Process MQTT messages more reliably
    if (strstr(response, "+CMQTTRXSTART:"))
    {
      // char buffer[128] = {0};
      char topic[50] = {0};
      char payload[100] = {0};
      int clientIndex, topicLen, payloadLen;

      if (sscanf(response, "+CMQTTRXSTART: %d,%d,%d", &clientIndex, &topicLen, &payloadLen) == 3)
      {
        // sprintf(buffer, "Client Index: %d\n", clientIndex);
        // HAL_UART_Transmit(&huart2, (uint8_t *)buffer, strlen(buffer), HAL_MAX_DELAY);
        // sprintf(buffer, "Topic Length: %d\n", topicLen);
        // HAL_UART_Transmit(&huart2, (uint8_t *)buffer, strlen(buffer), HAL_MAX_DELAY);
        // sprintf(buffer, "Payload Length: %d\n", payloadLen);
        // HAL_UART_Transmit(&huart2, (uint8_t *)buffer, strlen(buffer), HAL_MAX_DELAY);
      }

      char *topicStart = strstr(response, "+CMQTTRXTOPIC:");
      if (topicStart)
      {
        sscanf(topicStart, "+CMQTTRXTOPIC: %d,%d", &clientIndex, &topicLen);
        char *topicContent = strchr(topicStart, '\n') + 1; // Get topic content
        strncpy(topic, topicContent, topicLen);
        topic[topicLen] = '\0'; // Null-terminate the topic string
        // sprintf(buffer, "Topic: %s\n", topic);
        // HAL_UART_Transmit(&huart2, (uint8_t *)buffer, strlen(buffer), HAL_MAX_DELAY);
      }

      char *payloadStart = strstr(response, "+CMQTTRXPAYLOAD:");
      if (payloadStart)
      {
        sscanf(payloadStart, "+CMQTTRXPAYLOAD: %d,%d", &clientIndex, &payloadLen);
        char *payloadContent = strchr(payloadStart, '\n') + 1; // Get payload content
        strncpy(payload, payloadContent, payloadLen);
        payload[payloadLen] = '\0'; // Null-terminate the payload string
        // sprintf(buffer, "Payload: %s\n", payload);
        // HAL_UART_Transmit(&huart2, (uint8_t *)buffer, strlen(buffer), HAL_MAX_DELAY);
      }

      if (strstr(response, "+CMQTTRXEND: 0"))
      {
        // sprintf(buffer, "MQTT Message End Received\n");
        // HAL_UART_Transmit(&huart2, (uint8_t *)buffer, strlen(buffer), HAL_MAX_DELAY);
      }
      MQTTcallback(topic, payload, payloadLen);
      return true;
    }
  }
  return false;
}