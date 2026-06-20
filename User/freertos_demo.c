/* ==================== 头文件 ==================== */
#include "freertos_demo.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "LED.h"
#include "Key.h"
#include "event_groups.h"
#include "timers.h"
#include "OLED.h"
#include "DHT22.h"
#include "HC.h"
#include "DWT_DELAY.h"
#include "VS.h"
#include "UA.h"
#include <string.h>
#include <stdio.h>
#include "W25Q64.h"
#include "ESP8266.h"

/* ==================== 报警阈值和当前扇区地址和读取扇区数据全局变量 ==================== */
int16_t alarm_temp = 350;    // 默认35.0℃
uint16_t alarm_humi = 800;   // 默认80.0%
uint16_t alarm_dist = 20;    // 默认50cm
uint32_t g_write_addr = 0;
uint8_t w_data[10];

/* ==================== 当前时间存放变量 ==================== */
uint8_t year;
uint8_t month; 
uint8_t day;
uint8_t hour;
uint8_t minute;
uint8_t second;


/* ==================== 传感器数据结构体 ==================== */
typedef struct {
    int16_t temp;                                                     //温度 ×10（如 282 = 28.2℃）
    uint16_t humi;                                                    //湿度 ×10（如 725 = 72.5%）
    uint16_t dist;                                                    //距离 cm
    uint32_t runtime;                                                 //系统运行秒数
    uint8_t  month;                                                   //月
    uint8_t  day;                                                     //日
    uint8_t  hour;                                                    //时
    uint8_t  minute;                                                  //分
    uint16_t stack;                                                   //最小栈余量（字）
    uint8_t  queue_msgs;                                              //队列中消息数
} SensorData_t;

SensorData_t g_sensor;                                            //全局传感器数据，task1更新，task4直接读
SensorData_t w_sensor;                                            //全局传感器数据，task1更新，W25Q64直接读
uint8_t g_alarm = 0;                                              //报警标志，task3更新，task5发布
/* ==================== 队列与事件标志组句柄 ==================== */
QueueHandle_t xQueueSensor;                                           //传感器数据队列句柄（5槽，每槽存一个SensorData_t）

#define BIT_PAGE1   (1 << 0)                                           //温湿度页事件位
#define BIT_PAGE2   (1 << 1)                                           //距离页事件位
#define BIT_PAGE3   (1 << 2)                                           //系统信息页事件位
#define BIT_LOCK    (1 << 3)                                           //锁定页面事件位
EventGroupHandle_t xPageEvent;                                         //页面切换事件标志组句柄

/* ==================== 任务预创建 ==================== */
/*start_task 初始任务创建*/
#define START_TASK_STACK 128                   //任务栈大小
#define START_TASK_PRIORITY 1                  //任务优先级
TaskHandle_t start_task_handle;                //任务句柄
void start_task(void *pvParameters);

/*task1 传感器采集任务创建*/
#define TASK1_STACK 512                        //任务栈大小
#define TASK1_PRIORITY 4                       //任务优先级
TaskHandle_t task1_handle;                     //任务句柄
void task1(void *pvParameters);

/*task2 红外解码任务创建*/
#define TASK2_STACK 256                        //任务栈大小
#define TASK2_PRIORITY 2                       //任务优先级
TaskHandle_t task2_handle;                     //任务句柄
void task2(void *pvParameters);

/*task3 OLED显示+报警任务创建*/
#define TASK3_STACK 256                        //任务栈大小
#define TASK3_PRIORITY 3                       //任务优先级
TaskHandle_t task3_handle;                     //任务句柄
void task3(void *pvParameters);

/*task4 串口命令行*/
#define TASK4_STACK 256                        //任务栈大小
#define TASK4_PRIORITY 1                       //任务优先级（最低，不抢显示）
TaskHandle_t task4_handle;                     //任务句柄
void task4(void *pvParameters);

/*task5 WiFi+MQTT上报任务*/
#define TASK5_STACK 512                        //任务栈大小
#define TASK5_PRIORITY 1                       //任务优先级
TaskHandle_t task5_handle;                     //任务句柄
void task5(void *pvParameters);

/* ==================== FreeRTOS 入口函数 ==================== */
void freertos_start(void)
{
	xTaskCreate((TaskFunction_t)start_task,                 //任务函数
		          (char *)"start_task",                       //任务名称
	            (configSTACK_DEPTH_TYPE)START_TASK_STACK,   //任务栈大小
	          	(void *)NULL,                               //不传参
	            (UBaseType_t)START_TASK_PRIORITY,           //任务优先级
	            (TaskHandle_t *)&start_task_handle);        //任务句柄

	vTaskStartScheduler();                                  // 启动调度器，永不返回
}

/* ==================== 初始任务运行（创建其他任务） ==================== */
void start_task(void *pvParameters)
{
	taskENTER_CRITICAL();                                   //进入临界区

	/*创建传感器数据队列*/
	xQueueSensor = xQueueCreate(5, sizeof(SensorData_t));   //创建队列，5槽，每槽存一个SensorData_t

	/*创建页面切换事件标志组*/
	xPageEvent = xEventGroupCreate();                       //创建页面切换事件标志组

	/*创建task1*/
    xTaskCreate((TaskFunction_t)task1,                      //任务函数
		            (char *)"task1",                          //任务名称
	              (configSTACK_DEPTH_TYPE)TASK1_STACK,      //任务栈大小
	             	(void *)NULL,                             //不传参
	              (UBaseType_t)TASK1_PRIORITY,              //任务优先级
	              (TaskHandle_t *)&task1_handle);           //任务句柄

	/*创建task2*/
    xTaskCreate((TaskFunction_t)task2,                      //任务函数
		            (char *)"task2",                          //任务名称
	              (configSTACK_DEPTH_TYPE)TASK2_STACK,      //任务栈大小
	             	(void *)NULL,                             //不传参
	              (UBaseType_t)TASK2_PRIORITY,              //任务优先级
	              (TaskHandle_t *)&task2_handle);           //任务句柄

	/*创建task3*/
    xTaskCreate((TaskFunction_t)task3,                      //任务函数
		            (char *)"task3",                          //任务名称
	              (configSTACK_DEPTH_TYPE)TASK3_STACK,      //任务栈大小
	             	(void *)NULL,                             //不传参
	              (UBaseType_t)TASK3_PRIORITY,              //任务优先级
	              (TaskHandle_t *)&task3_handle);           //任务句柄

    /*创建task4*/
    xTaskCreate((TaskFunction_t)task4,                      //任务函数
		            (char *)"task4",                          //任务名称
	              (configSTACK_DEPTH_TYPE)TASK4_STACK,      //任务栈大小
	             	(void *)NULL,                             //不传参
	              (UBaseType_t)TASK4_PRIORITY,              //任务优先级
	              (TaskHandle_t *)&task4_handle);           //任务句柄

	    /*创建task5*/
    xTaskCreate((TaskFunction_t)task5,                      //任务函数
                  (char *)"task5",                          //任务名称
                (configSTACK_DEPTH_TYPE)TASK5_STACK,      //任务栈大小
                (void *)NULL,                             //不传参
                (UBaseType_t)TASK5_PRIORITY,              //任务优先级
                (TaskHandle_t *)&task5_handle);           //任务句柄

    taskEXIT_CRITICAL();                                    //退出临界区
	vTaskDelete(NULL);                                      //删除自己
}

/* ==================== 任务1运行 ==================== */
//任务目标：每2秒采集DHT22+HC-SR04+系统信息，通过队列发送给task3，并且每5分钟保存一次数据到w25q64
void task1(void *pvParameters)
{
    SensorData_t sensor;
    int8_t res;
    int16_t dht[2];
    uint16_t dist;
    static uint8_t save_cnt = 0;

    while(1)
    {
        /*采集DHT22温湿度*/
        res = DHT22_data(dht);
        if (res == 0)
        {
            sensor.temp = dht[1];                                 //温度 ×10
            sensor.humi = dht[0];                                 //湿度 ×10
        }
        else
        {
            sensor.temp = 0;
            sensor.humi = 0;
        }

        /*采集HC-SR04距离*/
        dist = HC_SR04_data();
        sensor.dist = dist;

        /*采集当前时间*/
        DS3231_ReadTime(&year,&month,&day,&hour,&minute,&second);
        sensor.month = month;                                         //月
        sensor.day   = day;                                           //日
        sensor.hour  = hour;                                          //时
        sensor.minute = minute;                                       //分

        /*采集系统信息*/
        sensor.runtime = xTaskGetTickCount() / configTICK_RATE_HZ; //运行秒数
        sensor.stack   = uxTaskGetStackHighWaterMark(NULL);        //自身栈余量（传NULL=当前任务）
        sensor.queue_msgs = uxQueueMessagesWaiting(xQueueSensor);   //队列中消息数

        xQueueOverwrite(xQueueSensor, &sensor);                   //覆盖写入队列
        g_sensor = sensor;                                        //同步到全局变量，供task4读取
        w_sensor = sensor;                                        //同步到全局变量，供W25Q64读取

        save_cnt++;
        if (save_cnt >= 150)           // 150 × 2秒 = 5分钟
        {
            save_cnt = 0;
            Storage_Save(w_sensor.temp, w_sensor.humi, w_sensor.dist,  w_sensor.month, w_sensor.day, w_sensor.hour, w_sensor.minute);
        }

        vTaskDelay(pdMS_TO_TICKS(2000));                          //2秒采集一次
    }
}

/* ==================== 任务2运行 ==================== */
//任务目标：等待红外中断通知，解码后通过事件标志组切换OLED页面
//按键映射：1→温湿度页  2→距离页  3→系统页  OK→锁定/解锁切换
void task2(void *pvParameters)
{
    uint32_t data[4];
    uint8_t cmd;

    while(1)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);                  //等ISR发通知

        cmd = 0;
        if (VS_data(data) == 0) cmd = data[2];

        if (cmd == 32)                                            //按键1→温湿度页
        {
            xEventGroupSetBits(xPageEvent, BIT_PAGE1);
        }
        else if (cmd == 160)                                      //按键2→距离页
        {
            xEventGroupSetBits(xPageEvent, BIT_PAGE2);
        }
        else if (cmd == 170)                                      //按键3→系统信息页
        {
            xEventGroupSetBits(xPageEvent, BIT_PAGE3);
        }
        else if (cmd == 232)                                      //按键OK→锁定切换
        {
            xEventGroupSetBits(xPageEvent, BIT_LOCK);             //发送锁定事件（task3里toggle）
        }

        if (cmd) printf("Cmd:%d\r\n", cmd);

        EXTI->IMR |= EXTI_Line0;                                   //重新开门
    }
}

/* ==================== 任务3运行 ==================== */
//任务目标：从队列接收数据，OLED三页显示+蜂鸣器报警+锁定控制
void task3(void *pvParameters)
{
    uint8_t locked = 0;                                           //锁定状态 0=轮播 1=锁定
    uint8_t auto_cnt = 0;                                         //轮播计时器
    SensorData_t sensor;
    EventBits_t bits;
    uint8_t page = 0;

    while(1)
    {
        if (xQueueReceive(xQueueSensor, &sensor, pdMS_TO_TICKS(1000)) == pdPASS)
        {
            /*报警：温度>35℃ 或 湿度>80% 或 距离<50cm*/
            if (sensor.temp > alarm_temp || sensor.humi > alarm_humi || (sensor.dist > 0 && sensor.dist < alarm_dist))
            {
                GPIO_ResetBits(GPIOA, GPIO_Pin_1);               //蜂鸣器响
                vTaskDelay(pdMS_TO_TICKS(500));
                GPIO_SetBits(GPIOA, GPIO_Pin_1);                 //蜂鸣器停
                vTaskDelay(pdMS_TO_TICKS(500));
                g_alarm = 1;
            }
            else
            {
                g_alarm = 0;
            }
        }

        bits = xEventGroupWaitBits(xPageEvent,
                                    BIT_PAGE1 | BIT_PAGE2 | BIT_PAGE3 | BIT_LOCK,
                                    pdTRUE, pdFALSE, 0);

        if (bits & BIT_LOCK)                                      //OK键：锁定切换
        {
            locked = !locked;                                     //每次按OK取反
        }
        if (bits & BIT_PAGE1) { page = 0; auto_cnt = 0; }
        if (bits & BIT_PAGE2) { page = 1; auto_cnt = 0; }
        if (bits & BIT_PAGE3) { page = 2; auto_cnt = 0; }

        /*自动轮播*/
        if (locked == 0)
        {
            auto_cnt++;
            if (auto_cnt >= 10) { page = (page + 1) % 3; auto_cnt = 0; }
        }

        OLED_Clear();

        if (locked) OLED_ShowString(4, 1, "[Locked]");
        else        OLED_ShowString(4, 1, "[Unlock]");

        if (page == 0)                                            //温湿度页
        {
            OLED_ShowString(1, 1, sensor.humi || sensor.temp ? "DHT22 OK       " : "DHT22 No Data  ");
            OLED_ShowString(2, 1, "Temp:");
            OLED_ShowNum(2, 6, sensor.temp / 10, 2);
            OLED_ShowString(2, 8, ".");
            OLED_ShowNum(2, 9, sensor.temp % 10, 1);
            OLED_ShowString(2, 10, " C  ");
            OLED_ShowString(3, 1, "Humi:");
            OLED_ShowNum(3, 6, sensor.humi / 10, 2);
            OLED_ShowString(3, 8, ".");
            OLED_ShowNum(3, 9, sensor.humi % 10, 1);
            OLED_ShowString(3, 10, " %  ");
        }
        else if (page == 1)                                       //距离页
        {
            if (sensor.dist == 0)      OLED_ShowString(1, 1, "HC No Data     ");
            else if (sensor.dist == 61000) OLED_ShowString(1, 1, "HC No Resp    ");
            else if (sensor.dist == 62000) OLED_ShowString(1, 1, "HC OverRange  ");
            else {
                OLED_ShowString(1, 1, "HC OK         ");
                OLED_ShowNum(2, 1, sensor.dist, 4);
                OLED_ShowString(2, 6, "cm  ");
            }
        }
        else                                                      //系统信息页
        {
            OLED_ShowString(1, 1, "=== System Info ===");
            OLED_ShowString(2, 1, "Run:");
            OLED_ShowNum(2, 5, sensor.runtime, 5);
            OLED_ShowString(2, 11, "s");
            OLED_ShowString(3, 1, "Stk:");
            OLED_ShowNum(3, 5, sensor.stack, 4);
            OLED_ShowString(3, 10, "wd");
            OLED_ShowString(4, 1, "Time:");
            OLED_ShowNum(4, 6, sensor.month, 2);                    //月
            OLED_ShowString(4, 8, "/");
            OLED_ShowNum(4, 9, sensor.day, 2);                      //日
            OLED_ShowString(4, 11, " ");
            OLED_ShowNum(4, 12, sensor.hour, 2);                    //时
            OLED_ShowString(4, 14, ":");
            OLED_ShowNum(4, 15, sensor.minute, 2);                  //分
        }

        vTaskDelay(50);

    }
}

/* ==================== 任务4运行 ==================== */
//任务目标：轮询串口收字符→解析命令→执行回复
/*命令列表：
  help         → 打印所有命令
  status       → 打印当前温湿度、距离
  temp 38      → 设温度报警阈值 38℃
  humid 85     → 设湿度阈值 85%
  dist 30      → 设距离阈值 30cm
  page 1/2/3   → 强制切换OLED页面
  info         → 打印任务栈余量*/
void task4(void *pvParameters)
{
    uint8_t idx = 0;                                                //命令缓冲指针
    uint8_t ch;                                                     //接收字符
    char    cmd[32];                                                //命令字符串
    int     val;                                                    //数值参数
    SensorData_t sensor;                                            //传感器数据
    uint16_t cnt;                                                   //轮询计数器

    while(1)
    {
        sensor = g_sensor;                                        //直接读全局数据，不抢队列

        /*高速轮询串口，每1000次让出CPU*/
        cnt = 0;
        while (cnt < 1000)
        {
            if (USART_GetFlagStatus(USART1, USART_FLAG_RXNE) == SET)//有数据到达
            {
                ch = USART_ReceiveData(USART1);                     //读取字符

                if (ch == '\r')                                     //回车→命令结束
                {
                    cmd[idx] = '\0';                                //字符串收尾
                    idx = 0;                                        //指针归零

                    /*===== 解析命令 =====*/
                    if (strcmp(cmd, "help") == 0)                   //打印帮助
                    {
                        printf("status       → 打印当前温湿度、距离 \r\n");
                        printf("temp 38      → 设温度报警阈值 38℃ \r\n");
                        printf("humid 85     → 设湿度阈值 85% \r\n");
                        printf("dist 30      → 设距离阈值 30cm \r\n");
                        printf("page 1/2/3   → 强制切换OLED页面 \r\n");
                        printf("info         → 打印任务栈余量 \r\n");
                    }
                    else if (strcmp(cmd, "status") == 0)            //查询状态
                    {
                        printf("Temp:%d.%d C\r\n", sensor.temp / 10, sensor.temp % 10);
                        printf("Humi:%d.%d %%\r\n", sensor.humi / 10, sensor.humi % 10);
                        printf("Dist:%d cm\r\n", sensor.dist);
                    }
                    else if (sscanf(cmd, "temp %d", &val) == 1)     //改温度阈值
                    {
                        alarm_temp = val * 10;                      //转内部×10格式
                        printf("温度阈值=%d C\r\n", val);
                    }
                    else if (sscanf(cmd, "humid %d", &val) == 1)    //改湿度阈值
                    {
                        alarm_humi = val * 10;
                        printf("湿度阈值=%d %%\r\n", val);
                    }
                    else if (sscanf(cmd, "dist %d", &val) == 1)     //改距离阈值
                    {
                        alarm_dist = val;
                        printf("距离阈值=%d cm\r\n", val);
                    }
                    else if (strcmp(cmd, "page 1") == 0)            //切温湿度页
                    {
                        xEventGroupSetBits(xPageEvent, BIT_PAGE1);
                        printf("->温湿度页\r\n");
                    }
                    else if (strcmp(cmd, "page 2") == 0)            //切距离页
                    {
                        xEventGroupSetBits(xPageEvent, BIT_PAGE2);
                        printf("->距离页\r\n");
                    }
                    else if (strcmp(cmd, "page 3") == 0)            //切系统信息页
                    {
                        xEventGroupSetBits(xPageEvent, BIT_PAGE3);
                        printf("->系统信息页\r\n");
                    }
                    else if (sscanf(cmd, "log %d", &val) == 1)      //读历史记录
                    {
                        Storage_Read((uint8_t)val);
                    }
                    else if (strcmp(cmd, "info") == 0)              //打印任务信息
                    {
                        printf("T1 %d %d T2 %d %d T3 %d %d T4 %d %d\r\n",
                               TASK1_PRIORITY, uxTaskGetStackHighWaterMark(task1_handle),
                               TASK2_PRIORITY, uxTaskGetStackHighWaterMark(task2_handle),
                               TASK3_PRIORITY, uxTaskGetStackHighWaterMark(task3_handle),
                               TASK4_PRIORITY, uxTaskGetStackHighWaterMark(task4_handle));
                    }
                    else                                            //未知命令
                    {
                        printf("? %s\r\n", cmd);
                    }
                }
                else if (ch == '\n') {}                              //丢弃\n（串口助手发\r\n）
                else if (idx < 31) cmd[idx++] = ch;                  //普通字符存入缓冲
            }
            cnt++;
        }
        taskYIELD();                                                //让出CPU给其他任务
    }
}

/* ==================== 任务5运行 ==================== */
void task5(void *pvParameters)
{
    char cmdBuf[128];
    uint8_t ack;

    while(1)
    {
        vTaskPrioritySet(NULL, 3);
        sprintf(cmdBuf, "AT+MQTTPUB=0,\"sensor/data\",\"{\\\"temp\\\":%d.%d}\",0,0",
                g_sensor.temp/10, g_sensor.temp%10);
        ESP8266_Sendcmd((uint8_t*)cmdBuf);
        ESP8266_Receivecmd(cmdBuf, 1000);

        sprintf(cmdBuf, "AT+MQTTPUB=0,\"sensor/data\",\"{\\\"humi\\\":%d.%d}\",0,0",
                g_sensor.humi/10, g_sensor.humi%10);
        ESP8266_Sendcmd((uint8_t*)cmdBuf);
        ESP8266_Receivecmd(cmdBuf, 2000);

        if (strstr(cmdBuf, "ERROR"))
        {
            vTaskPrioritySet(NULL, 1);

            vTaskSuspend(task3_handle);
            OLED_Clear();
            OLED_ShowString(1, 1, "Reconnect...");

            ESP8266_Sendcmd((uint8_t*)"AT+RST");
            vTaskDelay(pdMS_TO_TICKS(3000));

            ESP8266_Sendcmd((uint8_t*)"ATE0");
            vTaskDelay(pdMS_TO_TICKS(500));
            ESP8266_Sendcmd((uint8_t*)"AT+CWMODE=1");
            vTaskDelay(pdMS_TO_TICKS(500));

            ESP8266_Sendcmd((uint8_t*)"AT+CWJAP=\"1234\",\"12345678\"");
            ESP8266_Receivecmd(cmdBuf, 8000);
            vTaskDelay(pdMS_TO_TICKS(2000));
            OLED_ShowString(2, 1, "WiFi OK         ");

            ESP8266_Sendcmd((uint8_t*)"AT+MQTTUSERCFG=0,1,\"stm32\",\"\",\"\",0,0,\"\"");
            ESP8266_Receivecmd(cmdBuf, 2000);
            ESP8266_Sendcmd((uint8_t*)"AT+MQTTCONN=0,\"broker.emqx.io\",1883,0");
            ack = ESP8266_Receivecmd(cmdBuf, 8000);
            OLED_ShowString(3, 1, ack ? "MQTT OK         " : "MQTT ERR        ");

            vTaskDelay(pdMS_TO_TICKS(3000));
            vTaskResume(task3_handle);
            continue;
        }

        sprintf(cmdBuf, "AT+MQTTPUB=0,\"sensor/data\",\"{\\\"dist\\\":%d}\",0,0", g_sensor.dist);
        ESP8266_Sendcmd((uint8_t*)cmdBuf);
        ESP8266_Receivecmd(cmdBuf, 1000);

        sprintf(cmdBuf, "AT+MQTTPUB=0,\"sensor/data\",\"{\\\"alarm\\\":%d}\",0,0", g_alarm);
        ESP8266_Sendcmd((uint8_t*)cmdBuf);
        ESP8266_Receivecmd(cmdBuf, 1000);
        vTaskPrioritySet(NULL, 1);

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
