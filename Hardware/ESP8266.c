#include "stm32f10x.h"                  // Device header
#include "OLED.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include "DWT_DELAY.h"

void ESP8266_Init(void)
{
	/*打开USART2和GPIO的时钟*/                                                                            
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	
	/*配置GPIO*/
	GPIO_InitTypeDef GPIO_Initstructure;                                                           //确定 GPIO_InitTypeDef 的标准库函数由 GPIO_Initstructure 执行
	GPIO_Initstructure.GPIO_Mode = GPIO_Mode_AF_PP;                                                //确定GPIO的工作模式为输入模式，AIN是ADC的专属模式
	GPIO_Initstructure.GPIO_Pin = GPIO_Pin_2;                                                      //确定GPIO使用1和2号引脚，PA1 PA2
	GPIO_Initstructure.GPIO_Speed = GPIO_Speed_50MHz;                                              //确定GPIO的速度为50
	GPIO_Init(GPIOA, &GPIO_Initstructure);                                                         //将 GPIO_Initstructure 执行的函数带入GPIOA中
	                                                     
	GPIO_Initstructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;                                                  //确定GPIO的工作模式为输入模式，AIN是ADC的专属模式
	GPIO_Initstructure.GPIO_Pin = GPIO_Pin_3;                                                      //确定GPIO使用1和2号引脚，PA1 PA2
	GPIO_Initstructure.GPIO_Speed = GPIO_Speed_50MHz;                                              //确定GPIO的速度为50
	GPIO_Init(GPIOA, &GPIO_Initstructure);                                                         //将 GPIO_Initstructure 执行的函数带入GPIOA中


  /*配置USART2*/
	USART_InitTypeDef USART_InitStruture;                                                          //确定 USART_InitTypeDef 的标准库函数由 USART_Initstructure 执行
	USART_InitStruture.USART_BaudRate = 115200;                                                      //配置波特率
	USART_InitStruture.USART_HardwareFlowControl = USART_HardwareFlowControl_None;                 //流控，关闭数据流速控制
	USART_InitStruture.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;                                 //使能USART的发送和接收功能
	USART_InitStruture.USART_Parity = USART_Parity_No;                                             //关闭校检功能
	USART_InitStruture.USART_StopBits = USART_StopBits_1;                                          //停止位位数为1位
	USART_InitStruture.USART_WordLength = USART_WordLength_8b;                                     //一帧发送8位数据位
	USART_Init(USART2, &USART_InitStruture);                                                       //将 USART_InitStruture 执行的函数带入USART1中
    
    USART_Cmd(USART2, ENABLE);
}

/*封装发送函数*/
void ESP8266_SendByte(uint8_t Byte1)                                                                 
{
	USART_SendData(USART2,Byte1);                                                                   //发送函数，写入发送数据Byte转至发送数据寄存器TDR，后转至发送移位寄存器，再由TX发出
	while(USART_GetFlagStatus(USART2,USART_FLAG_TXE) == RESET);                                    //等待TDR转运数据完毕，此标志位自动清零
}

/*封装发送多字节函数，Array 是发送数据的地址*/
void ESP8266_Sendcmd(uint8_t *Array)                                                
{
    uint16_t i = 0;
    while(Array[i] != '\0')
    {
        ESP8266_SendByte(Array[i]);
        i ++;
    }
    ESP8266_SendByte('\r');
    ESP8266_SendByte('\n');
}

uint8_t ESP8266_Receivecmd(char *buf, uint16_t timeout_ms)
{
    uint16_t idx = 0;
    uint32_t deadline = DWT->CYCCNT + timeout_ms * 72000;
    while ((int32_t)(DWT->CYCCNT - deadline) < 0)
    {
        if (USART_GetFlagStatus(USART2, USART_FLAG_RXNE) == SET)
        {
            buf[idx] = USART_ReceiveData(USART2);
            idx++;
            buf[idx] = '\0';
            if (strstr(buf, "OK"))     return 1;
            if (strstr(buf, "ERROR"))  return 0;
            if (strstr(buf, "FAIL"))   return 0;
            if (idx >= 127) idx = 0;
        }
    }
    buf[idx] = '\0';
    return 0;
}