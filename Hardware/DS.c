#include "stm32f10x.h"                  // Device header
#include "FreeRTOS.h"

void DS3231_Init(void)
{
	/*打开GPIO和I2C2的时钟*/
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C2,ENABLE);
	
	/*配置GPIO*/
	GPIO_InitTypeDef GPIO_Initstructure;                                                            //确定 GPIO_InitTypeDef 的标准库函数由 GPIO_Initstructure 执行
	GPIO_Initstructure.GPIO_Mode = GPIO_Mode_AF_OD;                                                 //确定GPIO的工作模式为输入模式，AIN是ADC的专属模式
	GPIO_Initstructure.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11;                                        //确定GPIO使用1和2号引脚，PA1 PA2
	GPIO_Initstructure.GPIO_Speed = GPIO_Speed_50MHz;                                               //确定GPIO的速度为50
	GPIO_Init(GPIOB, &GPIO_Initstructure);                                                          //将 GPIO_Initstructure 执行的函数带入GPIOA中
	
	/*配置I2C2*/
	I2C_InitTypeDef I2C_Initstructure;                                                              //确定 I2C_InitTypeDef 的标准库函数由 I2C_Initstructure 执行
	I2C_Initstructure.I2C_Ack = I2C_Ack_Enable;                                                     //打开I2C的应答功能
	I2C_Initstructure.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;                       //指定I2C响应7位地址
	I2C_Initstructure.I2C_ClockSpeed = 50000;                                                       //SCL时钟频率为50KHz，最大为400KHz，且100KHz以上为高速
	I2C_Initstructure.I2C_DutyCycle = I2C_DutyCycle_2;                                              //SCL占空比，低电平比高电平是2比1，没啥用
	I2C_Initstructure.I2C_Mode = I2C_Mode_I2C;                                                      //I2C工作模式为仅I2C模式
	I2C_Initstructure.I2C_OwnAddress1 = 0x00;                                                       //指定stm32自身的地址，可为7位或10位，0x00为7位地址
	I2C_Init(I2C2, &I2C_Initstructure);                                                             //将 I2C_Initstructure 执行的函数带入I2C2中
	
	I2C_Cmd(I2C2,ENABLE);                                                                           //开启I2C2
}

/*封装对DS3231指定寄存器的写入函数*/
void DS3231_WriteReg(uint8_t RegAddress,uint8_t Data)                                          //第一个数据为DS的指定寄存器地址，第二个数据为写入数据
{
  I2C_GenerateSTART(I2C2,ENABLE);                                                               //起始
	while(I2C_CheckEvent(I2C2,I2C_EVENT_MASTER_MODE_SELECT) != SUCCESS);                          //等待EV5响应（起始后发生事件）
	I2C_Send7bitAddress(I2C2,0xD0,I2C_Direction_Transmitter);                                     //I2C发送7位从机地址并自带应答，指定I2C2向MPU6050七位地址进行写入（0xD0），确定通信方向为主机向从机
  while(I2C_CheckEvent(I2C2,I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) != SUCCESS);            //等待EV6响应（发送设备地址后发生事件）
	I2C_SendData(I2C2,RegAddress);                                                                //I2C发送函数且自带应答，确定指定寄存器
	while(I2C_CheckEvent(I2C2,I2C_EVENT_MASTER_BYTE_TRANSMITTING) != SUCCESS);                    //等待EV8响应（发送后发生事件）
	I2C_SendData(I2C2,Data);                                                                      //I2C发送函数且自带应答，发送数据Data
	while(I2C_CheckEvent(I2C2,I2C_EVENT_MASTER_BYTE_TRANSMITTED) != SUCCESS);                     //等待EV8_2响应（发送最后一个字节后发生事件）
	I2C_GenerateSTOP(I2C2,ENABLE);                                                                //终止
}

/*封装对DS3231指定寄存器的读取函数*/
uint8_t DS3231_ReadReg(uint8_t RegAddress)                             //第一个数据为DS的指定寄存器地址，返回读取字节八位
{
	uint8_t Data;
	
    I2C_GenerateSTART(I2C2,ENABLE);                                                               //起始
	while(I2C_CheckEvent(I2C2,I2C_EVENT_MASTER_MODE_SELECT) != SUCCESS);                          //等待EV5响应（起始后发生事件）
	I2C_Send7bitAddress(I2C2,0xD0,I2C_Direction_Transmitter);                                     //I2C发送7位从机地址并自带应答，指定I2C2向MPU6050七位地址进行写入（0xD0），确定通信方向为主机向从机
    while(I2C_CheckEvent(I2C2,I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) != SUCCESS);            //等待EV6（发送）响应（发送设备地址后发生事件）
	I2C_SendData(I2C2,RegAddress);                                                                //I2C发送函数且自带应答，确定指定寄存器
	while(I2C_CheckEvent(I2C2,I2C_EVENT_MASTER_BYTE_TRANSMITTING) != SUCCESS);                    //等待EV8响应（发送后发生事件）
	I2C_GenerateSTART(I2C2,ENABLE);                                                               //起始
	while(I2C_CheckEvent(I2C2,I2C_EVENT_MASTER_MODE_SELECT) != SUCCESS);                          //等待EV5响应（起始后发生事件）
	I2C_Send7bitAddress(I2C2,0xD1,I2C_Direction_Receiver);                                        //I2C发送7位从机地址并自带应答，指定I2C2向MPU6050七位地址进行读取（0xD1），确定通信方向为从机向主机
    while(I2C_CheckEvent(I2C2,I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED) != SUCCESS);               //等待EV6（读取）响应（发送设备地址后发生事件）
    I2C_AcknowledgeConfig(I2C2,DISABLE);                                                          //将应答位置0，确定只读取一个字节
    I2C_GenerateSTOP(I2C2,ENABLE);                                                                //终止
	while(I2C_CheckEvent(I2C2,I2C_EVENT_MASTER_BYTE_RECEIVED) != SUCCESS);                        //等待EV7响应（读取后发生事件），此时读取字节已存放置数据寄存器DR中
	Data = I2C_ReceiveData(I2C2);                                                                 //读取存放置数据寄存器DR的字节
	I2C_AcknowledgeConfig(I2C2,ENABLE);                                                           //将应答位置1，给从机应答
	
	return Data;
}

/*封装对DS3231指定寄存器的写入时间函数*/
void DS3231_SetTime(uint8_t year, uint8_t month, uint8_t day,
                    uint8_t hour, uint8_t minute, uint8_t second)
{
    DS3231_WriteReg(0x00, ((second / 10) << 4) | (second % 10));  //秒→BCD
    DS3231_WriteReg(0x01, ((minute / 10) << 4) | (minute % 10));  //分→BCD
    DS3231_WriteReg(0x02, ((hour   / 10) << 4) | (hour   % 10));  //时→BCD
    DS3231_WriteReg(0x04, ((day    / 10) << 4) | (day    % 10));  //日→BCD
    DS3231_WriteReg(0x05, ((month  / 10) << 4) | (month  % 10));  //月→BCD
    DS3231_WriteReg(0x06, ((year   / 10) << 4) | (year   % 10));  //年→BCD
}

/*封装对DS3231指定寄存器的读取时间函数*/
void DS3231_ReadTime(uint8_t *year, uint8_t *month, uint8_t *day,
                    uint8_t *hour, uint8_t *minute, uint8_t *second)
{
    *second = (DS3231_ReadReg(0x00) >> 4) * 10 + (DS3231_ReadReg(0x00) & 0x0f);                             //第一个数据为DS的指定寄存器地址，返回读取字节八位
    *minute = (DS3231_ReadReg(0x01) >> 4) * 10 + (DS3231_ReadReg(0x01) & 0x0f);                             //第一个数据为DS的指定寄存器地址，返回读取字节八位
    *hour = (DS3231_ReadReg(0x02) >> 4) * 10 + (DS3231_ReadReg(0x02) & 0x0f);                             //第一个数据为DS的指定寄存器地址，返回读取字节八位
    *day = (DS3231_ReadReg(0x04) >> 4) * 10 + (DS3231_ReadReg(0x04) & 0x0f);                             //第一个数据为DS的指定寄存器地址，返回读取字节八位
    *month = (DS3231_ReadReg(0x05) >> 4) * 10 + (DS3231_ReadReg(0x05) & 0x0f);                             //第一个数据为DS的指定寄存器地址，返回读取字节八位
    *year = (DS3231_ReadReg(0x06) >> 4) * 10 + (DS3231_ReadReg(0x06) & 0x0f);                             //第一个数据为DS的指定寄存器地址，返回读取字节八位
}