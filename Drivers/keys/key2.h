/*
 * key1.h
 *
 *  Created on: Sep 17, 2026
 *      Author: 君兮
 */

#ifndef __KEY2_H
#define __KEY2_H

#include "key.h"
#include "FreeRTOS.h"

extern KeyObj_t hkey1;

void Key2_Init(void);
void Key2_Scan(void);

#endif

