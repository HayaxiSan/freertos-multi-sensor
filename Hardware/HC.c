#include "stm32f10x.h"                  // Device header
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include "DWT_DELAY.h"

void HC_SR04_Init(void)
{
     /*初始化DWT延时函数*/
    DWT_Init();

	/*打开GPIO的时钟*/
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);
	
	/*配置GPIO*/
	GPIO_InitTypeDef GPIO_Initstructure;                                                           //确定 GPIO_InitTypeDef 的标准库函数由 GPIO_Initstructure 执行
	GPIO_Initstructure.GPIO_Mode = GPIO_Mode_Out_PP;                                                //确定GPIO的工作模式为输入模式，AIN是ADC的专属模式
	GPIO_Initstructure.GPIO_Pin = GPIO_Pin_0;                                                      //确定GPIO使用1和2号引脚，PA1 PA2
	GPIO_Initstructure.GPIO_Speed = GPIO_Speed_50MHz;                                              //确定GPIO的速度为50
	GPIO_Init(GPIOB, &GPIO_Initstructure);

    GPIO_Initstructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;                                                //确定GPIO的工作模式为输入模式，AIN是ADC的专属模式
	GPIO_Initstructure.GPIO_Pin = GPIO_Pin_1;                                                      //确定GPIO使用1和2号引脚，PA1 PA2
	GPIO_Initstructure.GPIO_Speed = GPIO_Speed_50MHz;                                              //确定GPIO的速度为50
	GPIO_Init(GPIOB, &GPIO_Initstructure);
	
	/*PA8初始拉高，DHT22空闲状态*/
    GPIO_WriteBit(GPIOB, GPIO_Pin_0, Bit_RESET);
    GPIO_WriteBit(GPIOB, GPIO_Pin_1, Bit_RESET);
}

/*封装触发函数*/
void HC_SR04_start(void)
{
    GPIO_WriteBit(GPIOB, GPIO_Pin_0, Bit_SET);    //拉高
    DWT_Delay_us(10);                             //延迟10us
    GPIO_WriteBit(GPIOB, GPIO_Pin_0, Bit_RESET);  //拉低
}

/*封装接收函数*/
uint16_t HC_SR04_revers(void)
{
    uint16_t time = 0;
    uint16_t timeout = 0;

    while(GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) == 0)
    {
        DWT_Delay_us(1);
        timeout ++;
        if(timeout > 50000)
        {
            return 61000;           //HC无响应
        }
    }

    while(GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) == 1)
    {
        DWT_Delay_us(1);
        time ++;
        if(time > 8400)
        {
            return 62000;           //HC超过量程
        }
    }
    return time;
}

/*封装获取数据函数*/
uint16_t HC_SR04_data(void)
{
    uint16_t distance = 0;
    uint16_t time = 0;
    HC_SR04_start();
    time = HC_SR04_revers();
    if(time == 61000 || time == 62000)
    {
        return time;
    }
    distance = time / 58;
    return distance;
}