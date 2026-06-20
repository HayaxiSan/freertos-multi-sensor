#ifndef __VS_H
#define __VS_H
#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"

void VS_Init(void);
uint8_t VS_data(uint32_t *data);

#endif
