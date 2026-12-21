/*
 * esp.c
 *
 *  Created on: Dec 18, 2026
 *      Author: 君兮
 */

#include "esp.h"
#include <string.h>
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "MyRTC.h"

/* 关键：ESP 的所有函数都在 vBafaTask(优先级3) 上下文中调用。
   绝不能用 HAL_Delay —— 它是 while 忙等、不让出 CPU，会让优先级更低的
   led/servo/motor 任务(优先级2)永远得不到调度，表现为按键/语音/舵机全失灵。
   统一改成 vTaskDelay，延时期间主动让出 CPU 给其它任务。 */
/* 保证至少 1 个 tick（本工程 tick=100Hz，1ms 会换算成 0，需兜底） */
#define ESP_DELAY_MS(ms)  vTaskDelay((pdMS_TO_TICKS(ms) > 0) ? pdMS_TO_TICKS(ms) : 1)

uint8_t ESP_buffer[ESP_RX_BUF_SIZE];
volatile int32_t ESP_rx_len;
// 接收中断回调函数,在HAL_UARTEx_RxEventCallback中调用
void ESP_UART_Callback(uint16_t Size)
{
	ESP_rx_len = (int32_t)Size;															  // 串口接收中断
	HAL_UARTEx_ReceiveToIdle_IT(ESP_UART_HANDLE, ESP_buffer, sizeof(ESP_buffer)); // 开启接收数据
																				  // printf("ESP_rx_len = %d, uart1_buf = %s\n", ESP_rx_len, ESP_buffer);
}
// 启动接收中断
void ESP_UART_Receive_Start(void)
{
	ESP_rx_len = 0;
	memset(ESP_buffer, 0, sizeof(ESP_buffer));
	HAL_UARTEx_ReceiveToIdle_IT(ESP_UART_HANDLE, ESP_buffer, sizeof(ESP_buffer));
}

HAL_StatusTypeDef ESP_Send_data_len(const uint8_t *data, uint16_t len, uint16_t timeout)
{
	ESP_rx_len = 0;
	memset(ESP_buffer, 0, ESP_RX_BUF_SIZE);
	return HAL_UART_Transmit(ESP_UART_HANDLE, data, len, timeout); // 数据发送
}

/**
 * @brief 获取接收数据
 *
 * @param recv_buf 接收数据缓冲区
 * @param recv_len 接收数据长度
 * @param timeout 超时时间
 * @return int32_t 成功返回剩余时间，失败返回-1
 */
int32_t ESP_Get_Receive_Data(uint8_t *recv_buf, int32_t *recv_len, uint32_t timeout)
{
	uint32_t start_tick = HAL_GetTick(); // 记录计时起始时间戳
	uint32_t elapsed_time = 0;			 // 计算实际消耗时间,
	uint32_t remaining_timeout = 0;		 // 剩余时间

	while (ESP_rx_len <= 0)
	{
		if ((HAL_GetTick() - start_tick) >= timeout)
		{

			break;
		}
		ESP_DELAY_MS(1);   /* 让出CPU，避免饿死低优先级任务 */
	}
	if (ESP_rx_len > 0)
	{
		elapsed_time = HAL_GetTick() - start_tick;
		remaining_timeout = (timeout >= elapsed_time) ? (timeout - elapsed_time) : 0;
		*recv_len = (*recv_len > ESP_rx_len) ? (ESP_rx_len) : (*recv_len);
		memcpy(recv_buf, ESP_buffer, *recv_len);
		ESP_rx_len = 0; // 清空接收缓冲,继续接收
		return remaining_timeout;
	}
	else
	{
		*recv_len = 0;
		return -1;
	}
}

/**
 * @brief 发送指令，并指定时间内接收指定的数据
 *
 * @param cmd  AT指令注意带\r\n
 * @param wait_string   等待字符串
 * @param timeout  超时时间ms
 * @return int8_t 0:成功 -1:失败
 */
int8_t ESP_Send_AT_Cmd(const char *cmd, const char *wait_string, uint32_t timeout)
{
	int32_t remaining_timeout = (int32_t)timeout;
	/* AT 应答单行很短，用 256 字节即可，节省 FreeRTOS 任务栈空间 */
	uint8_t recv_buf[256];
	int32_t recv_len;
	ESP_Send_data_len((const uint8_t *)cmd, strlen(cmd), 1000); // 发送命令

	/* 无需应答的指令（如 "+++" 退出透传）：等待模块处理完成即可，
	   不能把 NULL 传给 strstr，否则会造成硬错误(HardFault) */
	if (wait_string == NULL || wait_string[0] == '\0')
	{
		ESP_DELAY_MS(timeout);
		return 0;
	}

	while (1)
	{
		recv_len = (int32_t)sizeof(recv_buf) - 1; // 预留一个字节放字符串结束符
		remaining_timeout = ESP_Get_Receive_Data(recv_buf, &recv_len, (uint32_t)remaining_timeout);
		if (remaining_timeout < 0)
		{
			break;
		}
		recv_buf[recv_len] = '\0'; // 确保 strstr 操作的是合法 C 字符串
		if (strstr((const char *)recv_buf, wait_string))
		{
			return 0; // 成功
		}
		if (remaining_timeout == 0)
		{
			break;
		}
	}
	return -1;
}

// 退出透传模式
int8_t ESP_Exit_Transmit_Mode(void)
{
	if (ESP_Send_AT_Cmd("+++", NULL, 1000)) // 退出透传模式
	{
		// printf("ESP Exit Transmit Mode , Error\r\n");
		return -1;
	}
	printf("ESP Exit Transmit Mode , Success\r\n");
	return 0;
}

int8_t ESP_Connect_WiFi(char *ssid, char *password)
{
	uint8_t i = 0;
	char cmd[50];			  // 指令缓冲
	ESP_Exit_Transmit_Mode(); // 退出透传模式

	while (ESP_Send_AT_Cmd("AT\r\n", "OK", 500)) // 测试模块状态
	{
		i++;
		if (i >= 3)
		{
			printf("ESP Send cmd: AT , Error\r\n");
			return -1;
		}
	}
	if (ESP_Send_AT_Cmd("ATE0\r\n", "OK", 500)) // 关闭回显
	{
		printf("ESP Send cmd: ATE0 , Error\r\n");
		return -1;
	}

	if (ESP_Send_AT_Cmd("AT+CWMODE=3\r\n", "OK", 500)) // 混合wifi模式 (去连接wifi路由器)
	{
		printf("ESP Send cmd: AT+CWMODE=3 , Error\r\n");
		return -1;
	}

	snprintf(cmd, sizeof(cmd), "AT+CWJAP=\"%s\",\"%s\"\r\n", ssid, password); // 拼接指令
	if (ESP_Send_AT_Cmd(cmd, "OK", 10000))									  // 连接WiFi
	{
		printf("ESP Send cmd: %s, Error\r\n", cmd);
		return -1;
	}
	return 0;
}

// 连接服务器bemfa.com，TCP端口8344, MQTT端口：9501，连接成功后，进入透传模式
int8_t ESP_Connect_Server(char *ip, char *port)
{
	char cmd[50];										 // 指令缓冲
	if (ESP_Send_AT_Cmd("AT+CIPMODE=1\r\n", "OK", 2000)) // 设置透传模式
	{
		printf("ESP Send cmd: AT+CIPMODE=1 , Error\r\n");
		return -1;
	}
	// 连接服务器和端口AT+CIPSTART="TCP","bemfa.com",8344
	snprintf(cmd, sizeof(cmd), "AT+CIPSTART=\"TCP\",\"%s\",%s\r\n", ip, port);
	if (ESP_Send_AT_Cmd(cmd, "OK", 5000)) // 连接服务器
	{
		printf("ESP Send cmd: %s, Error\r\n", cmd);
		return -1;
	}
	// 进入透传模式，后面发的都会无条件传输
	/* 巴法云 AT 文档明确：AT+CIPSEND 正常返回 ">"，不是 OK。
	   必须等提示符出现，否则残留的 > 会混入第一条 MQTT 报文导致连接失败。 */
	if (ESP_Send_AT_Cmd("AT+CIPSEND\r\n", ">", 3000))
	{
		printf("ESP Send cmd: AT+CIPSEND, Error (no '>' prompt)\r\n");
		return -1;
	}
	/* 丢弃可能残留的 OK / 提示符，避免污染后续 MQTT 应答 */
	ESP_DELAY_MS(100);
	ESP_rx_len = 0;
	memset(ESP_buffer, 0, sizeof(ESP_buffer));
	return 0;
}

/* ============================================================
 * 开机网络校时（必须在 CIPMODE=1 透传建立之前调用）
 *
 * 用 AT 固件自带的 SNTP：AT+CIPSNTPCFG 开启后模块自行向 NTP 服务器同步，
 * AT+CIPSNTPTIME? 返回 "+CIPSNTPTIME:Sat Dec 19 17:17:35 2026"。
 * 同步是异步的，初期会返回 1970 年（尚未同步），所以需要轮询。
 * 该指令要求 NonOS AT 1.7.x / ESP-AT v2.x；老固件返回 ERROR 时直接跳过。
 * 与 MQTT 透传互斥：透传建立后 AT 指令会被当成数据发走，故只能放在开机阶段。
 * ============================================================ */
#define SNTP_RETRY          12U     /* 最多轮询 12 次 */
#define SNTP_POLL_MS        1000U   /* 每次间隔 1s，最长等待约 12s */

/* 缩写前 3 字符彼此唯一，拼成字符串比指针表 + strncmp 省 Flash */
static const char sntp_mon_key[]  = "JanFebMarAprMayJunJulAugSepOctNovDec";
static const char sntp_week_key[] = "MonTueWedThuFriSatSun";

static uint8_t sntp_key3(const char *p, const char *key, uint8_t n)
{
	uint8_t i;
	uint8_t k = 0U;

	for (i = 0U; i < n; i++)
	{
		if (p[0] == key[k] && p[1] == key[k + 1U] && p[2] == key[k + 2U])
		{
			return (uint8_t)(i + 1U);
		}
		k = (uint8_t)(k + 3U);
	}
	return 0U;
}

/* 轻量数字解析：不能用 sscanf（nano.specs 下会拉进整套格式化库，Flash 不够） */
static uint16_t sntp_num(const char **pp)
{
	const char *p = *pp;
	uint16_t v = 0U;

	while (*p == ' ') { p++; }
	while (*p >= '0' && *p <= '9')
	{
		v = (uint16_t)(v * 10U + (uint16_t)(*p - '0'));
		p++;
	}
	*pp = p;
	return v;
}

/* ctime 格式: "Sat Dec 19 17:17:35 2026"（日 <10 时前面多一个空格） */
static int8_t sntp_parse(const char *s, MyRTC_DateTimeTypeDef *t)
{
	const char *p = strstr(s, "+CIPSNTPTIME:");

	if (p == NULL) { return -1; }
	p += sizeof("+CIPSNTPTIME:") - 1U;
	while (*p == ' ') { p++; }

	/* 星期：HAL_RTC 约定 1=周一 ... 7=周日 */
	t->week = sntp_key3(p, sntp_week_key, 7U);
	if (t->week == 0U) { t->week = 1U; }
	p += 4U;                        /* 星期缩写 + 1 个空格 */
	t->month = sntp_key3(p, sntp_mon_key, 12U);
	if (t->month == 0U) { return -1; }
	p += 4U;                        /* 月份缩写 + 1 个空格 */
	t->date = (uint8_t)sntp_num(&p);
	if (*p == ':') { p++; }
	t->hour = (uint8_t)sntp_num(&p);
	if (*p == ':') { p++; }
	t->min  = (uint8_t)sntp_num(&p);
	if (*p == ':') { p++; }
	t->sec  = (uint8_t)sntp_num(&p);
	t->year = sntp_num(&p);

	/* 1970 = SNTP 还没同步上；ctime 格式本身合法，这里只做粗校验 */
	if (t->year < 2000U || t->year > 2099U) { return -1; }
	if (t->date > 31U || t->hour > 23U || t->min > 59U || t->sec > 59U) { return -1; }
	return 0;
}

int8_t ESP_SyncNetworkTime(void)
{
	static uint8_t done = 0U;
	uint8_t buf[192];
	int32_t len;
	MyRTC_DateTimeTypeDef t;
	uint8_t i;

	if (done != 0U) { return 0; }    /* 开机只校一次，重连不再重复等待 */

	if (ESP_Send_AT_Cmd("AT+CIPSNTPCFG=1,8,\"ntp1.aliyun.com\"\r\n", "OK", 2000) != 0)
	{
		printf("SNTP: not supported\r\n");      /* 老固件无此指令，跳过 */
		return -1;
	}

	for (i = 0U; i < SNTP_RETRY; i++)
	{
		ESP_DELAY_MS(SNTP_POLL_MS);
		ESP_Send_data_len((const uint8_t *)"AT+CIPSNTPTIME?\r\n",
		                  sizeof("AT+CIPSNTPTIME?\r\n") - 1U, 1000);
		len = (int32_t)sizeof(buf) - 1;
		if (ESP_Get_Receive_Data(buf, &len, 1000) > 0 && len > 0)
		{
			buf[len] = '\0';
			if (sntp_parse((const char *)buf, &t) == 0)
			{
				MyRTC_SetDateTime(&t);
				printf("SNTP OK: %u-%u-%u %u:%u:%u\r\n",
				       (unsigned)t.year, (unsigned)t.month, (unsigned)t.date,
				       (unsigned)t.hour, (unsigned)t.min, (unsigned)t.sec);
				done = 1U;
				return 0;
			}
		}
	}
	printf("SNTP: timeout\r\n");   /* RTC 保留原时间，不影响后续 MQTT */
	return -1;
}

// ESP连接WiFi并连接服务器
int8_t ESP_Init(void)
{
	static const uint32_t esp_bauds[] = {115200U, 9600U, 74880U};
	uint8_t i;
	uint8_t found = 0;
	uint8_t at_resp[128];
	int32_t at_resp_len;

	ESP_DELAY_MS(1000); // 等待ESP开机
	printf("ESP Start, WIFI connecting...\r\n");

	/* 自动识别 ESP8266 AT 固件波特率（常见 115200 / 9600）
	   若模块实际是 9600 而 MCU 用 115200，AT 指令会完全没有应答。 */
	for (i = 0; i < sizeof(esp_bauds) / sizeof(esp_bauds[0]); i++)
	{
		(void)HAL_UART_AbortReceive(&huart3);
		huart3.Init.BaudRate = esp_bauds[i];
		if (HAL_UART_Init(&huart3) != HAL_OK)
			continue;
		ESP_UART_Receive_Start();

		/* 退出可能残留的透传模式：+++ 后必须等 >=1s 才能发下一条 AT，
		   否则 AT 会被当成透传数据发走，模块不会应答。 */
		(void)ESP_Send_data_len((const uint8_t *)"+++", 3, 1000);
		ESP_DELAY_MS(1200);
		ESP_rx_len = 0;
		memset(ESP_buffer, 0, sizeof(ESP_buffer));

		(void)ESP_Send_data_len((const uint8_t *)"AT\r\n", 4, 1000);
		at_resp_len = (int32_t)sizeof(at_resp) - 1;
		if (ESP_Get_Receive_Data(at_resp, &at_resp_len, 1000) > 0 && at_resp_len > 0)
		{
			at_resp[at_resp_len] = '\0';
			printf("AT@%u <- %s\r\n", (unsigned)esp_bauds[i], (const char *)at_resp);
			if (strstr((const char *)at_resp, "OK") != NULL)
			{
				printf("ESP8266 AT baud: %u\r\n", (unsigned)esp_bauds[i]);
				found = 1;
				break;
			}
		}
	}
	if (!found)
	{
		printf("ESP AT no response: check baud/wiring\r\n");
		return -1;
	}

	if (ESP_Connect_WiFi(WIFI_SSID, WIFI_PASSWORD)) // 连接WiFi
	{
		printf("ESP Connect WiFi Error\r\n");
		return -1;
	}
	printf("ESP Connect WiFi Success\r\n");

	/* 开机网络校时：必须在进入 CIPMODE=1 透传之前完成，
	   透传建立后 AT 指令会被当成 MQTT 数据发走，无法再取时间。
	   失败（老固件 / NTP 超时）自动跳过，RTC 保留原时间，不影响后续连接。 */
	(void)ESP_SyncNetworkTime();

	if (ESP_Connect_Server(TCP_SERVER, TCP_SERVER_PORT)) // 连接服务器
	{
		printf("ESP Connect Server Error\r\n");
		return -1;
	}
	printf("ESP Connect Server Success\r\n");
	return 0;
}


