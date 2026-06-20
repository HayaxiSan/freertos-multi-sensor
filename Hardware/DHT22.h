#include "stm32f10x.h"                  // Device header

#ifndef __DHT22_H
#define __DHT22_H

void DHT22_Init(void);

/*封装起始信号函数*/
void DHT22_start(void);

/*封装接收应答函数*/
uint8_t DHT22_check(void);

/*封装接收数据函数*/
uint8_t DHT22_ReadData(uint8_t *byte);

/*封装测温数据函数*/
int8_t DHT22_data(int16_t *data);   //定义数组地址int16_t data[2],第一位是湿度，第二位是温度

#endif
