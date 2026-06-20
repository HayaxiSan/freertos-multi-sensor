#include "stm32f10x.h"
#include "Delay.h"
#include "OLED.h"
#include "freertos_demo.h"
#include "LED.h"
#include "UA.h"
#include "DHT22.h"
#include "DWT_DELAY.h"
#include "HC.h"
#include "VS.h"
#include "FreeRTOS.h"
#include "task.h"
#include "DS.h"
#include "ESP8266.h"

int main(void)
{
    OLED_Init();
    LED_Init();
    UA_Init();
    USART_ITConfig(USART1, USART_IT_RXNE, DISABLE);
    DHT22_Init();
    HC_SR04_Init();
    ESP8266_Init();

    char cmdBuf[128];
    uint8_t ack;

    Delay_ms(2000);
    OLED_ShowString(1, 1, "ESP Start...");

    ESP8266_Sendcmd((uint8_t*)"AT+RST");
    Delay_ms(3000);

    ESP8266_Sendcmd((uint8_t*)"ATE0");
    Delay_ms(500);
    ESP8266_Sendcmd((uint8_t*)"AT+CWMODE=1");
    Delay_ms(500);

    ESP8266_Sendcmd((uint8_t*)"AT+CWJAP=\"1234\",\"12345678\"");
    ESP8266_Receivecmd(cmdBuf, 8000);
    Delay_ms(2000);
    OLED_ShowString(2, 1, "WiFi OK         ");

    ESP8266_Sendcmd((uint8_t*)"AT+MQTTUSERCFG=0,1,\"stm32\",\"\",\"\",0,0,\"\"");
    ESP8266_Receivecmd(cmdBuf, 2000);
    ESP8266_Sendcmd((uint8_t*)"AT+MQTTCONN=0,\"broker.emqx.io\",1883,0");
    ack = ESP8266_Receivecmd(cmdBuf, 8000);
    OLED_ShowString(3, 1, ack ? "MQTT OK         " : "MQTT ERR        ");

    Delay_ms(15000);

    VS_Init();
    W25Q64_Init();
    DS3231_Init();

    freertos_start();
    while (1);
}
