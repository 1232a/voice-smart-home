/*
 * bafa_config.h
 *
 *  Created on: Dec 18, 2026
 *      Author: 君兮
 */

#ifndef MQTT_BAFA_CONFIG_H_
#define MQTT_BAFA_CONFIG_H_

/**
 * @file bafa_config.h
 * @brief 巴法云接入配置集中管理文件
 *
 * @note  使用前请根据自己的实际情况修改以下宏定义：
 *        1) WIFI_SSID / WIFI_PASSWORD：改成自己路由器的名称和密码；
 *        2) BAFA_CLIENT_ID：改成巴法云控制台的【用户私钥 UID】；
 *        3) 各主题名：需在巴法云 MQTT 控制台先创建对应主题
 *           （https://cloud.bemfa.com/mdevice.php）。
 */

/* ============================ WiFi 配置 ============================ */
#define WIFI_SSID                "ZP4077"       /* 路由器名称（区分大小写） */
#define WIFI_PASSWORD            "95493zuY"     /* 路由器密码 */

/* ========================== 巴法云连接配置 ========================= */
#define BAFA_SERVER              "bemfa.com"    /* 巴法云 MQTT 服务器 */
#define BAFA_SERVER_PORT         "9501"         /* MQTT 端口（非加密） */
#define BAFA_CLIENT_ID           "d158e0a397764de8b02a9be93d580a90"  /* 用户私钥 UID */

/* ============================ 主题配置 ============================= */
/* 数据型主题：单片机发布，手机/App 订阅
 * 主题名必须与巴法云网页/App 里创建的主题完全一致，否则数据发到别的主题。 */
/* 注意：巴法云只接受订阅“已创建”的主题，未创建的主题发布的数据会被丢弃。
 * 这三个名字必须与巴法云控制台里创建的主题名【完全一致】（区分大小写）。
 * 后三位 004 = 传感器类型，手机 App 才会把卡片渲染成数值显示（001 是插座，只显示开关）！
 * 上报格式：on#温度#湿度（004 传感器字符串格式），数值放温度位。
 * 参考文档：https://cloud.bemfa.com/docs/src/device-messages/sensor.html */
#define BAFA_TOPIC_TEMP          "temp004"      /* 温度主题（004 传感器，App 显示数值） */
#define BAFA_TOPIC_HUMI          "humi004"      /* 湿度主题（004 传感器，App 显示数值） */
#define BAFA_TOPIC_LIGHT         "light004"     /* 光照强度主题（004 传感器，App 显示数值） */

/* 订阅主题：单片机订阅，接收巴法云 App 下发的 on/off 指令
 * 使用手机巴法云 App 时，请先在云端创建下面 3 个主题（主题类型选"开关"），
 * 主题名必须与这里完全一致，手机端点击开关即可下发 on / off。
 */
#define BAFA_SUB_TOPIC_LED       "led001"    /* 台灯 */
#define BAFA_SUB_TOPIC_FAN       "fan001"    /* 风扇 */
#define BAFA_SUB_TOPIC_SERVO     "servo001"  /* 舵机 */

/* 兼容旧宏名 */
#define BAFA_SUB_TOPIC_1         BAFA_SUB_TOPIC_LED
#define BAFA_SUB_TOPIC_2         BAFA_SUB_TOPIC_FAN
#define BAFA_SUB_TOPIC_3         BAFA_SUB_TOPIC_SERVO
#define BAFA_SUB_TOPIC_4         "co2"

/* ============================ 时序配置 ============================= */
#define BAFA_PUBLISH_PERIOD_MS   3000U          /* 传感器数据上报周期，默认 3 秒 */
#define BAFA_HEARTBEAT_PERIOD_MS 60000U         /* MQTT 心跳周期，默认 60 秒 */
#define BAFA_MQTT_KEEPALIVE_S    60             /* CONNECT 报文中的保活时间（秒） */

/* 兼容 esp.h 中原有的宏名，避免改动其它文件 */
#define TCP_SERVER               BAFA_SERVER
#define TCP_SERVER_PORT          BAFA_SERVER_PORT

#endif /* MQTT_BAFA_CONFIG_H_ */
