#include "stm32f10x.h"                  // Device header

#ifndef __DHT22_H
#define __DHT22_H

void DS3231_Init(void);

/*封装对DS3231指定寄存器的写入函数*/
void DS3231_WriteReg(uint8_t RegAddress,uint8_t Data);                                          //第一个数据为DS的指定寄存器地址，第二个数据为写入数据

/*封装对DS3231指定寄存器的读取函数*/
uint8_t DS3231_ReadReg(uint8_t RegAddress);                             //第一个数据为DS的指定寄存器地址，返回读取字节八位

/*封装对DS3231指定寄存器的写入时间函数*/
void DS3231_SetTime(uint8_t year, uint8_t month, uint8_t day,
                    uint8_t hour, uint8_t minute, uint8_t second);

/*封装对DS3231指定寄存器的读取时间函数*/
void DS3231_ReadTime(uint8_t *year, uint8_t *month, uint8_t *day,
                    uint8_t *hour, uint8_t *minute, uint8_t *second);

#endif
