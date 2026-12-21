#ifndef MYRTC_H_
#define MYRTC_H_

#include "stm32f1xx_hal.h"

// 结构体必须放在头文件！所有include本头的文件才能识别
typedef struct
{
	uint16_t year;
	uint8_t month;
	uint8_t date;
	uint8_t week;
	uint8_t hour;
	uint8_t min;
	uint8_t sec;
}MyRTC_DateTimeTypeDef;

extern MyRTC_DateTimeTypeDef g_my_rtc;

void MyRTC_ReadDateTime(MyRTC_DateTimeTypeDef *time);
void MyRTC_SetDateTime(MyRTC_DateTimeTypeDef *time);

#endif /* MYRTC_H_ */
