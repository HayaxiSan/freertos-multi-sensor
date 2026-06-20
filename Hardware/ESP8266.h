#include "stm32f10x.h"                  // Device header

#ifndef __ESP8266_H
#define __ESP8266_H

void ESP8266_Init(void);

/*封装发送函数*/
void ESP8266_SendByte(uint8_t Byte1);

/*封装发送多字节函数，Array 是发送数据的地址*/
void ESP8266_Sendcmd(uint8_t *Array);

/*封装接收多字节函数，buf 是接收数据的地址，timeout 是倒数计时几毫秒*/
uint8_t ESP8266_Receivecmd(char *buf, uint16_t timeout_ms);

#endif
