/*
 * bafa_task.c
 *
 *  Created on: Dec 18, 2026
 *      Author: 君兮
 *
 *  巴法云 MQTT 控制任务：
 *  1. ESP8266 连接 WiFi，再通过 MQTT(9501) 连接 bemfa.com；
 *  2. 订阅 led001 / fan001 / servo001 三个开关主题；
 *  3. 手机巴法云 App 下发 on / off 时，分别控制台灯、风扇、舵机；
 *  4. 周期上报温度/湿度，并发送 MQTT 心跳保持连接。
 */

#include "bafa_task.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "MQTT.h"
#include "esp.h"
#include "bafa_config.h"

#include "DHT11.h"
#include "photoresistor_task.h"
#include "led_task.h"
#include "motor_task.h"
#include "servo_task.h"

/* 手机端下发 on/off（也兼容 1/0、ON/OFF、带空格的情况） */
static int8_t bafa_parse_switch(const char *payload, uint32_t len)
{
	char buf[12];
	uint32_t n = (len < sizeof(buf) - 1U) ? len : (sizeof(buf) - 1U);

	memcpy(buf, payload, n);
	buf[n] = '\0';

	while (n > 0 && isspace((unsigned char)buf[0]))
	{
		memmove(buf, buf + 1, --n);
	}
	while (n > 0 && isspace((unsigned char)buf[n - 1]))
	{
		buf[--n] = '\0';
	}

	if (n == 2 && tolower((unsigned char)buf[0]) == 'o' && tolower((unsigned char)buf[1]) == 'n')
		return 1;
	if (n == 3 && tolower((unsigned char)buf[0]) == 'o' && tolower((unsigned char)buf[1]) == 'f' &&
		tolower((unsigned char)buf[2]) == 'f')
		return 0;
	if (n == 1 && buf[0] == '1')
		return 1;
	if (n == 1 && buf[0] == '0')
		return 0;
	return -1;
}

/* 执行主题对应的开关动作 */
static void bafa_apply_cmd(const char *topic, const char *payload, uint32_t len)
{
	int8_t on = bafa_parse_switch(payload, len);

	if (on < 0)
	{
		printf("巴法云: 未识别的指令\r\n");
		return;
	}

	if (strcmp(topic, BAFA_SUB_TOPIC_LED) == 0)
	{
		LED_Set(on);
		printf("巴法云: 台灯%s\r\n", on ? "打开" : "关闭");
	}
	else if (strcmp(topic, BAFA_SUB_TOPIC_FAN) == 0)
	{
		Motor_Set(on);
		printf("巴法云: 风扇%s\r\n", on ? "打开" : "关闭");
	}
	else if (strcmp(topic, BAFA_SUB_TOPIC_SERVO) == 0)
	{
		Servo_Set(on);
		printf("巴法云: 舵机%s\r\n", on ? "打开" : "关闭");
	}
}

/* 解析收到的 MQTT PUBLISH 报文，只处理本设备订阅的三个主题 */
static void bafa_on_data(uint8_t *buf, int32_t len)
{
	char *payload;
	uint32_t payload_len;
	static const char *topics[] = {
		BAFA_SUB_TOPIC_LED,
		BAFA_SUB_TOPIC_FAN,
		BAFA_SUB_TOPIC_SERVO
	};
	char set_topic[32];
	uint8_t i;

	if (len < 5 || (buf[0] & 0xF0) != 0x30) /* 0x30 = PUBLISH */
		return;

	for (i = 0; i < sizeof(topics) / sizeof(topics[0]); i++)
	{
		/* 巴法云推送可能用裸主题，也可能用 主题/set，两种都认 */
		payload = mqtt_parse_msg((char *)topics[i], buf, (uint32_t)len);
		if (payload == NULL)
		{
			snprintf(set_topic, sizeof(set_topic), "%s/set", topics[i]);
			payload = mqtt_parse_msg(set_topic, buf, (uint32_t)len);
		}
		if (payload != NULL)
		{
			payload_len = (uint32_t)len - (uint32_t)(payload - (char *)buf);
			bafa_apply_cmd(topics[i], payload, payload_len);
			return;
		}
	}
}

/* 重要：数据主题（temp004/humi004/light004）设备【只发布、绝不订阅】！
 * 这些主题是给手机 App 订阅的。若设备自己也订阅，巴法云会把设备发布的数据
 * 回推给设备自己，导致 ESP8266 接收缓冲区里 PUBLISH 报文与心跳应答 PINGRESP
 * 混在一起，心跳被误判失败 → 频繁重连（串口表现："MQTT 心跳失败，准备重连"
 * + "ESP AT no response"，因为重连时 ESP 还处于透传模式）。
 * 实测证据：订阅数据主题后发 PINGREQ，收到的首字节是 0x30(PUBLISH 回推)，
 * 真正的 0xD0(PINGRESP) 排在后面；不订阅时心跳正常返回 D0 00。
 * 另外订阅返回码 0x80 本身也不可靠（云端状态浮动），不能作为主题可用性判据。 */

/* WiFi + 巴法云连接，并订阅控制主题 */
static int8_t bafa_connect(void)
{
	char *topics[] = {
		BAFA_SUB_TOPIC_LED,
		BAFA_SUB_TOPIC_FAN,
		BAFA_SUB_TOPIC_SERVO
	};
	uint8_t i;
	uint8_t fail = 0;

	if (ESP_Init() != 0)
	{
		printf("ESP8266 初始化失败\r\n");
		return -1;
	}

	/* 巴法云 MQTT 使用用户私钥作为 Client ID，无用户名/密码 */
	if (mqtt_connect_QoS0(BAFA_CLIENT_ID, NULL, NULL) != 0)
	{
		printf("连接巴法云失败\r\n");
		return -1;
	}

	for (i = 0; i < sizeof(topics) / sizeof(topics[0]); i++)
	{
		/* 设备端只订阅裸主题；xxx/set 是云端推送入口，设备订阅会被拒绝(0x80) */
		if (mqtt_subscribe_QoS0(topics[i]) != 0)
		{
			printf("订阅主题失败: %s\r\n", topics[i]);
			fail++;
			continue; /* 继续订阅其余主题，避免一个失败拖垮全部 */
		}
		printf("已订阅主题: %s\r\n", topics[i]);
	}

	/* 注意：数据主题只发布、不订阅（订阅会导致云端回推污染心跳应答，见上方说明） */

	return (fail == 0) ? 0 : -1;
}

/* 正常运行：收指令 + 上报数据 + 心跳，任一步失败则返回重连 */
static void bafa_loop(void)
{
	TickType_t last_publish = xTaskGetTickCount();
	TickType_t last_heartbeat = xTaskGetTickCount();
	int32_t len;
	char msg[16]; /* 单个数值最多 3 位数字，16 字节足够 */

	for (;;)
	{
		/* 100ms 轮询一次 ESP8266 串口接收缓冲 */
		len = MQTT_BUFFER_SIZE;
		if (ESP_Get_Receive_Data(mqtt_buffer, &len, 100) > 0 && len > 0)
		{
			bafa_on_data(mqtt_buffer, len);
		}

		if ((xTaskGetTickCount() - last_heartbeat) >= pdMS_TO_TICKS(BAFA_HEARTBEAT_PERIOD_MS))
		{
			last_heartbeat = xTaskGetTickCount();
			if (mqtt_heart_beat() != 0)
			{
				printf("MQTT 心跳失败，准备重连\r\n");
				return;
			}
		}

		if ((xTaskGetTickCount() - last_publish) >= pdMS_TO_TICKS(BAFA_PUBLISH_PERIOD_MS))
		{
			last_publish = xTaskGetTickCount();
			printf("传感器上报: 温度=%u 湿度=%u 光照=%u\r\n",
			       (unsigned)temperature, (unsigned)humidity, (unsigned)dr);

			/* 三个独立 004 传感器主题分别上报，手机 App 会把卡片渲染成数值显示。
			   004 传感器字符串格式：on#温度#湿度；这里把对应数值放温度位、湿度位填 0，
			   这样每个卡片显示一个想要的数值（温度卡=温度、湿度卡=湿度、光照卡=光照）。
			   无条件发布：发布与订阅相互独立，不能因订阅探测 0x80 就跳过上报。 */
			snprintf(msg, sizeof(msg), "on#%u#0", (unsigned)temperature);
			mqtt_publish_QoS0(BAFA_TOPIC_TEMP, msg);
			snprintf(msg, sizeof(msg), "on#%u#0", (unsigned)humidity);
			mqtt_publish_QoS0(BAFA_TOPIC_HUMI, msg);
			snprintf(msg, sizeof(msg), "on#%u#0", (unsigned)dr);
			mqtt_publish_QoS0(BAFA_TOPIC_LIGHT, msg);
		}

		/* 每轮结束主动让出 CPU，保证同/低优先级任务（按键、舵机、LED、风扇）
		   能获得调度，避免本任务长期占用 CPU 造成其它任务“失灵”。 */
		vTaskDelay(pdMS_TO_TICKS(10));
	}
}

void vBafaTask(void *pvParameters)
{
	(void)pvParameters;

	for (;;)
	{
		if (bafa_connect() == 0)
		{
			printf("巴法云连接成功，等待手机指令...\r\n");
			bafa_loop();
		}
		/* 连接失败立即重试 */
		vTaskDelay(pdMS_TO_TICKS(5000));
	}
}
