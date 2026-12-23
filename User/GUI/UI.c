/*
 * UI.c
 *
 *  Created on: Sep 23, 2026
 *      Author: 君兮
 *
 *  OLED 多级菜单：
 *    一级        上半区常显 RTC 日期与时间（居中，每秒刷新）+ 细分隔线，
 *                下半区 菜单 / 设置（窄反显条 + 右侧箭头选中）
 *    菜单 -> 二级 开关 / 传感器
 *      开关     1/2/3 分别翻转 灯 / 舵机 / 风扇，页内实时显示三路当前状态
 *                （按键、语音、巴法云任一路径改动均会同步刷新）
 *      传感器   温湿度、光照强度，500ms 刷新
 *    设置 -> 二级 外设 / 闹钟
 *      外设     灯亮度、舵机速度、风扇速度，选中后进入编辑页
 *      闹钟     时分 + 开关逐字段修改：1=减/切换、2=加、3=下一字段，
 *              最后一项 SAVE 上按 3 保存，长按则放弃修改；
 *              到点后蜂鸣器间歇响 10 秒（见 buzzer_task.c）
 *
 *  按键：1=上移/减、2=下移/加、3=确认/切换；任意键长按 800ms = 返回上级。
 *  显示原则：OLED_ReverseArea() 是 XOR 取反，所以每次重绘前必须 OLED_Clear()，
 *            且只在内容变化(或数据页定时)时才 OLED_Update()，否则会持续闪屏。
 */

#include "OLED.h"
#include "ui.h"
#include "key.h"
#include "FreeRTOS.h"
#include "task.h"
#include "led_task.h"
#include "servo_task.h"
#include "motor_task.h"
#include "dht11.h"
#include "photoresistor.h"
#include "MyRTC.h"
#include "buzzer_task.h"

extern uint8_t  led_state;
extern uint16_t servo_state;
extern volatile uint8_t motor_state;
extern uint32_t dr;
extern uint8_t  temperature;
extern uint8_t  humidity;

uint8_t KeyNum = 0;

#define MENU_TICK_MS        20U     /* 菜单循环周期 */
#define MENU_HOLD_MS        800U    /* 长按判定时间 */
#define MENU_KEY_BACK       10U     /* 长按返回事件 */
#define MENU_REFRESH_TICKS  25U     /* 25*20ms = 500ms，数据页刷新周期 */

/* ---------- 前向声明 ---------- */
static void Menu_Sub(void);
static void Set_Sub(void);
static void Switch_Page(void);
static void Sensor_Page(void);
static void Device_Page(void);
static void Param_Edit(uint8_t item);
static void Alarm_Set_Page(void);

/* ============================================================
 * 按键输入
 * KeyGetNum() 返回当前按下的键 1/2/3（电平），这里做成事件：
 *   - 连续两次采样一致才认为稳定（软件消抖）
 *   - 松开瞬间产生一次短按键值
 *   - 按住达到 800ms 产生一次 MENU_KEY_BACK，且不再产生短按
 * 必须每 MENU_TICK_MS 被调用一次。
 * ============================================================ */
static uint8_t KeyGetEvent(void)
{
	static uint8_t  stable = 0U;
	static uint8_t  raw_prev = 0U;
	static uint8_t  long_fired = 0U;
	static uint16_t hold_ms = 0U;
	uint8_t raw = (uint8_t)KeyGetNum();
	uint8_t ev = 0U;

	if (raw == raw_prev)
	{
		if (raw != 0U && stable == 0U)
		{
			hold_ms = 0U;
			long_fired = 0U;
		}
		if (raw != 0U)
		{
			hold_ms += MENU_TICK_MS;
			if (hold_ms >= MENU_HOLD_MS && long_fired == 0U)
			{
				ev = MENU_KEY_BACK;
				long_fired = 1U;
			}
		}
		else if (stable != 0U && long_fired == 0U)
		{
			ev = stable;            /* 松手瞬间 = 短按 */
		}
		stable = raw;
	}
	raw_prev = raw;

	/* 闹钟响铃中：任意键只用于停止响铃，本次按键不下发给菜单，避免误操作 */
	if (ev != 0U && g_alarm_active != 0U)
	{
		g_alarm_stop = 1U;
		ev = 0U;
	}
	return ev;
}

/* 底部提示行：OLED_6X8 只支持 ASCII，中文会显示 '?' */
static void DrawHint(const char *hint)
{
	OLED_ShowString(0, 48, (char *)hint, OLED_6X8);
}

/* ============================================================
 * 一级菜单（保留原有 Mune1 接口）
 * ============================================================ */
static void DrawRoot(uint8_t flag)
{
	MyRTC_DateTimeTypeDef t;
	int16_t sel_y = (flag == 1U) ? 32 : 48;

	MyRTC_ReadDateTime(&t);
	OLED_Clear();

	/* 上半区：日期 / 时间居中，各占一行 8X16 */
	OLED_Printf(24, 0,  OLED_8X16, "%04u-%02u-%02u",
	            (unsigned)t.year, (unsigned)t.month, (unsigned)t.date);
	OLED_Printf(32, 16, OLED_8X16, "%02u:%02u:%02u",
	            (unsigned)t.hour, (unsigned)t.min, (unsigned)t.sec);

	/* 细分隔线：清屏后对 1px 高区域取反即得一条亮线，
	 * 不用 OLED_DrawLine 以免把整套绘图函数链接进来(Flash 余量很小) */
	OLED_ReverseArea(4, 31, 120, 1);

	/* 下半区：选中项用窄反显条 + 右侧 '>' 箭头，不再整行反显 */
	OLED_ShowString(10, 32, "菜单       ", OLED_8X16);
	OLED_ShowString(10, 48, "设置       ", OLED_8X16);
	OLED_ReverseArea(4, sel_y, 100, 16);
	OLED_ShowString(112, sel_y, ">", OLED_8X16);

	OLED_Update();
}

/* RTC 秒变化才需要重绘一级页面，避免每 20ms 全屏刷新导致闪屏 */
static uint8_t RtcChanged(MyRTC_DateTimeTypeDef *last)
{
	MyRTC_DateTimeTypeDef now;

	MyRTC_ReadDateTime(&now);
	if (now.year != last->year || now.month != last->month || now.date != last->date ||
	    now.hour != last->hour || now.min  != last->min  || now.sec  != last->sec)
	{
		*last = now;
		return 1U;
	}
	return 0U;
}

int Mune1(void)
{
	uint8_t flag = 1U;
	uint8_t last_draw = 0U;
	uint8_t tick = 0U;
	MyRTC_DateTimeTypeDef last_t;

	MyRTC_ReadDateTime(&last_t);

	for (;;)
	{
		uint8_t key = KeyGetEvent();

		if (key == 1U)             /* 上一项 */
		{
			flag = (flag == 1U) ? 2U : 1U;
		}
		else if (key == 2U)        /* 下一项 */
		{
			flag = (flag == 2U) ? 1U : 2U;
		}
		else if (key == 3U)        /* 确认 */
		{
			return (int)flag;
		}

		/* 500ms 查一次 RTC，只有时间真的变了才重绘 */
		if (tick >= MENU_REFRESH_TICKS)
		{
			if (RtcChanged(&last_t) != 0U) { last_draw = 0U; }
			tick = 0U;
		}
		tick++;

		if (flag != last_draw)
		{
			DrawRoot(flag);
			last_draw = flag;
		}
		vTaskDelay(pdMS_TO_TICKS(MENU_TICK_MS));
	}
}

void Menu_Run(void)
{
	for (;;)
	{
		int sel = Mune1();
		if (sel == 1)
		{
			Menu_Sub();
		}
		else if (sel == 2)
		{
			Set_Sub();
		}
	}
}

/* ============================================================
 * 菜单 -> 二级：开关 / 传感器
 * ============================================================ */
static void DrawMenu2(uint8_t flag)
{
	OLED_Clear();
	OLED_ShowString(0, 0,  "开关       ", OLED_8X16);
	OLED_ShowString(0, 16, "传感器     ", OLED_8X16);
	OLED_ReverseArea(0, (int16_t)((flag - 1U) * 16U), 128, 16);

	OLED_Update();
}

static void Menu_Sub(void)
{
	uint8_t flag = 1U;
	uint8_t last_draw = 0U;

	for (;;)
	{
		uint8_t key = KeyGetEvent();

		if (key == MENU_KEY_BACK) { return; }
		if (key == 1U || key == 2U) { flag = (flag == 1U) ? 2U : 1U; }
		else if (key == 3U)
		{
			if (flag == 1U) { Switch_Page(); }
			else            { Sensor_Page(); }
			last_draw = 0U;      /* 子页返回后强制重绘 */
			continue;
		}

		if (flag != last_draw)
		{
			DrawMenu2(flag);
			last_draw = flag;
		}
		vTaskDelay(pdMS_TO_TICKS(MENU_TICK_MS));
	}
}

/* ---------- 三级：开关控制 ---------- */
static void DrawSwitch(void)
{
	OLED_Clear();
	OLED_Printf(0, 0,  OLED_8X16, "1 灯   %s", led_state   ? "打开" : "关闭");
	OLED_Printf(0, 16, OLED_8X16, "2 舵机 %s", servo_state ? "打开" : "关闭");
	OLED_Printf(0, 32, OLED_8X16, "3 风扇 %s", motor_state ? "打开" : "关闭");

	OLED_Update();
}

static void Switch_Page(void)
{
	uint8_t last_l = 0xFFU, last_s = 0xFFU, last_m = 0xFFU;

	for (;;)
	{
		uint8_t key = KeyGetEvent();

		if (key == MENU_KEY_BACK) { return; }
		if (key == 1U)      { LED_Set(led_state ? 0U : 1U); }
		else if (key == 2U) { Servo_Send(); }
		else if (key == 3U) { Motor_Send(); }

		/* 状态变化才刷新，手机 App 改动也能同步显示 */
		if (last_l != led_state || last_s != (uint8_t)servo_state || last_m != motor_state)
		{
			DrawSwitch();
			last_l = led_state;
			last_s = (uint8_t)servo_state;
			last_m = motor_state;
		}
		vTaskDelay(pdMS_TO_TICKS(MENU_TICK_MS));
	}
}

/* ---------- 三级：传感器数据 ---------- */
static void DrawSensor(void)
{
	OLED_Clear();
	OLED_Printf(0, 0,  OLED_8X16, "温度 %u℃", (unsigned)temperature);
	OLED_Printf(0, 16, OLED_8X16, "湿度 %u%%", (unsigned)humidity);
	OLED_Printf(0, 32, OLED_8X16, "光照强度 %u%%", (unsigned)dr);

	OLED_Update();
}

static void Sensor_Page(void)
{
	uint8_t tick = 0U;

	for (;;)
	{
		uint8_t key = KeyGetEvent();
		if (key == MENU_KEY_BACK) { return; }

		if (tick == 0U || tick >= MENU_REFRESH_TICKS)
		{
			DrawSensor();
			tick = 0U;
		}
		tick++;
		vTaskDelay(pdMS_TO_TICKS(MENU_TICK_MS));
	}
}

/* ============================================================
 * 设置 -> 二级：外设 / 时间
 * ============================================================ */
static void DrawSet2(uint8_t flag)
{
	OLED_Clear();
	OLED_ShowString(0, 0,  "外设       ", OLED_8X16);
	OLED_ShowString(0, 16, "闹钟       ", OLED_8X16);
	OLED_ReverseArea(0, (flag == 1U) ? 0 : 16, 128, 16);

	OLED_Update();
}

static void Set_Sub(void)
{
	uint8_t flag = 1U;
	uint8_t last_draw = 0U;

	for (;;)
	{
		uint8_t key = KeyGetEvent();

		if (key == MENU_KEY_BACK) { return; }
		if (key == 1U || key == 2U) { flag = (flag == 1U) ? 2U : 1U; }
		else if (key == 3U)
		{
			if (flag == 1U) { Device_Page(); }
			else            { Alarm_Set_Page(); }
			last_draw = 0U;
			continue;
		}

		if (flag != last_draw)
		{
			DrawSet2(flag);
			last_draw = flag;
		}
		vTaskDelay(pdMS_TO_TICKS(MENU_TICK_MS));
	}
}

/* ---------- 三级：外设参数选择 ---------- */
static const char *const param_name[3] = { "灯亮度", "舵机速度", "风扇速度" };

static uint8_t Param_Get(uint8_t item)
{
	if (item == 1U) { return LED_GetBrightness(); }
	if (item == 2U) { return Servo_GetSpeed(); }
	return Motor_GetSpeed();
}

static void Param_Save(uint8_t item, uint8_t value)
{
	if (item == 1U)      { LED_SetBrightness(value); }
	else if (item == 2U) { Servo_SetSpeed(value); }
	else                 { Motor_SetSpeed(value); }
}

static void DrawDevice(uint8_t flag)
{
	OLED_Clear();
	OLED_Printf(0, 0,  OLED_8X16, "灯亮度   %3u%%", (unsigned)LED_GetBrightness());
	OLED_Printf(0, 16, OLED_8X16, "舵机速度  %2u  ", (unsigned)Servo_GetSpeed());
	OLED_Printf(0, 32, OLED_8X16, "风扇速度 %3u%%", (unsigned)Motor_GetSpeed());
	OLED_ReverseArea(0, (int16_t)((flag - 1U) * 16U), 128, 16);

	OLED_Update();
}

static void Device_Page(void)
{
	uint8_t flag = 1U;
	uint8_t last_draw = 0U;

	for (;;)
	{
		uint8_t key = KeyGetEvent();

		if (key == MENU_KEY_BACK) { return; }
		if (key == 1U)      { flag = (flag == 1U) ? 3U : (uint8_t)(flag - 1U); }
		else if (key == 2U) { flag = (flag == 3U) ? 1U : (uint8_t)(flag + 1U); }
		else if (key == 3U)
		{
			Param_Edit(flag);
			last_draw = 0U;
			continue;
		}

		if (flag != last_draw)
		{
			DrawDevice(flag);
			last_draw = flag;
		}
		vTaskDelay(pdMS_TO_TICKS(MENU_TICK_MS));
	}
}

/* ---------- 四级：单个参数编辑 ---------- */
static void DrawParamEdit(uint8_t item, uint8_t value)
{
	OLED_Clear();
	OLED_ShowString(0, 0, (char *)param_name[item - 1U], OLED_8X16);
	if (item == 2U)
	{
		OLED_Printf(0, 16, OLED_8X16, "  %2u/10", (unsigned)value);
	}
	else
	{
		OLED_Printf(0, 16, OLED_8X16, "  %3u%%", (unsigned)value);
	}

	OLED_Update();
}

static void Param_Edit(uint8_t item)
{
	uint8_t value = Param_Get(item);
	uint8_t last_draw = 0xFFU;
	uint8_t min_v = (item == 2U) ? 1U  : 0U;
	uint8_t max_v = (item == 2U) ? 10U : 100U;
	uint8_t step  = (item == 2U) ? 1U  : 10U;

	for (;;)
	{
		uint8_t key = KeyGetEvent();

		if (key == MENU_KEY_BACK) { return; }        /* 长按 = 放弃修改 */
		if (key == 1U)                                /* 加 */
		{
			value = (uint8_t)((value + step > max_v) ? min_v : (value + step));
		}
		else if (key == 2U)                           /* 减 */
		{
			value = (value < (uint8_t)(min_v + step)) ? max_v : (uint8_t)(value - step);
		}
		else if (key == 3U)                           /* 保存并返回 */
		{
			Param_Save(item, value);
			return;
		}

		if (value != last_draw)
		{
			DrawParamEdit(item, value);
			last_draw = value;
		}
		vTaskDelay(pdMS_TO_TICKS(MENU_TICK_MS));
	}
}

/* ---------- 三级：闹钟设置 ---------- */
/* 字段：0=时 1=分 2=开关 3=SAVE；与 buzzer_task.c 中的 g_alarm 共享 */
#define ALARM_FIELD_SAVE  3U

static void DrawAlarmSet(uint8_t h, uint8_t m, uint8_t en, uint8_t field)
{
	OLED_Clear();
	OLED_Printf(0, 0, OLED_8X16, "AL %02u:%02u", (unsigned)h, (unsigned)m);
	OLED_ShowString(0, 16, (char *)(en ? "ON" : "OFF"), OLED_8X16);
	OLED_ShowString(0, 32, "SAVE", OLED_8X16);

	/* 时/分各占 16px，在 "AL " 之后；开关与 SAVE 在下方 */
	if (field == 0U)      { OLED_ReverseArea(24, 0, 16, 16); }
	else if (field == 1U) { OLED_ReverseArea(48, 0, 16, 16); }
	else if (field == 2U) { OLED_ReverseArea(0, 16, 32, 16); }
	else                  { OLED_ReverseArea(0, 32, 32, 16); }

	DrawHint((field == ALARM_FIELD_SAVE) ? "1:Bk 3:OK" : "1:- 2:+ 3:N");
	OLED_Update();
}

static void Alarm_Set_Page(void)
{
	uint8_t h = g_alarm.hour;
	uint8_t m = g_alarm.min;
	uint8_t en = g_alarm.enable;
	uint8_t field = 0U;
	uint8_t need_draw = 1U;

	for (;;)
	{
		uint8_t key = KeyGetEvent();

		if (key == MENU_KEY_BACK) { return; }            /* 长按 = 放弃修改 */
		if (key == 1U)                                   /* 当前字段 - / 切换 */
		{
			if      (field == 0U) { h = (h == 0U) ? 23U : (uint8_t)(h - 1U); }
			else if (field == 1U) { m = (m == 0U) ? 59U : (uint8_t)(m - 1U); }
			else if (field == 2U) { en = (en == 0U) ? 1U : 0U; }
			else                  { field = 0U; }         /* SAVE 项回到时 */
			need_draw = 1U;
		}
		else if (key == 2U && field < ALARM_FIELD_SAVE)   /* 当前字段 + / 切换 */
		{
			if      (field == 0U) { h = (h == 23U) ? 0U : (uint8_t)(h + 1U); }
			else if (field == 1U) { m = (m == 59U) ? 0U : (uint8_t)(m + 1U); }
			else                  { en = (en == 0U) ? 1U : 0U; }
			need_draw = 1U;
		}
		else if (key == 3U)                              /* 下一字段 / 保存 */
		{
			if (field == ALARM_FIELD_SAVE)
			{
				g_alarm.hour = h;
				g_alarm.min = m;
				g_alarm.enable = en;
				return;
			}
			field = (uint8_t)(field + 1U);
			need_draw = 1U;
		}

		if (need_draw != 0U)
		{
			DrawAlarmSet(h, m, en, field);
			need_draw = 0U;
		}
		vTaskDelay(pdMS_TO_TICKS(MENU_TICK_MS));
	}
}
