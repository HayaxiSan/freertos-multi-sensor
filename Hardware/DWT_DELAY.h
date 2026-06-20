#include "stm32f10x.h"                  // Device header

#ifndef __DWT_DELAY_H
#define __DWT_DELAY_H

#define DWT_BASE    (0xE0001000UL)
#define DWT         ((DWT_Type *)DWT_BASE)

typedef struct {
    uint32_t CTRL;
    uint32_t CYCCNT;
} DWT_Type;

/*DWT周期计数器初始化*/
void DWT_Init(void);

/*DWT微秒延时函数，不占用SysTick，与FreeRTOS不冲突*/
void DWT_Delay_us(uint32_t us);

#endif
