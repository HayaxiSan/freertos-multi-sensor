#include "stm32f10x.h"                  // Device header

void Timer_Init(void)
{ 
	/*打开TIM和GPIO的时钟*/
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,ENABLE);                                             //通过RCC，第一个选择外设APB1的TIM2时钟，第二个选择开启,此为允许TIM2启动，非开启TIM2
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);                                            //通过RCC，第一个选择外设APB2的GPIOB时钟，第二个选择开启
	
	/*配置GPIO*/
	GPIO_InitTypeDef GPIO_Initstructure;                           //确定结构体为GPIO_Initstructure，GPIO_InitTypeDef为定义函数
	GPIO_Initstructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;                  //确定GPIO的工作模式为推挽模式
	GPIO_Initstructure.GPIO_Pin = GPIO_Pin_0;                     //确定GPIO使用1和2号引脚，PA1 PA2
	GPIO_Initstructure.GPIO_Speed = GPIO_Speed_50MHz;              //确定GPIO的速度为50
	GPIO_Init(GPIOA, &GPIO_Initstructure);                         //将GPIO初始化，第一个选择GPIOA，第二个选择指向结构体GPIO_Initstructure
	
	/*配置TIM*/
  TIM_ETRClockMode2Config(TIM2,TIM_ExtTRGPSC_OFF,TIM_ExtTRGPolarity_Inverted,0x0F);            //ETR外部时钟模式2的配置：选择TIM2，不分频，上升沿或高电平触发，不滤波
	//Mode2（外部时钟）= 用外部信号当 “节拍器”外部每拍一下 → 定时器走一步定时器跟着外部信号跑，Mode1（外部触发）= 用外部信号当 “发令枪”外部开一枪 → 定时器开始跑 / 复位重来定时器等外部信号命令
	
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;                                              //确定结构体为TIM_TimeBaseInitStructure，TIM_TimeBaseInitTypeDef为定义函数
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;                                     //分频函数，1不分频，此外有2分频和4分频，如分频，时钟=原本时钟除以分频数,输入引脚的 “防抖开关”
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;                                 //计数模式为向上计数
	TIM_TimeBaseInitStructure.TIM_Period = 2 - 1;                                                  //你配置的重装载值（最大计数值）
	TIM_TimeBaseInitStructure.TIM_Prescaler = 1 - 1;                                                //预分频器（时钟分频系数）, 定时器的 “慢放开关”
	//公式里 +1：因为计数器是从 0 开始计数的,简单例子,定时器时钟 72MHz，预分频器 7199，TIM_Period=9999：溢出时间 = (9999+1)×(7199+1)/72M = 10000×7200/72M = 1 秒（1s）
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;                                            //此功能仅高级定时器有，设置定时中断几次后发出中断
  TIM_TimeBaseInit(TIM2,&TIM_TimeBaseInitStructure);                                              //将TIM初始化，第一个选择TIM2，第二个选择指向结构体TIM_TimeBaseInitStructure
  TIM_ClearITPendingBit(TIM2,TIM_IT_Update);                                                      //清除定时器 2 的「更新中断」的标志位
	
	/*TIM计时器中断的函数*/
  TIM_ITConfig(TIM2,TIM_IT_Update,ENABLE);                                                        //TIM= 定时器，IT= 中断 (Interrupt)，Config= 配置 → 定时器中断配置函数,开启定时器2计数完成后中断
  
	/*配置NVIC*/
  NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);                //确定中断为两位抢占两位响应（一共四位通道，其中NVIC_PriorityGroup_2的2代表着两位抢占，可写0-4）
  
	NVIC_InitTypeDef NVIC_InitStructure;                           //确定结构体为NVIC_InitStructure，NVIC_InitTypeDef为定义函数
	
	NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;                //确定要启用或禁用EXTI的10-15通道
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;                //确定启用指定的EXTI的10-15通道
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;      //确定抢占的优先级为2
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;             //确定响应的优先级为1
	NVIC_Init(&NVIC_InitStructure);                                //将NVIC初始化，选择指向结构体NVIC_InitStructure
	
	TIM_Cmd(TIM2,ENABLE);                                          //确定打开TIM2定时器
}

uint16_t Timer_GetCounter(void)                                  //获取TIM2的当前计数值，并返回至自定义函数名为 Timer_GetCounter 的无符号整数
{
	return TIM_GetCounter(TIM2);
}

/*中断函数*/
uint8_t TIM2_IRQHandler(void)                                       //定时器 2 触发中断（如定时溢出、输入捕获等）后，立刻执行函数内部的自定义逻辑
{
	uint8_t Num;
	if(TIM_GetITStatus(TIM2,TIM_IT_Update) == SET)                 //检查定时器 2 的「更新中断」是否触发，SET为触发
	{
		Num ++;
		TIM_ClearITPendingBit(TIM2,TIM_IT_Update);                   //清除定时器 2 的「更新中断」的标志位
	}
}
