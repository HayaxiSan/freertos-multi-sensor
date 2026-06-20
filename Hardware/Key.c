#include "stm32f10x.h"                  // Device header
#include "Delay.h"

void Key_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);      //通过RCC，第一个选择外设APB2的GPIOA时钟，第二个选择开启
	
	GPIO_InitTypeDef GPIO_Initstructure;                      //确定结构体为GPIO_Initstructure，GPIO_InitTypeDef为定义函数
	GPIO_Initstructure.GPIO_Mode = GPIO_Mode_IPU;            //确定GPIO的工作模式为上拉输入模式
	GPIO_Initstructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_11;    //确定GPIO使用1和2号引脚，PA1 PA2
	GPIO_Initstructure.GPIO_Speed = GPIO_Speed_50MHz;         //确定GPIO的速度为50
	GPIO_Init(GPIOB, &GPIO_Initstructure);                    //将GPIO初始化，第一个选择GPIOA，第二个选择指向结构体GPIO_Initstructure
}

uint8_t Key_GetNum(void)                                   //uint8_t 的意思是 unsigned char 
{
	uint8_t KeyNum = 0;
	if(GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_1) == 0)         //GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_1) 为读取函数，读取 PB1 的值
	{
		Delay_ms(20);
		while(GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_1) == 0)   //如果按键不松手则不进行下一步
		Delay_ms(20);
		KeyNum = 1;
	}
		
	if(GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_11) == 0)         //GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_11) 为读取函数，读取 PB11 的值
	{
		Delay_ms(20);
		while(GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_11) == 0)   //如果按键不松手则不进行下一步
		Delay_ms(20);
		KeyNum = 2;
	}
	
	return KeyNum;                                           //返回 KeyNum 至 Key_GetNum
}