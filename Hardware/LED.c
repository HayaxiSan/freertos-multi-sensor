#include "stm32f10x.h"                  // Device header

void LED_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);      //通过RCC，第一个选择外设APB2的GPIOA时钟，第二个选择开启
	
	GPIO_InitTypeDef GPIO_Initstructure;                      //确定结构体为GPIO_Initstructure，GPIO_InitTypeDef为定义函数
	GPIO_Initstructure.GPIO_Mode = GPIO_Mode_Out_PP;          //确定GPIO的工作模式为推挽模式
	GPIO_Initstructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_2;    //确定GPIO使用1和2号引脚，PA1 PA2
	GPIO_Initstructure.GPIO_Speed = GPIO_Speed_50MHz;         //确定GPIO的速度为50
	GPIO_Init(GPIOA, &GPIO_Initstructure);                    //将GPIO初始化，第一个选择GPIOA，第二个选择指向结构体GPIO_Initstructure
  GPIO_SetBits(GPIOA,GPIO_Pin_1 | GPIO_Pin_2);              //确定GPIOA的0号引脚（PA0）为高电平
}

void LED1_ON(void)
{
	GPIO_ResetBits(GPIOA,GPIO_Pin_1);                         //确定GPIOA的0号引脚（PA0）为低电平
}

void LED1_OFF(void)
{
	GPIO_SetBits(GPIOA,GPIO_Pin_1);                           //确定GPIOA的0号引脚（PA0）为高电平
}

void LED1_Turn(void)                                        //将端口电平置反
{
	if(GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_1) == 0)		      //GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_1) 为读取函数，读取 PB1 的值
	{
		GPIO_SetBits(GPIOA,GPIO_Pin_1);                           //确定GPIOA的0号引脚（PA0）为高电平
	}
	else
	{
		GPIO_ResetBits(GPIOA,GPIO_Pin_1);                         //确定GPIOA的0号引脚（PA0）为低电平
	}
}

void LED2_ON(void)
{
	GPIO_ResetBits(GPIOA,GPIO_Pin_2);                         //确定GPIOA的0号引脚（PA0）为低电平
}

void LED2_OFF(void)
{
	GPIO_SetBits(GPIOA,GPIO_Pin_2);                          //确定GPIOA的0号引脚（PA0）为高电平
}

void LED2_Turn(void)                                        //将端口电平置反
{
	if(GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_2) == 0)		      //GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_1) 为读取函数，读取 PB1 的值
	{
		GPIO_SetBits(GPIOA,GPIO_Pin_2);                           //确定GPIOA的0号引脚（PA0）为高电平
	}
	else
	{
		GPIO_ResetBits(GPIOA,GPIO_Pin_2);                         //确定GPIOA的0号引脚（PA0）为低电平
	}
}