#include "stm32f10x.h"                  // Device header

#define DWT_BASE    (0xE0001000UL)
#define DWT         ((DWT_Type *)DWT_BASE)

typedef struct {
    uint32_t CTRL;
    uint32_t CYCCNT;
    // 后面还有别的寄存器，我们只用上面两个
} DWT_Type;

/*DWT周期计数器初始化*/
void DWT_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;   //使能DWT模块总开关
    DWT->CTRL |= 1;                                    //使能CYCCNT计数器
}

/*DWT微秒延时函数，不占用SysTick，与FreeRTOS不冲突*/
void DWT_Delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;          //读当前计数值作为起点
    uint32_t ticks = us * 72;             //1us = 72个时钟周期（72MHz主频）
    while ((DWT->CYCCNT - start) < ticks);//循环等到计数值达到目标
}
