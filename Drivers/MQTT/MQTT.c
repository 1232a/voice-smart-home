/*
 * MQTT.c
 *
 *  Created on: Dec 18, 2026
 *      Author: 君兮
 */

#include "mqtt.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "esp.h"

uint8_t mqtt_buffer[MQTT_BUFFER_SIZE] = {0};

/**
 * @brief MQTT连接报文
 *
 * @param client_id 客户端ID(用户私钥)
 * @param user_name 用户名
 * @param password 密码
 * @return int32_t 成功返回0，失败返回-1
 */
int32_t mqtt_connect_QoS0(char *client_id, char *user_name, char *password)
{
	if (client_id == NULL)
		return -1;
	uint32_t client_id_len = strlen(client_id);
	uint32_t user_name_len = (user_name == NULL ? 0 : strlen(user_name));
	uint32_t password_len = (password == NULL ? 0 : strlen(password));
	uint8_t encodedByte = 0;  // 临时变量
	uint32_t data_len;		  // 剩余长度(不包括固定头部)
	uint32_t mqtt_tx_len = 0; // 发送数据长度
	int32_t recv_len = MQTT_BUFFER_SIZE;

	// ---------------- 固定报头 ---------------
	mqtt_buffer[mqtt_tx_len++] = (1 << 4); // 控制报文类型

	// 剩余长度(不包括固定头部) = 可变报头 + Payload  每个字段包含两个字节的长度标识
	data_len = 10 + (client_id_len + 2) +
			   (user_name_len ? user_name_len + 2 : user_name_len) +
			   (password_len ? password_len + 2 : password_len);
	do
	{
		encodedByte = data_len % 128;
		data_len = data_len / 128;
		if (data_len > 0) // 如果还有数据，则设置最高位
			encodedByte = encodedByte | (1 << 7);
		mqtt_buffer[mqtt_tx_len++] = encodedByte;
	} while (data_len > 0);

	//  ---------------- 可变报头 ----------------
	// 协议名
	mqtt_buffer[mqtt_tx_len++] = 0;   // Protocol Name Length MSB
	mqtt_buffer[mqtt_tx_len++] = 4;   // Protocol Name Length LSB
	mqtt_buffer[mqtt_tx_len++] = 'M'; // ASCII Code for M
	mqtt_buffer[mqtt_tx_len++] = 'Q'; // ASCII Code for Q
	mqtt_buffer[mqtt_tx_len++] = 'T'; // ASCII Code for T
	mqtt_buffer[mqtt_tx_len++] = 'T'; // ASCII Code for T
	// 协议级别
	mqtt_buffer[mqtt_tx_len++] = 4; // MQTT Protocol version = 4

	// 连接标志
	mqtt_buffer[mqtt_tx_len++] = (!(!user_name_len) << 7) | // user name flag
							  (!(!password_len) << 6) |	 // password flag
							  (0 << 5) |				 // will retain
							  (0x0 << 3) |				 // will QOs
							  (0 << 2) |				 // will flag
							  (1 << 1);					 // clean session

	// 保持连接时间（由 bafa_config.h 配置，默认 60 秒）
	// 用位移拆分高/低字节：BYTE0/BYTE1 宏会对参数取地址，不能传字面量右值
	mqtt_buffer[mqtt_tx_len++] = (uint8_t)((BAFA_MQTT_KEEPALIVE_S >> 8) & 0xFF); // Keep-alive MSB
	mqtt_buffer[mqtt_tx_len++] = (uint8_t)(BAFA_MQTT_KEEPALIVE_S & 0xFF);		 // Keep-alive LSB

	//  ---------------- 有效载荷 ----------------
	mqtt_buffer[mqtt_tx_len++] = BYTE1(client_id_len); // Client ID length MSB
	mqtt_buffer[mqtt_tx_len++] = BYTE0(client_id_len); // Client ID length LSB
	memcpy((void *)&mqtt_buffer[mqtt_tx_len], client_id, client_id_len);
	mqtt_tx_len += client_id_len;

	if (user_name_len > 0) // User Name
	{
		mqtt_buffer[mqtt_tx_len++] = BYTE1(user_name_len); // user_name length MSB
		mqtt_buffer[mqtt_tx_len++] = BYTE0(user_name_len); // user_name length LSB
		memcpy((void *)&mqtt_buffer[mqtt_tx_len], user_name, user_name_len);
		mqtt_tx_len += user_name_len;
	}

	if (password_len > 0) // Password
	{
		mqtt_buffer[mqtt_tx_len++] = BYTE1(password_len); // password length MSB
		mqtt_buffer[mqtt_tx_len++] = BYTE0(password_len); // password length LSB
		memcpy((void *)&mqtt_buffer[mqtt_tx_len], password, password_len);
		mqtt_tx_len += password_len;
	}

	// 发送数据到MQTT服务器（代理）
	ESP_Send_data_len((const uint8_t *)mqtt_buffer, mqtt_tx_len, 1000);

	if (ESP_Get_Receive_Data(mqtt_buffer, &recv_len, 5000) < 0)
		return -1;

	// 连接成功正常会返回20 02 01 00
	if (recv_len >= 4 && (mqtt_buffer[0] == 0x20) && (mqtt_buffer[1] == 0x02))
	{
		if (mqtt_buffer[3] == 0x00)
		{
			printf("连接已被服务器端接受，连接确认成功\r\n");
			return 0;
		}
		else
		{
			printf("返回码:%#x\r\n", mqtt_buffer[3]);
			switch (mqtt_buffer[3])
			{
			case 1:
				printf("连接已拒绝，不支持的协议版本\r\n");
				break;
			case 2:
				printf("连接已拒绝，不合格的客户端标识符\r\n");
				break;
			case 3:
				printf("连接已拒绝，服务端不可用\r\n");
				break;
			case 4:
				printf("连接已拒绝，无效的用户或密码\r\n");
				break;
			case 5:
				printf("连接已拒绝，未授权\r\n");
				break;
			default:
				printf("未知响应\r\n");
				break;
			}
			return -1;
		}
	}
	return -1;
}

/**
 * @brief MQTT订阅报文
 *
 * @param topic 订阅主题
 * @return int32_t 成功返回0，失败返回-1
 */
int32_t mqtt_subscribe_QoS0(char *topic)
{
	if (topic == NULL)
		return -1;

	uint32_t topic_len = strlen(topic);
	uint8_t encodedByte = 0;  // 临时变量
	uint32_t data_len;		  // 剩余长度(不包括固定头部)
	uint32_t mqtt_tx_len = 0; // 发送数据长度
	uint16_t pack_flag = 10;  // 报文标识符
	int32_t recv_len = MQTT_BUFFER_SIZE;

	// ---------------- 固定报头 ----------------
	mqtt_buffer[mqtt_tx_len++] = (1 << 7) | (1 << 1); // 控制报文类型

	// 剩余长度(不包括固定头部) = 可变报头 + Payload
	data_len = 2 + (topic_len + 2) + 1;
	do
	{
		encodedByte = data_len % 128;
		data_len = data_len / 128;
		if (data_len > 0) // 如果还有数据，则设置最高位
			encodedByte = encodedByte | (1 << 7);
		mqtt_buffer[mqtt_tx_len++] = encodedByte;
	} while (data_len > 0);

	//  ---------------- 可变报头 ----------------
	mqtt_buffer[mqtt_tx_len++] = BYTE1(pack_flag); // 报文标识符MSB
	mqtt_buffer[mqtt_tx_len++] = BYTE0(pack_flag); // 报文标识符LSB

	//  ---------------- 有效载荷 ----------------
	mqtt_buffer[mqtt_tx_len++] = BYTE1(topic_len); // topic length MSB
	mqtt_buffer[mqtt_tx_len++] = BYTE0(topic_len); // topic length LSB
	memcpy((void *)&mqtt_buffer[mqtt_tx_len], topic, topic_len);
	mqtt_tx_len += topic_len;
	mqtt_buffer[mqtt_tx_len++] = 0; // 服务质量等级 QoS 0

	// 发送数据到MQTT服务器（代理）
	ESP_Send_data_len((const uint8_t *)mqtt_buffer, mqtt_tx_len, 1000);

	if (ESP_Get_Receive_Data(mqtt_buffer, &recv_len, 5000) < 0)
		return -1;

	// 订阅成功正常会返回90 03 00 0A 00
	if (recv_len >= 5 &&
		(mqtt_buffer[0] == ((1 << 7) | (1 << 4))) &&					// 控制报文类型
		(mqtt_buffer[1] == 0x03) && 								// 剩余长度
		(pack_flag == (mqtt_buffer[2] << 8 | mqtt_buffer[3])))	// 报文标识符
	{
		// 返回码
		if (mqtt_buffer[4] == 0x00)		// 订阅成功
		{
			printf("订阅成功\r\n");
			return 0;
		}
		else
		{
			printf("返回码:%#x\r\n", mqtt_buffer[4]);
			switch (mqtt_buffer[4])
			{
			case 0x80:
				printf("订阅失败\r\n");
				break;
			default:
				printf("未知响应\r\n");
				break;
			}
			return -1;
		}
	}

	return -1; /* 未收到合法 SUBACK，返回失败 */
}

/**
 * @brief MQTT发布报文
 *
 * @param topic 发布主题
 * @param msg 发布消息
 * @return int32_t 成功返回0，失败返回-1
 */
int32_t mqtt_publish_QoS0(char *topic, char *msg)
{
	if (topic == NULL)
		return -1;

	uint32_t topic_len = strlen(topic);
	uint8_t encodedByte = 0;  // 临时变量
	uint32_t data_len;		  // 剩余长度(不包括固定头部)
	uint32_t mqtt_tx_len = 0; // 发送数据长度
//	uint16_t pack_flag = 10;  // 报文标识符

	// ---------------- 固定报头 ----------------
	mqtt_buffer[mqtt_tx_len++] = (1 << 4) | (1 << 5); // 控制报文类型

	// 剩余长度(不包括固定头部) = 可变报头 + Payload
	data_len = (2 + topic_len) + strlen(msg);
	do
	{
		encodedByte = data_len % 128;
		data_len = data_len / 128;
		if (data_len > 0) // 如果还有数据，则设置最高位
			encodedByte = encodedByte | (1 << 7);
		mqtt_buffer[mqtt_tx_len++] = encodedByte;
	} while (data_len > 0);

	//  ---------------- 可变报头 ----------------
	mqtt_buffer[mqtt_tx_len++] = BYTE1(topic_len);				  // topic length MSB
	mqtt_buffer[mqtt_tx_len++] = BYTE0(topic_len);				  // topic length LSB
	memcpy((void *)&mqtt_buffer[mqtt_tx_len], topic, topic_len); // topic
	mqtt_tx_len += topic_len;

	//  ---------------- 有效载荷 ----------------
	memcpy((void *)&mqtt_buffer[mqtt_tx_len], msg, strlen(msg));
	mqtt_tx_len += strlen(msg);

	// 发送数据到MQTT服务器（代理）
	ESP_Send_data_len((const uint8_t *)mqtt_buffer, mqtt_tx_len, 1000);

	// QoS 0 无响应

	return 0;
}

/**
 * @brief 解析获取服务器下发的消息
 *
 * @param topic 主题
 * @param msg 消息
 * @param msg_len 消息长度
 * @return char* 成功：msg内存中，有效负载的指针，失败返回NULL
 */
char *mqtt_parse_msg(char *topic, uint8_t *msg, uint32_t msg_len)
{
	if (topic == NULL || msg == NULL || msg_len <= 2)
		return NULL;
	uint32_t data_len = 0;	  // 剩余长度(不包括固定头部)
	uint32_t index = 0;		  // 处理消息下标
	uint16_t topic_len = 0;	  // 主题长度
	uint32_t payload_len = 0; // 负载长度

	// ---------------- 固定报头 ----------------
	// 解析服务器下发的消息
	if (msg[index++] != ((1 << 4) | (1 << 5))) // 控制报文类型
		return NULL;
	// 剩余长度(不包括固定头部) = 可变报头 + Payload
	// MQTT 剩余长度采用 7 位编码，低 7 位为数值，第 8 位为续位标志，
	// 每字节权值为 128^n（小端序），需加括号避免运算符优先级错误
	for (uint8_t i = 0; i < 4; i++) // 最多4个字节
	{
		data_len += (uint32_t)(msg[index] & 0x7F) << (7 * i);
		if (msg[index++] & (1 << 7)) // 长度还有多字节
		{
			continue;
		}
		else
			break;
	}
	if (data_len <= 2) // 剩余长度数据长度不合法(主题长度占2个字节)
		return NULL;

	// ---------------- 可变报头 ----------------
	topic_len = (msg[index] << 8) | msg[index + 1]; // 主题长度
	index += 2;

	/* 先校验主题长度和边界，避免 strncmp 越界读取 topic 字符串或 msg 缓冲区 */
	if (topic_len != strlen(topic) || (index + topic_len) > msg_len)
		return NULL;

	if (strncmp((void *)&msg[index], topic, topic_len) != 0) // 主题不匹配
		return NULL;
	index += topic_len;

	payload_len = data_len - (topic_len + 2); // 负载长度
	if (payload_len <= 0)					  // 负载长度不合法
		return NULL;
	printf("收到巴法云下发消息，主题: %s\r\n", topic);
	return (char *)&msg[index]; // 返回消息指针
}

/**
 * @brief MQTT心跳包
 *
 * @return int32_t 成功返回0，失败返回-1
 */
/* 在一段接收缓冲区里查找 PINGRESP 报文（固定头 0xD0、剩余长度 0x00）。
 * 缓冲区里可能是单帧 PINGRESP，也可能前面粘连了 PUBLISH(0x30) 等其它下行报文，
 * 因此必须逐帧跳过、在整段数据里搜索，而不能只看 buf[0]。 */
static int8_t mqtt_find_pingresp(const uint8_t *buf, int32_t len)
{
	int32_t i = 0;
	while (i + 1 < len)
	{
		/* MQTT 固定头高 4 位 = 13(0xD)，且剩余长度字段为 0 → PINGRESP D0 00 */
		if (buf[i] == 0xD0 && buf[i + 1] == 0x00)
			return 1;

		/* 跳过当前帧：1 字节固定头 + 1~4 字节剩余长度 + 剩余长度数据 */
		uint32_t remaining = 0;
		uint32_t multiplier = 1;
		int32_t p = i + 1;
		uint8_t lb;
		do
		{
			if (p >= len)
				return 0; /* 报文不完整 */
			lb = buf[p++];
			remaining += (uint32_t)(lb & 0x7F) * multiplier;
			multiplier *= 128;
			if (multiplier > 128 * 128 * 128)
				return 0; /* 剩余长度非法 */
		} while (lb & 0x80);

		if (remaining > (uint32_t)(len - p))
			return 0; /* 声明长度超出实际接收 */
		i = p + (int32_t)remaining; /* 跳到下一帧开头 */
	}
	return 0;
}

int32_t mqtt_heart_beat(void)
{
	uint32_t start = HAL_GetTick();
	uint8_t pingreq[2];

	pingreq[0] = (1 << 7) | (1 << 6); /* PINGREQ 固定头 C0 */
	pingreq[1] = 0;					  /* 剩余长度 0 */

	/* 发送 PINGREQ（发送函数会清空接收缓冲，顺带丢弃粘连的旧回推数据） */
	ESP_Send_data_len((const uint8_t *)pingreq, 2, 1000);

	/* 心跳等待窗口内可能混入其它下行帧（控制指令 PUBLISH、残留回推等），
	   单帧接收只能读到第一段。这里在整个超时窗口内循环接收，直到
	   找到 PINGRESP 才判成功；找不到才判失败触发重连。 */
	for (;;)
	{
		uint32_t elapsed = HAL_GetTick() - start;
		if (elapsed >= 5000U)
			break; /* 总超时 5 秒 */

		int32_t recv_len = MQTT_BUFFER_SIZE;
		int32_t r = ESP_Get_Receive_Data(mqtt_buffer, &recv_len, 5000U - elapsed);
		if (r > 0 && recv_len > 0)
		{
			if (mqtt_find_pingresp(mqtt_buffer, recv_len))
				return 0; /* 找到 PINGRESP，心跳成功 */
			/* 收到的不是心跳应答（如 PUBLISH），继续在剩余窗口内等 */
		}
		else
		{
			break; /* 超时未收到任何数据 */
		}
	}
	return -1;
}


