/*
 * key1.h
 *
 *  Created on: Sep 17, 2026
 *      Author: 君兮
 */

#ifndef __KEY1_H
#define __KEY1_H

#include "key.h"
#include "FreeRTOS.h"

extern KeyObj_t hkey1;

void Key1_Init(void);
void Key1_Scan(void);

#endif

