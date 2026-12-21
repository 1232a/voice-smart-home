/*
 * esp.h
 *
 *  Created on: Dec 18, 2026
 *      Author: 君兮
 */

#ifndef MQTT_ESP_H_
#define MQTT_ESP_H_

#include "main.h"
#include <stdint.h>
#include "bafa_config.h" // 巴法云/WiFi 配置集中管理

#define ESP_UART_HANDLE &huart3     // ESP串口句柄
#define ESP_RX_BUF_SIZE 1024		// ESP接收缓冲区大小

extern uint8_t ESP_buffer[ESP_RX_BUF_SIZE]; // ESP接收缓冲
extern volatile int32_t ESP_rx_len;			// ESP接收长度（中断中修改，必须 volatile）

void ESP_UART_Callback(uint16_t Size);
void ESP_UART_Receive_Start(void);

HAL_StatusTypeDef ESP_Send_data_len(const uint8_t *data, uint16_t len, uint16_t timeout);
int32_t ESP_Get_Receive_Data(uint8_t *recv_buf, int32_t *recv_len, uint32_t timeout);
int8_t ESP_Send_AT_Cmd(const char *cmd, const char *wait_string, uint32_t timeout);
int8_t ESP_Exit_Transmit_Mode(void);
int8_t ESP_Connect_WiFi(char *ssid, char *password);
int8_t ESP_Connect_Server(char *ip, char *port);
int8_t ESP_SyncNetworkTime(void);
int8_t ESP_Init(void);

#endif /* MQTT_ESP_H_ */
