#include "bsp_adc.h"

#include "adc.h"
#include "app_config.h"


#define BSP_ADC_FILTER_SIZE      8U


static uint16_t s_adc_raw = 0U;
static uint16_t s_adc_permille = 0U;

static uint32_t s_adc_accumulator = 0U;
static uint8_t s_adc_sample_count = 0U;

static uint32_t s_last_sample_ms = 0U;


static uint16_t ConvertRawToPermille(uint16_t raw)
{
    if (raw > APP_ADC_MAX_VALUE)
    {
        raw = APP_ADC_MAX_VALUE;
    }

    return (uint16_t)(((uint32_t)raw * APP_POT_PERCENT_MAX) / APP_ADC_MAX_VALUE);
}


void BSP_ADC_Init(void)
{
    s_adc_raw = 0U;
    s_adc_permille = 0U;

    s_adc_accumulator = 0U;
    s_adc_sample_count = 0U;

    s_last_sample_ms = HAL_GetTick();

    HAL_ADCEx_Calibration_Start(&hadc1);
}


AppResult BSP_ADC_Sample(void)
{
    HAL_StatusTypeDef status;

    status = HAL_ADC_Start(&hadc1);

    if (status != HAL_OK)
    {
        return APP_ERROR;
    }

    status = HAL_ADC_PollForConversion(&hadc1, 10U);

    if (status != HAL_OK)
    {
        HAL_ADC_Stop(&hadc1);
        return APP_TIMEOUT;
    }

    uint32_t value = HAL_ADC_GetValue(&hadc1);

    HAL_ADC_Stop(&hadc1);

    if (value > APP_ADC_MAX_VALUE)
    {
        value = APP_ADC_MAX_VALUE;
    }

    s_adc_accumulator += value;
    s_adc_sample_count++;

    if (s_adc_sample_count >= BSP_ADC_FILTER_SIZE)
    {
        s_adc_raw = (uint16_t)(s_adc_accumulator / BSP_ADC_FILTER_SIZE);
        s_adc_permille = ConvertRawToPermille(s_adc_raw);

        s_adc_accumulator = 0U;
        s_adc_sample_count = 0U;
    }

    return APP_OK;
}


void BSP_ADC_Task(void)
{
    uint32_t now = HAL_GetTick();

    if ((now - s_last_sample_ms) < APP_TASK_ADC_SAMPLE_PERIOD_MS)
    {
        return;
    }

    s_last_sample_ms = now;

    BSP_ADC_Sample();
}


uint16_t BSP_ADC_GetRaw(void)
{
    return s_adc_raw;
}


uint16_t BSP_ADC_GetPermille(void)
{
    return s_adc_permille;
}