/**
 ******************************************************************************
 * @file    main.c
 * @author  MCU Application Team
 * @brief   Main program body
 ******************************************************************************
 * @attention
 *
 * <h2><center>&copy; Copyright (c) 2023 Puya Semiconductor Co.
 * All rights reserved.</center></h2>
 *
 * This software component is licensed by Puya under BSD 3-Clause license,
 * the "License"; You may not use this file except in compliance with the
 * License. You may obtain a copy of the License at:
 *                        opensource.org/licenses/BSD-3-Clause
 *
 ******************************************************************************
 * @attention
 *
 * <h2><center>&copy; Copyright (c) 2016 STMicroelectronics.
 * All rights reserved.</center></h2>
 *
 * This software component is licensed by ST under BSD 3-Clause license,
 * the "License"; You may not use this file except in compliance with the
 * License. You may obtain a copy of the License at:
 *                        opensource.org/licenses/BSD-3-Clause
 *
 ******************************************************************************
 */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "ltx_log.h"
#include "ltx_app.h"

#include "app_cmd.h"
#include "app_btn.h"
#include "app_display_init.h"

#include "ctx.h"
#include "ltx.h"

/* Private define ------------------------------------------------------------*/
/* LSI / 32 is nominally 1.024 kHz, so a full 16-bit count spans about 64 seconds. */
#define LPTIM_TICK_PERIOD       0xFFFFU
#define LPTIM_TICK_CLOCK_HZ     (LSI_VALUE / 32U)
#define LPTIM_TICK_PERIOD_MS    (((LPTIM_TICK_PERIOD + 1U) * 1000U) / LPTIM_TICK_CLOCK_HZ)

/* Private variables ---------------------------------------------------------*/
SPI_HandleTypeDef hspi1_handler;
DMA_HandleTypeDef hdmaCh1_handler;

RTC_HandleTypeDef hrtc_handler;


LPTIM_HandleTypeDef hlptim_handler = {0};

extern __IO uint32_t uwTick;

static volatile uint8_t lptim_tick_ready;

// 屏幕同步信号
struct ltx_Topic_stu topic_te = _LTX_TOPIC_DEAFULT_CONFIG();
// 按键 b
struct ltx_Topic_stu topic_btn_b = _LTX_TOPIC_DEAFULT_CONFIG();

/* Private user code ---------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
static void sys_clock_init(void);
static void sys_spi1_init(void);
static void sys_rtc_init(void);
static void sys_button_init(void);
static void sys_lptim_init(void);
static void lptim_sync_delay(void);


/**
 * @brief  Main program.
 * @retval int
 */
int main(void)
{

    ctx_mem_pool_init();

    ltx_Log_init();
    LTX_LOG_STR("\n\nSYSTEM START\n\n");

    /* Reset of all peripherals, Initializes the Systick */
    HAL_Init();

    // 外设初始化
    sys_clock_init();
    sys_rtc_init();
    sys_lptim_init(); // lptim 设置为 1ms 自增一次 cnt，通过设置重载值来设置唤醒时间
    sys_spi1_init(); // 2MHz
    // 中断按键初始化
    sys_button_init();

    // 关闭 sysitck，节能
    // 后续由 lptim 计数值接替时间戳
    #if USE_LPTIM == 1
    HAL_SuspendTick();
    #endif

    LTX_LOG_DEBG("RTC source: %d\n", __HAL_RCC_GET_RTC_SOURCE());
    
    // 创建命令处理 app 并运行
    ltx_App_init(&app_cmd);
    ltx_App_resume(&app_cmd);

    // 创建按键检测 app 并运行
    ltx_App_init(&app_btn);
    ltx_App_resume(&app_btn);
    
    // 创建显示屏初始化 app 并运行
    ltx_App_init(&app_disp_init);
    ltx_App_resume(&app_disp_init);

    // 启动调度器
    LTX_LOG_INFO("Start scheduler...\n");
    ltx_Sys_scheduler(0);

    // 后续代码不被执行
    while (1){
    }
}

/**
 * @brief  System clock configuration function
 * @param  None
 * @retval None
 */
static void sys_clock_init(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /* Oscillator configuration */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE | RCC_OSCILLATORTYPE_HSI | RCC_OSCILLATORTYPE_LSI | RCC_OSCILLATORTYPE_LSE; /* Select oscillators HSE, HSI, LSI, LSE */
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;                                                                                              /* Enable HSI */
    RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;                                                                                              /* HSI not divided */
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_8MHz;                                                                     /* Configure HSI clock as 24MHz */
    RCC_OscInitStruct.HSEState = RCC_HSE_OFF;                                                                                             /* Disable HSE */
    /*RCC_OscInitStruct.HSEFreq = RCC_HSE_16_32MHz;*/
    RCC_OscInitStruct.LSIState = RCC_LSI_OFF; /* Disable LSI */
    RCC_OscInitStruct.LSEState = RCC_LSE_OFF;
    RCC_OscInitStruct.LSEDriver = RCC_LSEDRIVE_MEDIUM;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_OFF; /* Disable PLL */
    /*RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;*/
    /* Configure oscillators */
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        APP_ErrorHandler();
    }

    /* Clock source configuration */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1; /* Select clock types HCLK, SYSCLK, PCLK1 */
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;                                         /* Select HSI as system clock */
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;                                             /* AHB  clock not divided */
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;                                              /* APB  clock not divided */
    /* Configure clock source */
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
    {
        APP_ErrorHandler();
    }
}

static void sys_lptim_init(void)
{
    RCC_OscInitTypeDef OscInitStruct = {0};
    RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

    OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSI;
    OscInitStruct.LSIState = RCC_LSI_ON;
    OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
    if (HAL_RCC_OscConfig(&OscInitStruct) != HAL_OK)
    {
        APP_ErrorHandler();
    }

    PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_LPTIM;
    PeriphClkInitStruct.LptimClockSelection = RCC_LPTIMCLKSOURCE_LSI;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
    {
        APP_ErrorHandler();
    }

    if ((__HAL_RCC_GET_FLAG(RCC_FLAG_LSIRDY) == RESET) ||
        (__HAL_RCC_GET_LPTIM_SOURCE() != RCC_LPTIMCLKSOURCE_LSI))
    {
        APP_ErrorHandler();
    }

    __HAL_RCC_LPTIM_CLK_ENABLE();

    hlptim_handler.Instance = LPTIM;
    hlptim_handler.Init.Prescaler = LPTIM_PRESCALER_DIV32;
    hlptim_handler.Init.UpdateMode = LPTIM_UPDATE_IMMEDIATE;
    if (HAL_LPTIM_Init(&hlptim_handler) != HAL_OK)
    {
        APP_ErrorHandler();
    }

    CLEAR_BIT(LPTIM->CR, LPTIM_CR_RSTARE);
    __HAL_LPTIM_CLEAR_FLAG(&hlptim_handler, LPTIM_FLAG_ARRM);
    HAL_NVIC_SetPriority(LPTIM1_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(LPTIM1_IRQn);

    __HAL_LPTIM_ENABLE_IT(&hlptim_handler, LPTIM_IT_ARRM);
    __HAL_LPTIM_ENABLE(&hlptim_handler);
    __HAL_LPTIM_AUTORELOAD_SET(&hlptim_handler, LPTIM_TICK_PERIOD);
    lptim_sync_delay();
    __HAL_LPTIM_START_SINGLE(&hlptim_handler);

    lptim_tick_ready = 1U;
}

static void lptim_sync_delay(void)
{
    volatile uint32_t delay = SystemCoreClock / 4000U;

    while (delay-- > 0U)
    {
        __NOP();
    }
}

void HAL_LPTIM_AutoReloadMatchCallback(LPTIM_HandleTypeDef *hlptim)
{
    if (hlptim->Instance != LPTIM)
    {
        return;
    }

    // 如果重载值为 0xffff，那么清零计数值
    // 不是 0xffff，则为 tickless 设置的唤醒值
    if ((HAL_LPTIM_ReadAutoReload(hlptim) == LPTIM_TICK_PERIOD) && (HAL_LPTIM_ReadCounter(hlptim) == LPTIM_TICK_PERIOD))
    {
        __HAL_LPTIM_RESET_COUNTER_AFTERREAD(hlptim);
        (void)HAL_LPTIM_ReadCounter(hlptim);
        CLEAR_BIT(hlptim->Instance->CR, LPTIM_CR_RSTARE);
    }

    // 设置重载值为 0xffff
    __HAL_LPTIM_AUTORELOAD_SET(hlptim, LPTIM_TICK_PERIOD);
    lptim_sync_delay();
    __HAL_LPTIM_START_SINGLE(hlptim);
}

static void sys_rtc_init(void){
    /* RTC initialization */
    hrtc_handler.Instance = RTC;                         /* Select RTC */
    hrtc_handler.Init.AsynchPrediv = RTC_AUTO_1_SECOND;  /* RTC asynchronous prescaler calculated automatically for one second time base */
    hrtc_handler.Init.OutPut = RTC_OUTPUTSOURCE_NONE;    /* No output on the TAMPER pin */
    if (HAL_RTC_Init(&hrtc_handler) != HAL_OK){
        while(1){
            LTX_LOG_ERRO("RTC init Failed!\n");
            HAL_Delay(1000);
        }
    }
}

static void sys_spi1_init(void){
    /*Deinitialize SPI configuration*/
    hspi1_handler.Instance = SPI1;                                  /* SPI1 */
    hspi1_handler.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4; /* Prescaler: 4 */
    // hspi1_handler.Init.Direction = SPI_DIRECTION_2LINES;
    // hspi1_handler.Init.CLKPolarity = SPI_POLARITY_HIGH;
    // hspi1_handler.Init.CLKPhase = SPI_PHASE_2EDGE;
    hspi1_handler.Init.Direction = SPI_DIRECTION_1LINE;
    hspi1_handler.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspi1_handler.Init.CLKPhase = SPI_PHASE_1EDGE;
    hspi1_handler.Init.DataSize = SPI_DATASIZE_8BIT;                /* SPI data size: 8-bit */
    hspi1_handler.Init.FirstBit = SPI_FIRSTBIT_MSB;                 /* MSB transmitted first */
    hspi1_handler.Init.NSS = SPI_NSS_SOFT;                          /* NSS hardware output mode */
    hspi1_handler.Init.Mode = SPI_MODE_MASTER;                      /* Configured as master */
    if (HAL_SPI_DeInit(&hspi1_handler) != HAL_OK)
    {
        APP_ErrorHandler();
    }

    /* SPI initialization */
    if (HAL_SPI_Init(&hspi1_handler) != HAL_OK)
    {
        APP_ErrorHandler();
    }
}


static void sys_button_init(void){

    __HAL_RCC_GPIOB_CLK_ENABLE();  /* Enable GPIOB clock */
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = GPIO_PIN_2;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_6;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    // /* Enable EXTI interrupt */
    // HAL_NVIC_EnableIRQ(EXTI2_3_IRQn);
    // /* Configure interrupt priority */
    // HAL_NVIC_SetPriority(EXTI2_3_IRQn, 0, 0);

    /* Enable EXTI interrupt */
    HAL_NVIC_EnableIRQ(EXTI4_15_IRQn);
    /* Configure interrupt priority */
    HAL_NVIC_SetPriority(EXTI4_15_IRQn, 1, 0);
}


/**
 * @brief  This function is executed in case of error occurrence.
 * @param  None
 * @retval None
 */
void APP_ErrorHandler(void)
{
    /* Infinite loop */
    while (1){
        LTX_LOG_ERRO("\n\nSYSTEM ERROR\n\n");

        HAL_Delay(1000);
    }
}

uint32_t HAL_GetTick(void){
    #if USE_LPTIM == 1
    if (lptim_tick_ready == 0U)
    {
        return uwTick;
    }

    return HAL_LPTIM_ReadCounter(&hlptim_handler);
    #else
    return uwTick;
    #endif
}

#ifdef USE_FULL_ASSERT
/**
 * @brief  Reports the name of the source file and the source line number
 *         where the assert_param error has occurred.
 * @param  file: pointer to the source file name
 * @param  line: assert_param error line source number
 * @retval None
 */
void assert_failed(uint8_t *file, uint32_t line)
{
    /* User can add his own implementation to report the file name and line number,
       for example: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
    /* Infinite loop */
    while (1)
    {
    }
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT Puya *****END OF FILE******************/
