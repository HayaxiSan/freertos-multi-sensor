#include "stm32f10x.h"                  // Device header
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include "DWT_DELAY.h"

void DHT22_Init(void)
{
    /*初始化DWT延时函数*/
    DWT_Init();

	/*打开GPIO的时钟*/
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	
	/*配置GPIO*/
	GPIO_InitTypeDef GPIO_Initstructure;                                                           //确定 GPIO_InitTypeDef 的标准库函数由 GPIO_Initstructure 执行
	GPIO_Initstructure.GPIO_Mode = GPIO_Mode_Out_PP;                                                //确定GPIO的工作模式为输入模式，AIN是ADC的专属模式
	GPIO_Initstructure.GPIO_Pin = GPIO_Pin_8;                                                      //确定GPIO使用1和2号引脚，PA1 PA2
	GPIO_Initstructure.GPIO_Speed = GPIO_Speed_50MHz;                                              //确定GPIO的速度为50
	GPIO_Init(GPIOA, &GPIO_Initstructure);
	
	/*PA8初始拉高，DHT22空闲状态*/
    GPIO_WriteBit(GPIOA, GPIO_Pin_8, Bit_SET);
}

/*封装起始信号函数*/
void DHT22_start(void)
{
    //先配置PA8为推挽输出
    GPIO_InitTypeDef GPIO_Initstructure;                                                           //确定 GPIO_InitTypeDef 的标准库函数由 GPIO_Initstructure 执行
	GPIO_Initstructure.GPIO_Mode = GPIO_Mode_Out_PP;                                                //确定GPIO的工作模式为输入模式，AIN是ADC的专属模式
	GPIO_Initstructure.GPIO_Pin = GPIO_Pin_8;                                                      //确定GPIO使用1和2号引脚，PA1 PA2
	GPIO_Initstructure.GPIO_Speed = GPIO_Speed_50MHz;                                              //确定GPIO的速度为50
	GPIO_Init(GPIOA, &GPIO_Initstructure);

    //起始信号
    GPIO_WriteBit(GPIOA, GPIO_Pin_8, Bit_RESET);                   //拉低PA8
    DWT_Delay_us(1200);                                            //拉低1200us，就是1.2ms
    GPIO_WriteBit(GPIOA, GPIO_Pin_8, Bit_SET);                   //拉高PA8
    DWT_Delay_us(30);                                             //拉高20us

    //将PA8转为输入，准备接收信号
	GPIO_Initstructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;                                                //确定GPIO的工作模式为输入模式，AIN是ADC的专属模式
	GPIO_Initstructure.GPIO_Pin = GPIO_Pin_8;                                                      //确定GPIO使用1和2号引脚，PA1 PA2
	GPIO_Initstructure.GPIO_Speed = GPIO_Speed_50MHz;                                              //确定GPIO的速度为50
	GPIO_Init(GPIOA, &GPIO_Initstructure);
}

/*封装接收应答函数*/
uint8_t DHT22_check(void)
{
    uint16_t timeout = 0;

    while(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_8) == 1)
    {
        DWT_Delay_us(1);
        timeout ++;
        if(timeout > 100)
        {
            return(1);
        }
    }

    timeout = 0;
    while(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_8) == 0)
    {
        DWT_Delay_us(1);
        timeout ++;
        if(timeout > 100)
        {
            return(1);
        }
    }

    timeout = 0;
while(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_8) == 1)
{
    DWT_Delay_us(1);
    timeout++;
    if(timeout > 100) return 1;
}

    return(0);
}

/*封装接收数据函数*/
uint8_t DHT22_ReadData(uint8_t *byte)
{
    uint8_t i;
    uint8_t j;
    uint16_t timeout = 0;

    //接收5位byte
    for(i = 0;i < 5;i++)
    {
        uint8_t bit = 0;
         
        //接收每8位bit
        for(j = 0;j < 8;j ++)
        {
            //等待接收前50us拉低结束
            while(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_8) == 0)          //dht22拉低50us，等待其拉高
             {
               DWT_Delay_us(1);
               timeout ++;
               if(timeout > 100)
                  {
                    return(2);                                           //如未拉高返回1
                  } 
             }

            //接收bit
            DWT_Delay_us(30);                                   //延时40us，测量当前电平
            bit <<= 1;                                          //bit左移一位，让出最低位
            bit |= GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_8);    //测量当前电平

           //等待下个50us的到来
           timeout = 0;
           while(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_8) == 1)          //dht22拉低50us，等待其拉高
             {
               DWT_Delay_us(1);
               timeout ++;
               if(timeout > 100)
                  {
                    return(2);                                           //如未拉高返回1
                  } 
             }
        }

        byte[i] = bit;
    }
    return 0;
}

/*封装测温数据函数*/
int8_t DHT22_data(int16_t *data)
{
    taskENTER_CRITICAL();
    uint8_t a;
    uint8_t byte[5];
    int16_t S,W;

    DHT22_start();
    a = DHT22_check();
    if (a == 0)
{
    a = DHT22_ReadData(byte);       // check 后立刻读，不插任何东西
    uint8_t sum = byte[0] + byte[1] + byte[2] + byte[3];   // 存低8位
    if (a == 0 && byte[4] == sum)
    {
		S = byte[0] << 8| byte[1];
		W = byte[2] << 8| byte[3];
		if (W & 0x8000)      // 0x8000 = 1000 0000 0000 0000，只测最高位
          {
            W = W & 0x7FFF; // 0x7FFF = 0111 1111 1111 1111，把最高位抹零
            W = -W;         // 加上负号
          }
         data[0] = S;
         data[1] = W;
    }
    else
    {
        printf("接收DHT22数据失败\r\n");
    }
}
else
{
    printf("DHT22无响应\r\n");
}
taskEXIT_CRITICAL();
return a;
}