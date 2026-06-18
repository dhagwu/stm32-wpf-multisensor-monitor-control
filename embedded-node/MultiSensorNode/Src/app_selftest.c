#include "app_selftest.h"

#include "protocol.h"

#include "bsp_led.h"
#include "bsp_buzzer.h"
#include "bsp_adc.h"

#include "drv_ds18b20.h"
#include "drv_mpu6050.h"

#include "stm32f1xx_hal.h"
#include "app_config.h"

#include <string.h>


typedef enum
{
    SELFTEST_STEP_IDLE = 0,

    SELFTEST_STEP_GREEN_ON,
    SELFTEST_STEP_GREEN_OFF,

    SELFTEST_STEP_YELLOW_ON,
    SELFTEST_STEP_YELLOW_OFF,

    SELFTEST_STEP_RED_ON,
    SELFTEST_STEP_RED_OFF,

    SELFTEST_STEP_HEARTBEAT_ON,
    SELFTEST_STEP_HEARTBEAT_OFF,

    SELFTEST_STEP_BUZZER_ON,
    SELFTEST_STEP_BUZZER_OFF,

    SELFTEST_STEP_SENSOR_CHECK,

    SELFTEST_STEP_FINISHED
} SelfTestStep;


static SelfTestStep s_step = SELFTEST_STEP_IDLE;

static bool s_running = false;
static bool s_finished = false;

static uint32_t s_step_start_ms = 0U;

static bool s_led_ok = true;
static bool s_buzzer_ok = true;

static SelfTestResult s_result;


static void AppSelfTest_ResetResult(void)
{
    memset(&s_result, 0, sizeof(s_result));

    s_result.led_ok = 0U;
    s_result.buzzer_ok = 0U;
    s_result.adc_ok = 0U;
    s_result.ds18b20_ok = 0U;
    s_result.mpu6050_ok = 0U;
    s_result.uart_ok = 0U;
    s_result.result_mask = 0U;
}


static void AppSelfTest_EnterStep(SelfTestStep step)
{
    s_step = step;
    s_step_start_ms = HAL_GetTick();

    switch (step)
    {
        case SELFTEST_STEP_GREEN_ON:
            if (BSP_LED_SetState(LED_CHANNEL_GREEN, LED_STATE_ON) != APP_OK)
            {
                s_led_ok = false;
            }
            break;

        case SELFTEST_STEP_GREEN_OFF:
            if (BSP_LED_SetState(LED_CHANNEL_GREEN, LED_STATE_OFF) != APP_OK)
            {
                s_led_ok = false;
            }
            break;

        case SELFTEST_STEP_YELLOW_ON:
            if (BSP_LED_SetState(LED_CHANNEL_YELLOW, LED_STATE_ON) != APP_OK)
            {
                s_led_ok = false;
            }
            break;

        case SELFTEST_STEP_YELLOW_OFF:
            if (BSP_LED_SetState(LED_CHANNEL_YELLOW, LED_STATE_OFF) != APP_OK)
            {
                s_led_ok = false;
            }
            break;

        case SELFTEST_STEP_RED_ON:
            if (BSP_LED_SetState(LED_CHANNEL_RED, LED_STATE_ON) != APP_OK)
            {
                s_led_ok = false;
            }
            break;

        case SELFTEST_STEP_RED_OFF:
            if (BSP_LED_SetState(LED_CHANNEL_RED, LED_STATE_OFF) != APP_OK)
            {
                s_led_ok = false;
            }
            break;

        case SELFTEST_STEP_HEARTBEAT_ON:
            if (BSP_LED_SetState(LED_CHANNEL_HEARTBEAT, LED_STATE_ON) != APP_OK)
            {
                s_led_ok = false;
            }
            break;

        case SELFTEST_STEP_HEARTBEAT_OFF:
            if (BSP_LED_SetState(LED_CHANNEL_HEARTBEAT, LED_STATE_OFF) != APP_OK)
            {
                s_led_ok = false;
            }
            break;

        case SELFTEST_STEP_BUZZER_ON:
            BSP_Buzzer_On();
            break;

        case SELFTEST_STEP_BUZZER_OFF:
            BSP_Buzzer_Off();
            break;

        default:
            break;
    }
}


static void AppSelfTest_Finish(void)
{
    BSP_LED_SetState(LED_CHANNEL_GREEN, LED_STATE_OFF);
    BSP_LED_SetState(LED_CHANNEL_YELLOW, LED_STATE_OFF);
    BSP_LED_SetState(LED_CHANNEL_RED, LED_STATE_OFF);
    BSP_LED_SetState(LED_CHANNEL_HEARTBEAT, LED_STATE_OFF);
    BSP_Buzzer_Off();

    s_result.led_ok = s_led_ok ? 1U : 0U;
    s_result.buzzer_ok = s_buzzer_ok ? 1U : 0U;

    if (!s_led_ok)
    {
        s_result.result_mask |= SELFTEST_RESULT_LED_FAIL;
    }

    if (!s_buzzer_ok)
    {
        s_result.result_mask |= SELFTEST_RESULT_BUZZER_FAIL;
    }

    if (BSP_ADC_Sample() == APP_OK)
    {
        s_result.adc_ok = 1U;
    }
    else
    {
        s_result.adc_ok = 0U;
        s_result.result_mask |= SELFTEST_RESULT_ADC_FAIL;
    }

    if (DRV_DS18B20_IsOnline())
    {
        s_result.ds18b20_ok = 1U;
    }
    else
    {
        s_result.ds18b20_ok = 0U;
        s_result.result_mask |= SELFTEST_RESULT_DS18B20_FAIL;
    }

    if (DRV_MPU6050_IsOnline())
    {
        s_result.mpu6050_ok = 1U;
    }
    else
    {
        s_result.mpu6050_ok = 0U;
        s_result.result_mask |= SELFTEST_RESULT_MPU6050_FAIL;
    }

    /*
     * 当前协议层能运行到自检流程，说明 UART 基础通信可用。
     */
    s_result.uart_ok = 1U;

    s_running = false;
    s_finished = true;
    s_step = SELFTEST_STEP_FINISHED;
}


void AppSelfTest_Init(void)
{
    s_step = SELFTEST_STEP_IDLE;

    s_running = false;
    s_finished = false;

    s_step_start_ms = 0U;

    s_led_ok = true;
    s_buzzer_ok = true;

    AppSelfTest_ResetResult();
}


AppResult AppSelfTest_Start(void)
{
    if (s_running)
    {
        return APP_BUSY;
    }

    s_running = true;
    s_finished = false;

    s_led_ok = true;
    s_buzzer_ok = true;

    AppSelfTest_ResetResult();

    AppSelfTest_EnterStep(SELFTEST_STEP_GREEN_ON);

    return APP_OK;
}


void AppSelfTest_Task(void)
{
    if (!s_running)
    {
        return;
    }

    uint32_t now = HAL_GetTick();
    uint32_t elapsed = now - s_step_start_ms;

    switch (s_step)
    {
        case SELFTEST_STEP_GREEN_ON:
            if (elapsed >= 150U)
            {
                AppSelfTest_EnterStep(SELFTEST_STEP_GREEN_OFF);
            }
            break;

        case SELFTEST_STEP_GREEN_OFF:
            if (elapsed >= 100U)
            {
                AppSelfTest_EnterStep(SELFTEST_STEP_YELLOW_ON);
            }
            break;

        case SELFTEST_STEP_YELLOW_ON:
            if (elapsed >= 150U)
            {
                AppSelfTest_EnterStep(SELFTEST_STEP_YELLOW_OFF);
            }
            break;

        case SELFTEST_STEP_YELLOW_OFF:
            if (elapsed >= 100U)
            {
                AppSelfTest_EnterStep(SELFTEST_STEP_RED_ON);
            }
            break;

        case SELFTEST_STEP_RED_ON:
            if (elapsed >= 150U)
            {
                AppSelfTest_EnterStep(SELFTEST_STEP_RED_OFF);
            }
            break;

        case SELFTEST_STEP_RED_OFF:
            if (elapsed >= 100U)
            {
                AppSelfTest_EnterStep(SELFTEST_STEP_HEARTBEAT_ON);
            }
            break;

        case SELFTEST_STEP_HEARTBEAT_ON:
            if (elapsed >= 150U)
            {
                AppSelfTest_EnterStep(SELFTEST_STEP_HEARTBEAT_OFF);
            }
            break;

        case SELFTEST_STEP_HEARTBEAT_OFF:
            if (elapsed >= 100U)
            {
                AppSelfTest_EnterStep(SELFTEST_STEP_BUZZER_ON);
            }
            break;

        case SELFTEST_STEP_BUZZER_ON:
            if (elapsed >= 120U)
            {
                AppSelfTest_EnterStep(SELFTEST_STEP_BUZZER_OFF);
            }
            break;

        case SELFTEST_STEP_BUZZER_OFF:
            if (elapsed >= 100U)
            {
                AppSelfTest_EnterStep(SELFTEST_STEP_SENSOR_CHECK);
            }
            break;

        case SELFTEST_STEP_SENSOR_CHECK:
            AppSelfTest_Finish();
            break;

        default:
            break;
    }
}


bool AppSelfTest_IsRunning(void)
{
    return s_running;
}


bool AppSelfTest_HasFinished(void)
{
    return s_finished;
}


void AppSelfTest_ClearFinishedFlag(void)
{
    s_finished = false;
}


const SelfTestResult *AppSelfTest_GetResult(void)
{
    return &s_result;
}