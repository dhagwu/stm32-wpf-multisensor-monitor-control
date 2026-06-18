#include "bsp_buzzer.h"

#include "gpio.h"


static BuzzerState s_buzzer_state = BUZZER_STATE_OFF;
static uint32_t s_beep_end_time_ms = 0U;


static void Buzzer_SetActive(bool active)
{
    /*
     * 你的蜂鸣器模块是低电平触发：
     *   GPIO Low  -> 响
     *   GPIO High -> 不响
     */
    HAL_GPIO_WritePin(
        BUZZER_GPIO_Port,
        BUZZER_Pin,
        active ? GPIO_PIN_RESET : GPIO_PIN_SET
    );
}


void BSP_Buzzer_Init(void)
{
    s_buzzer_state = BUZZER_STATE_OFF;
    s_beep_end_time_ms = 0U;

    Buzzer_SetActive(false);
}


void BSP_Buzzer_On(void)
{
    s_buzzer_state = BUZZER_STATE_ON;
    s_beep_end_time_ms = 0U;

    Buzzer_SetActive(true);
}


void BSP_Buzzer_Off(void)
{
    s_buzzer_state = BUZZER_STATE_OFF;
    s_beep_end_time_ms = 0U;

    Buzzer_SetActive(false);
}


void BSP_Buzzer_Beep(uint32_t duration_ms)
{
    if (duration_ms == 0U)
    {
        BSP_Buzzer_Off();
        return;
    }

    s_buzzer_state = BUZZER_STATE_BEEP;
    s_beep_end_time_ms = HAL_GetTick() + duration_ms;

    Buzzer_SetActive(true);
}


void BSP_Buzzer_AlarmOn(void)
{
    s_buzzer_state = BUZZER_STATE_ALARM;
    s_beep_end_time_ms = 0U;

    Buzzer_SetActive(true);
}


void BSP_Buzzer_Task(void)
{
    if (s_buzzer_state != BUZZER_STATE_BEEP)
    {
        return;
    }

    uint32_t now = HAL_GetTick();

    if ((int32_t)(now - s_beep_end_time_ms) >= 0)
    {
        BSP_Buzzer_Off();
    }
}


BuzzerState BSP_Buzzer_GetState(void)
{
    return s_buzzer_state;
}