#include "bsp_delay.h"

#include "stm32f1xx_hal.h"
#include "app_config.h"


void BSP_Delay_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;

    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}


void BSP_DelayUs(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (APP_SYSCLK_HZ / 1000000UL);

    while ((DWT->CYCCNT - start) < ticks)
    {
    }
}