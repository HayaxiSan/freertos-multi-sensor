#include "stm32f10x.h"                  // Device header
#include "OLED.h"
#include <stdio.h>
#include <stdarg.h>
#include "FreeRTOS.h"
#include "task.h"

uint8_t UA_TxPacket[4];                                                                         //发送数据地址
uint8_t UA_RxPacket[4];                                                                         //接收数据地址
uint8_t UA_RxFlag;                                                                             //接收标志位

uint8_t cmd_buf[32];  // 命令行缓冲区（最多存31个字符+结束符）
uint8_t idx = 0;      // 接收下标：下一个字符存在哪里
volatile uint8_t cmd_ready = 0;// 命令接收完成标志（收到\r后置1）
extern TaskHandle_t task4_handle;

void UA_Init(void)
{
	/*打开USART1和GPIO的时钟*/                                                                            
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	
	/*配置GPIO*/
	GPIO_InitTypeDef GPIO_Initstructure;                                                           //确定 GPIO_InitTypeDef 的标准库函数由 GPIO_Initstructure 执行
	GPIO_Initstructure.GPIO_Mode = GPIO_Mode_AF_PP;                                                //确定GPIO的工作模式为输入模式，AIN是ADC的专属模式
	GPIO_Initstructure.GPIO_Pin = GPIO_Pin_9;                                                      //确定GPIO使用1和2号引脚，PA1 PA2
	GPIO_Initstructure.GPIO_Speed = GPIO_Speed_50MHz;                                              //确定GPIO的速度为50
	GPIO_Init(GPIOA, &GPIO_Initstructure);                                                         //将 GPIO_Initstructure 执行的函数带入GPIOA中
	                                                     
	GPIO_Initstructure.GPIO_Mode = GPIO_Mode_IPU;                                                  //确定GPIO的工作模式为输入模式，AIN是ADC的专属模式
	GPIO_Initstructure.GPIO_Pin = GPIO_Pin_10;                                                      //确定GPIO使用1和2号引脚，PA1 PA2
	GPIO_Initstructure.GPIO_Speed = GPIO_Speed_50MHz;                                              //确定GPIO的速度为50
	GPIO_Init(GPIOA, &GPIO_Initstructure);                                                         //将 GPIO_Initstructure 执行的函数带入GPIOA中


  /*配置USART1*/
	USART_InitTypeDef USART_InitStruture;                                                          //确定 USART_InitTypeDef 的标准库函数由 USART_Initstructure 执行
	USART_InitStruture.USART_BaudRate = 115200;                                                      //配置波特率
	USART_InitStruture.USART_HardwareFlowControl = USART_HardwareFlowControl_None;                 //流控，关闭数据流速控制
	USART_InitStruture.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;                                 //使能USART的发送和接收功能
	USART_InitStruture.USART_Parity = USART_Parity_No;                                             //关闭校检功能
	USART_InitStruture.USART_StopBits = USART_StopBits_1;                                          //停止位位数为1位
	USART_InitStruture.USART_WordLength = USART_WordLength_8b;                                     //一帧发送8位数据位
	USART_Init(USART1, &USART_InitStruture);                                                       //将 USART_InitStruture 执行的函数带入USART1中

  USART_ITConfig(USART1,USART_IT_RXNE,ENABLE);                                                   //打开串口的中断，USART 和 NVIC 的连接函数
	
	/*配置NVIC*/
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    NVIC_InitTypeDef NVIC_InitStructure;                                                           //确定NVIC_InitStructure的标准库函数由NVIC_InitTypeDef执行
	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;                                                //确定要启用或禁用EXTI的10-15通道
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;                                               //确定启用指定的EXTI的10-15通道
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;                                     //确定抢占的优先级为2
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;                                            //确定响应的优先级为1
	NVIC_Init(&NVIC_InitStructure);                                                               //将 NVIC_InitStructure 执行的函数带入NVIC_InitStructure中
	
	USART_Cmd(USART1,ENABLE);                                                                      //开启USART1
}

/*封装发送函数*/
void UA_SendByte(uint8_t Byte1)                                                                 
{
	USART_SendData(USART1,Byte1);                                                                   //发送函数，写入发送数据Byte转至发送数据寄存器TDR，后转至发送移位寄存器，再由TX发出
	while(USART_GetFlagStatus(USART1,USART_FLAG_TXE) == RESET);                                    //等待TDR转运数据完毕，此标志位自动清零
}

/*封装发送多字节函数，Array 是发送数据的地址，Length 是发送数据的长度*/
void UA_SendArray(uint8_t *Array,uint16_t Length)                                                
{
	uint16_t i;                                                                                    //计数函数，当i = Length 发送结束
	for (i = 0;i < Length;i++)
	{
		UA_SendByte(Array[i]);                                                                       //封装发送函数
	}
}

/*封装接收函数*/
void USART1_Receive_Show(void)                                                                   //封装接收函数
{
    uint8_t RxData;                                                                              // 定义接收变量
	  if(USART_GetFlagStatus(USART1, USART_FLAG_RXNE) == SET)                                      // 判断是否并等待接收到数据，此标志位自动清零
    {
        RxData = USART_ReceiveData(USART1);                                                      // 读取数据
        OLED_ShowHexNum(1, 1, RxData, 2);                                                        // OLED显示2位十六进制
    }
}

/*封装中断函数（串口门铃：第一字关门→通知task4，task4轮询读完后开门）*/
void USART1_IRQHandler(void)
{
	if(USART_GetITStatus(USART1,USART_IT_RXNE) == SET)                 //检查串口1的接收移位寄存器的更新中断是否触发，SET为触发
	{
		USART_ITConfig(USART1, USART_IT_RXNE, DISABLE);                //关门，task4接管轮询
		vTaskNotifyGiveFromISR(task4_handle, NULL);                     //唤醒task4
		USART_ClearITPendingBit(USART1,USART_IT_RXNE);                 //清除中断标志位
	}
}

/*封装接收标志位函数*/
uint8_t UA_GetRxFlag(void)                                          
{
	if(UA_RxFlag == 1)                                                 //如果标志位置1，返回1
	{
		UA_RxFlag = 0;                                                   //清除标志位
		return 1;
	}
	return 0;                                                          //如果标志位为0，返回0
}

/*封装发送数据包函数*/
void UA_SendPacket(void)
{
	UA_SendByte(0XFF);                                                 //封装发送函数，发送包头（0xFF）
	UA_SendArray(UA_TxPacket,4);                                       //封装发送多字节函数，发送地址为UA_TxPacket，数量四个
	UA_SendByte(0XFE);                                                 //封装发送函数，发送包尾（0xFE）
}

// 发送字符串（加在 UA_SendPacket 后面）
void UA_SendString(char *str)
{
    while (*str) {
        UA_SendByte(*str++);               // 把当前字符从串口发出去
    }
}

// printf 重定向（加在文件最末尾）
int fputc(int ch, FILE *f)
{
    UA_SendByte((uint8_t)ch);               // 把 printf 想输出的字符，从串口发出去
    return ch;                              // 原样返回，表明"这个字符我发完了"
}