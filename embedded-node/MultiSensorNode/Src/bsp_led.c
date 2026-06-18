#include "bsp_led.h"

#include "gpio.h"
#include "tim.h"
#include "app_config.h"

#include <stdbool.h>


typedef struct
{
    LedState state;
    uint16_t brightness_permille;
    uint32_t last_toggle_ms;
    bool blink_on;
} LedRuntime;


static LedRuntime s_green_led;
static LedRuntime s_yellow_led;
static LedRuntime s_red_led;
static LedRuntime s_heartbeat_led;

static uint16_t s_led_mask = 0U;


static uint32_t BrightnessToPwm(uint16_t brightness_permille)
{
    if (brightness_permille > APP_LED_BRIGHTNESS_MAX)
    {
        brightness_permille = APP_LED_BRIGHTNESS_MAX;
    }

    return ((uint32_t)brightness_permille * APP_LED_PWM_MAX) / APP_LED_BRIGHTNESS_MAX;
}


static LedRuntime *GetLedRuntime(LedChannel channel)
{
    switch (channel)
    {
        case LED_CHANNEL_GREEN:
            return &s_green_led;

        case LED_CHANNEL_YELLOW:
            return &s_yellow_led;

        case LED_CHANNEL_RED:
            return &s_red_led;

        case LED_CHANNEL_HEARTBEAT:
            return &s_heartbeat_led;

        default:
            return NULL;
    }
}


static uint32_t GetTimerChannel(LedChannel channel)
{
    switch (channel)
    {
        case LED_CHANNEL_GREEN:
            return TIM_CHANNEL_2;

        case LED_CHANNEL_YELLOW:
            return TIM_CHANNEL_3;

        case LED_CHANNEL_RED:
            return TIM_CHANNEL_4;

        default:
            return 0U;
    }
}


static void SetLedMask(LedChannel channel, bool on)
{
    uint16_t bit = 0U;

    switch (channel)
    {
        case LED_CHANNEL_GREEN:
            bit = 0x0001U;
            break;

        case LED_CHANNEL_YELLOW:
            bit = 0x0002U;
            break;

        case LED_CHANNEL_RED:
            bit = 0x0004U;
            break;

        case LED_CHANNEL_HEARTBEAT:
            bit = 0x0008U;
            break;

        default:
            return;
    }

    if (on)
    {
        s_led_mask |= bit;
    }
    else
    {
        s_led_mask &= (uint16_t)(~bit);
    }
}


static AppResult ApplyExternalLed(LedChannel channel, uint16_t brightness_permille)
{
    uint32_t timer_channel = GetTimerChannel(channel);

    if (timer_channel == 0U)
    {
        return APP_INVALID_PARAM;
    }

    uint32_t compare = BrightnessToPwm(brightness_permille);

    __HAL_TIM_SET_COMPARE(&htim2, timer_channel, compare);

    SetLedMask(channel, compare > 0U);

    return APP_OK;
}


static void ApplyHeartbeatLed(bool on)
{
    /*
     * 常见 STM32F103C8T6 Blue Pill 板载 PC13 LED 是低电平点亮。
     */
    HAL_GPIO_WritePin(
        HEARTBEAT_LED_GPIO_Port,
        HEARTBEAT_LED_Pin,
        on ? GPIO_PIN_RESET : GPIO_PIN_SET
    );

    SetLedMask(LED_CHANNEL_HEARTBEAT, on);
}


void BSP_LED_Init(void)
{
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_4);

    s_green_led.state = LED_STATE_OFF;
    s_green_led.brightness_permille = 0U;
    s_green_led.last_toggle_ms = 0U;
    s_green_led.blink_on = false;

    s_yellow_led = s_green_led;
    s_red_led = s_green_led;
    s_heartbeat_led = s_green_led;

    s_led_mask = 0U;

    ApplyExternalLed(LED_CHANNEL_GREEN, 0U);
    ApplyExternalLed(LED_CHANNEL_YELLOW, 0U);
    ApplyExternalLed(LED_CHANNEL_RED, 0U);
    ApplyHeartbeatLed(false);
}


AppResult BSP_LED_SetState(LedChannel channel, LedState state)
{
    LedRuntime *runtime = GetLedRuntime(channel);

    if (runtime == NULL)
    {
        return APP_INVALID_PARAM;
    }

    runtime->state = state;
    runtime->last_toggle_ms = HAL_GetTick();

    switch (state)
    {
        case LED_STATE_OFF:
            runtime->brightness_permille = 0U;
            runtime->blink_on = false;

            if (channel == LED_CHANNEL_HEARTBEAT)
            {
                ApplyHeartbeatLed(false);
            }
            else
            {
                return ApplyExternalLed(channel, 0U);
            }

            return APP_OK;

        case LED_STATE_ON:
            runtime->brightness_permille = APP_LED_BRIGHTNESS_MAX;
            runtime->blink_on = true;

            if (channel == LED_CHANNEL_HEARTBEAT)
            {
                ApplyHeartbeatLed(true);
            }
            else
            {
                return ApplyExternalLed(channel, APP_LED_BRIGHTNESS_MAX);
            }

            return APP_OK;

        case LED_STATE_BLINK:
            runtime->brightness_permille = APP_LED_BRIGHTNESS_MAX;
            runtime->blink_on = false;

            if (channel == LED_CHANNEL_HEARTBEAT)
            {
                ApplyHeartbeatLed(false);
            }
            else
            {
                return ApplyExternalLed(channel, 0U);
            }

            return APP_OK;

        case LED_STATE_PWM:
            if (channel == LED_CHANNEL_HEARTBEAT)
            {
                return APP_INVALID_PARAM;
            }

            return ApplyExternalLed(channel, runtime->brightness_permille);

        default:
            return APP_INVALID_PARAM;
    }
}


AppResult BSP_LED_SetBrightness(LedChannel channel, uint16_t brightness_permille)
{
    LedRuntime *runtime = GetLedRuntime(channel);

    if (runtime == NULL)
    {
        return APP_INVALID_PARAM;
    }

    if (channel == LED_CHANNEL_HEARTBEAT)
    {
        return APP_INVALID_PARAM;
    }

    if (brightness_permille > APP_LED_BRIGHTNESS_MAX)
    {
        brightness_permille = APP_LED_BRIGHTNESS_MAX;
    }

    runtime->state = LED_STATE_PWM;
    runtime->brightness_permille = brightness_permille;
    runtime->blink_on = brightness_permille > 0U;

    return ApplyExternalLed(channel, brightness_permille);
}


void BSP_LED_ToggleHeartbeat(void)
{
    s_heartbeat_led.blink_on = !s_heartbeat_led.blink_on;
    ApplyHeartbeatLed(s_heartbeat_led.blink_on);
}


void BSP_LED_Task(void)
{
    uint32_t now = HAL_GetTick();

    LedRuntime *items[] =
    {
        &s_green_led,
        &s_yellow_led,
        &s_red_led,
        &s_heartbeat_led
    };

    LedChannel channels[] =
    {
        LED_CHANNEL_GREEN,
        LED_CHANNEL_YELLOW,
        LED_CHANNEL_RED,
        LED_CHANNEL_HEARTBEAT
    };

    for (uint8_t i = 0; i < 4U; i++)
    {
        if (items[i]->state != LED_STATE_BLINK)
        {
            continue;
        }

        if ((now - items[i]->last_toggle_ms) < 500U)
        {
            continue;
        }

        items[i]->last_toggle_ms = now;
        items[i]->blink_on = !items[i]->blink_on;

        if (channels[i] == LED_CHANNEL_HEARTBEAT)
        {
            ApplyHeartbeatLed(items[i]->blink_on);
        }
        else
        {
            ApplyExternalLed(
                channels[i],
                items[i]->blink_on ? APP_LED_BRIGHTNESS_MAX : 0U
            );
        }
    }
}


void BSP_LED_AllOff(void)
{
    BSP_LED_SetState(LED_CHANNEL_GREEN, LED_STATE_OFF);
    BSP_LED_SetState(LED_CHANNEL_YELLOW, LED_STATE_OFF);
    BSP_LED_SetState(LED_CHANNEL_RED, LED_STATE_OFF);
    BSP_LED_SetState(LED_CHANNEL_HEARTBEAT, LED_STATE_OFF);
}


uint16_t BSP_LED_GetLedMask(void)
{
    return s_led_mask;
}