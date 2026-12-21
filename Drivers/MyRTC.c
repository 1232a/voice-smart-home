#include "MyRTC.h"

extern RTC_HandleTypeDef hrtc;
MyRTC_DateTimeTypeDef g_my_rtc;

void MyRTC_ReadDateTime(MyRTC_DateTimeTypeDef *time)
{
	RTC_TimeTypeDef sTime;
	RTC_DateTypeDef sDate;

	HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
	HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

	time->year  = 2000U + sDate.Year;
	time->month = sDate.Month;
	time->date  = sDate.Date;
	time->week  = sDate.WeekDay;
	time->hour  = sTime.Hours;
	time->min   = sTime.Minutes;
	time->sec   = sTime.Seconds;
}

void MyRTC_SetDateTime(MyRTC_DateTimeTypeDef *time)
{
	RTC_TimeTypeDef sTime;
	RTC_DateTypeDef sDate;

	sTime.Hours   = time->hour;
	sTime.Minutes = time->min;
	sTime.Seconds = time->sec;

	sDate.Year    = time->year - 2000U;
	sDate.Month   = time->month;
	sDate.Date    = time->date;
	sDate.WeekDay = time->week;

	HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
	HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN);
}
