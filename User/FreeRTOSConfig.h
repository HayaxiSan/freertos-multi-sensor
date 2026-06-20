#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

// 基础配置
#define configUSE_PREEMPTION                1   // 抢占式调度
#define configUSE_TIME_SLICING              1   // 同优先级时间片轮转
#define configUSE_IDLE_HOOK                 0
#define configUSE_TICK_HOOK                 0
#define configUSE_16_BIT_TICKS              0
#define configCPU_CLOCK_HZ                  (72000000UL)  // STM32F103 主频
#define configTICK_RATE_HZ                  (1000)        // 1ms 一个 tick
#define configMAX_PRIORITIES                5             // 优先级数量
#define configMINIMAL_STACK_SIZE            128           // 最小任务栈（字）
#define configTOTAL_HEAP_SIZE               (10 * 1024)   // 堆大小（F103C8 只有 20KB RAM）
#define configMAX_TASK_NAME_LEN             16

// 包含的 API 函数
#define INCLUDE_vTaskDelete                 1
#define INCLUDE_vTaskSuspend                1
#define INCLUDE_vTaskDelayUntil             1
#define INCLUDE_vTaskDelay                  1
#define INCLUDE_uxTaskGetStackHighWaterMark 1
#define INCLUDE_xTaskGetSchedulerState      1
#define INCLUDE_vTaskPrioritySet            1

// 调试用
#define configUSE_TRACE_FACILITY            1
#define configUSE_STATS_FORMATTING_FUNCTIONS 1

// 软件定时器（可选，先关掉也行）
#define configUSE_TIMERS                    0

// Cortex-M3 中断配置
#define configKERNEL_INTERRUPT_PRIORITY         255
#define configMAX_SYSCALL_INTERRUPT_PRIORITY    80
#define configLIBRARY_KERNEL_INTERRUPT_PRIORITY 15

// 中断向量映射（关键！）
#define xPortPendSVHandler      PendSV_Handler
#define vPortSVCHandler         SVC_Handler
#define xPortSysTickHandler     SysTick_Handler

// 低功耗 tickless（先关闭，后续学到再用）
#define configUSE_TICKLESS_IDLE             0

#endif
