#include "stm32f10x.h"                  // Device header

#ifndef __HC_H
#define __HC_H

void HC_SR04_Init(void);

/*封装触发函数*/
void HC_SR04_start(void);

/*封装接收函数*/
uint8_t HC_SR04_revers(void);

/*封装获取数据函数*/
uint16_t HC_SR04_data(void);

#endif
