#include "stm32f10x.h"                  // Device header

extern uint8_t cmd_buf[32];
extern volatile uint8_t cmd_ready;

#ifndef __UA_H
#define __UA_H

extern uint8_t UA_TxPacket[4];
extern uint8_t UA_RxPacket[4];

void UA_Init(void);
void UA_SendByte(uint8_t Byte);
void UA_SendArray(uint8_t *Array,uint16_t Length);
void USART1_Receive_Show(void);
void UA_IRQHandler(void);
uint8_t UA_GetRxFlag(void);
void UA_SendPacket(void);

#endif
