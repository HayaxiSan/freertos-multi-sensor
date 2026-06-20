#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "DWT_DELAY.h"

extern TaskHandle_t task2_handle;                                     //红外任务句柄（定义在freertos_demo.c）

/**
  * @brief  VS1838B红外接收头初始化
  * @param  无
  * @retval 无
  * @note   配置PA0为上拉输入+EXTI0下降沿中断
  */
void VS_Init(void)
{
	/*打开GPIOA时钟*/
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

	/*配置PA0为上拉输入*/
	GPIO_InitTypeDef GPIO_Initstructure;                           //确定结构体为GPIO_Initstructure，GPIO_InitTypeDef为定义函数
	GPIO_Initstructure.GPIO_Mode  = GPIO_Mode_IPU;                 //确定GPIO的工作模式为上拉输入（VS1838B开漏输出，需上拉）
	GPIO_Initstructure.GPIO_Pin   = GPIO_Pin_0;                    //确定GPIO使用0号引脚，PA0
	GPIO_Initstructure.GPIO_Speed = GPIO_Speed_50MHz;              //确定GPIO的速度为50MHz
	GPIO_Init(GPIOA, &GPIO_Initstructure);                         //将GPIO初始化，第一个选择GPIOA，第二个选择指向结构体

	/*配置PA0为EXTI0下降沿中断*/
	GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource0);    //将PA0连接到EXTI0中断线
	EXTI_InitTypeDef EXTI_InitStructure;                            //确定结构体为EXTI_InitStructure，EXTI_InitTypeDef为定义函数
	EXTI_InitStructure.EXTI_Line    = EXTI_Line0;                   //选择EXTI0中断线
	EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;          //选择中断模式
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;         //下降沿触发（VS1838B空闲高，信号来时拉低）
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;                       //使能EXTI0中断线
	EXTI_Init(&EXTI_InitStructure);                                 //将EXTI初始化，选择指向结构体

	/*配置NVIC使能EXTI0*/
	NVIC_InitTypeDef NVIC_InitStructure;                           //确定结构体为NVIC_InitStructure，NVIC_InitTypeDef为定义函数
	NVIC_InitStructure.NVIC_IRQChannel = EXTI0_IRQn;               //确定中断通道为EXTI0
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;                //确定启用EXTI0中断通道
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;      //确定抢占的优先级为2
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;             //确定响应的优先级为1
	NVIC_Init(&NVIC_InitStructure);                                //将NVIC初始化，选择指向结构体
}

/**
  * @brief  检测NEC引导码（纯轮询PA0）
  * @param  无
  * @retval 0=检测到引导码  1=未检测到
  * @note   遥控器实测参数不标准（~1.5~4.5ms低 + ~1.1~2.2ms高），窗口放大适配
  */
static uint8_t VS_start(void)
{
	uint16_t t, low;                                              //t=计时器 low=记录低电平时长

	t = 0;
	while (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 0)        //PA0为低电平时循环计数
	{
		DWT_Delay_us(1);                                          //延时1us
		if (++t > 15000) return 1;                                //超时15ms，返回失败
	}
	low = t;                                                      //记录低电平时长
	if (t < 500) return 1;                                       //小于500us视为噪声

	t = 0;
	while (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 1)        //PA0为高电平时循环计数
	{
		DWT_Delay_us(1);                                          //延时1us
		if (++t > 8000) return 1;                                 //超时8ms，返回失败
	}
	if (t < 500) return 1;                                       //小于500us视为噪声

	return 0;                                                     //引导码检测成功
}

/**
  * @brief  读取32位红外数据（纯轮询PA0，供FreeRTOS任务调用）
  * @param  data：存放4个字节的数组地址
  * @retval 0=成功  1=无引导码  2=接收超时
  * @note   bit0≈250us  bit1≈800us  判定阈值500us（实测校准）
  *         data[0]=~命令 data[1]=命令 data[2]=~地址 data[3]=地址
  */
uint8_t VS_data(uint32_t *data)
{
	uint8_t  i;                                                   //bit循环计数器
	uint32_t bits = 0;                                            //32位数据暂存
	uint16_t t;                                                   //高电平时长计时器

	if (VS_start() != 0) return 1;                                //引导码检测失败

	for (i = 0; i < 32; i++)
	{
		t = 0;
		while (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 0)    //等低电平结束
		{
			DWT_Delay_us(1);
			if (++t > 1000) return 2;                             //超时1ms
		}

		t = 0;
		while (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 1)    //测量高电平时长
		{
			DWT_Delay_us(1);
			if (++t > 2000) break;                                //超时防卡死
		}

		bits <<= 1;
		if (t > 500) bits |= 0x01;                                //>500us判1（bit0≈250 bit1≈800）
	}

	data[0] = (bits >> 24) & 0xFF;
	data[1] = (bits >> 16) & 0xFF;
	data[2] = (bits >> 8)  & 0xFF;
	data[3] =  bits        & 0xFF;

	return 0;
}

/**
  * @brief  EXTI0中断服务函数（门铃）
  * @note   下降沿→关中断→发任务通知→退出。解码由VS_task完成
  */
void EXTI0_IRQHandler(void)
{
	if (EXTI_GetFlagStatus(EXTI_Line0) != RESET)
	{
		EXTI->IMR &= ~EXTI_Line0;                                 //关门
		EXTI_ClearFlag(EXTI_Line0);                               //清挂起
		vTaskNotifyGiveFromISR(task2_handle, NULL);              //唤醒task2
	}
}
