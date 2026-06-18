#include "drv_ds18b20.h"

#include "gpio.h"
#include "bsp_delay.h"
#include "app_config.h"

#include <string.h>


#define DS18B20_CMD_SKIP_ROM          0xCCU
#define DS18B20_CMD_CONVERT_T         0x44U
#define DS18B20_CMD_READ_SCRATCHPAD   0xBEU

#define DS18B20_SCRATCHPAD_SIZE       9U

#define DS18B20_CONVERT_TIME_MS       750U
#define DS18B20_RETRY_PERIOD_MS       1000U


static DS18B20_State s_state = DS18B20_STATE_IDLE;

static int16_t s_temperature_x100 = APP_DS18B20_INVALID_TEMP_X100;

static bool s_online = false;
static bool s_new_sample = false;
static bool s_first_start = true;

static uint32_t s_conversion_start_ms = 0U;
static uint32_t s_last_attempt_ms = 0U;


static void DS18B20_SetPinOutputOpenDrain(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = DS18B20_DQ_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(DS18B20_DQ_GPIO_Port, &GPIO_InitStruct);
}


static void DS18B20_SetPinInput(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = DS18B20_DQ_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;

    HAL_GPIO_Init(DS18B20_DQ_GPIO_Port, &GPIO_InitStruct);
}


static void DS18B20_BusLow(void)
{
    DS18B20_SetPinOutputOpenDrain();
    HAL_GPIO_WritePin(DS18B20_DQ_GPIO_Port, DS18B20_DQ_Pin, GPIO_PIN_RESET);
}


static void DS18B20_BusRelease(void)
{
    DS18B20_SetPinOutputOpenDrain();
    HAL_GPIO_WritePin(DS18B20_DQ_GPIO_Port, DS18B20_DQ_Pin, GPIO_PIN_SET);
}


static GPIO_PinState DS18B20_ReadBus(void)
{
    return HAL_GPIO_ReadPin(DS18B20_DQ_GPIO_Port, DS18B20_DQ_Pin);
}


static bool DS18B20_ResetPulse(void)
{
    bool presence = false;

    DS18B20_BusLow();
    BSP_DelayUs(480U);

    DS18B20_BusRelease();
    DS18B20_SetPinInput();

    BSP_DelayUs(70U);

    presence = DS18B20_ReadBus() == GPIO_PIN_RESET;

    BSP_DelayUs(410U);

    DS18B20_BusRelease();

    return presence;
}


static void DS18B20_WriteBit(uint8_t bit_value)
{
    if (bit_value != 0U)
    {
        DS18B20_BusLow();
        BSP_DelayUs(6U);

        DS18B20_BusRelease();
        BSP_DelayUs(64U);
    }
    else
    {
        DS18B20_BusLow();
        BSP_DelayUs(60U);

        DS18B20_BusRelease();
        BSP_DelayUs(10U);
    }
}


static uint8_t DS18B20_ReadBit(void)
{
    uint8_t bit_value;

    DS18B20_BusLow();
    BSP_DelayUs(6U);

    DS18B20_BusRelease();
    DS18B20_SetPinInput();

    BSP_DelayUs(9U);

    bit_value = DS18B20_ReadBus() == GPIO_PIN_SET ? 1U : 0U;

    BSP_DelayUs(55U);

    DS18B20_BusRelease();

    return bit_value;
}


static void DS18B20_WriteByte(uint8_t data)
{
    for (uint8_t i = 0U; i < 8U; i++)
    {
        DS18B20_WriteBit((uint8_t)(data & 0x01U));
        data >>= 1U;
    }
}


static uint8_t DS18B20_ReadByte(void)
{
    uint8_t data = 0U;

    for (uint8_t i = 0U; i < 8U; i++)
    {
        if (DS18B20_ReadBit() != 0U)
        {
            data |= (uint8_t)(1U << i);
        }
    }

    return data;
}


static uint8_t DS18B20_CalcCrc8(const uint8_t *data, uint8_t length)
{
    uint8_t crc = 0U;

    for (uint8_t i = 0U; i < length; i++)
    {
        uint8_t in_byte = data[i];

        for (uint8_t j = 0U; j < 8U; j++)
        {
            uint8_t mix = (uint8_t)((crc ^ in_byte) & 0x01U);

            crc >>= 1U;

            if (mix != 0U)
            {
                crc ^= 0x8CU;
            }

            in_byte >>= 1U;
        }
    }

    return crc;
}


static int16_t DS18B20_ConvertRawToX100(uint8_t temp_lsb, uint8_t temp_msb)
{
    int16_t raw = (int16_t)(((uint16_t)temp_msb << 8U) | temp_lsb);

    /*
     * DS18B20 默认 12-bit 分辨率：
     *   raw 单位 = 1/16 °C
     *
     * 转成 x100：
     *   temp_x100 = raw * 100 / 16
     */
    return (int16_t)(((int32_t)raw * 100L) / 16L);
}


void DRV_DS18B20_Init(void)
{
    s_state = DS18B20_STATE_IDLE;

    s_temperature_x100 = APP_DS18B20_INVALID_TEMP_X100;

    s_online = false;
    s_new_sample = false;
    s_first_start = true;

    s_conversion_start_ms = 0U;
    s_last_attempt_ms = 0U;

    DS18B20_BusRelease();
}


AppResult DRV_DS18B20_StartConversion(void)
{
    s_last_attempt_ms = HAL_GetTick();

    if (!DS18B20_ResetPulse())
    {
        s_online = false;
        s_state = DS18B20_STATE_ERROR;
        s_temperature_x100 = APP_DS18B20_INVALID_TEMP_X100;

        return APP_NOT_FOUND;
    }

    DS18B20_WriteByte(DS18B20_CMD_SKIP_ROM);
    DS18B20_WriteByte(DS18B20_CMD_CONVERT_T);

    s_online = true;
    s_state = DS18B20_STATE_CONVERTING;
    s_conversion_start_ms = HAL_GetTick();

    return APP_OK;
}


AppResult DRV_DS18B20_ReadTemperature(void)
{
    uint8_t scratchpad[DS18B20_SCRATCHPAD_SIZE];

    memset(scratchpad, 0, sizeof(scratchpad));

    if (!DS18B20_ResetPulse())
    {
        s_online = false;
        s_state = DS18B20_STATE_ERROR;
        s_temperature_x100 = APP_DS18B20_INVALID_TEMP_X100;

        return APP_NOT_FOUND;
    }

    DS18B20_WriteByte(DS18B20_CMD_SKIP_ROM);
    DS18B20_WriteByte(DS18B20_CMD_READ_SCRATCHPAD);

    for (uint8_t i = 0U; i < DS18B20_SCRATCHPAD_SIZE; i++)
    {
        scratchpad[i] = DS18B20_ReadByte();
    }

    uint8_t crc = DS18B20_CalcCrc8(scratchpad, 8U);

    if (crc != scratchpad[8])
    {
        s_online = false;
        s_state = DS18B20_STATE_ERROR;
        s_temperature_x100 = APP_DS18B20_INVALID_TEMP_X100;

        return APP_ERROR;
    }

    s_temperature_x100 = DS18B20_ConvertRawToX100(scratchpad[0], scratchpad[1]);

    s_online = true;
    s_new_sample = true;
    s_state = DS18B20_STATE_IDLE;

    return APP_OK;
}


void DRV_DS18B20_Task(void)
{
    uint32_t now = HAL_GetTick();

    if (s_state == DS18B20_STATE_IDLE)
    {
        if (!s_first_start)
        {
            if ((now - s_last_attempt_ms) < DS18B20_RETRY_PERIOD_MS)
            {
                return;
            }
        }

        s_first_start = false;
        (void)DRV_DS18B20_StartConversion();
        return;
    }

    if (s_state == DS18B20_STATE_CONVERTING)
    {
        if ((now - s_conversion_start_ms) < DS18B20_CONVERT_TIME_MS)
        {
            return;
        }

        AppResult result = DRV_DS18B20_ReadTemperature();

        if (result == APP_OK)
        {
            /*
             * 读完一次温度后，立即启动下一次转换。
             * 这样后续读取到的温度始终是较新的。
             */
            (void)DRV_DS18B20_StartConversion();
        }
        else
        {
            s_last_attempt_ms = now;
            s_state = DS18B20_STATE_ERROR;
        }

        return;
    }

    if (s_state == DS18B20_STATE_ERROR)
    {
        if ((now - s_last_attempt_ms) < DS18B20_RETRY_PERIOD_MS)
        {
            return;
        }

        (void)DRV_DS18B20_StartConversion();
    }
}


bool DRV_DS18B20_IsOnline(void)
{
    return s_online;
}


bool DRV_DS18B20_HasNewSample(void)
{
    return s_new_sample;
}


void DRV_DS18B20_ClearNewSampleFlag(void)
{
    s_new_sample = false;
}


int16_t DRV_DS18B20_GetTemperatureX100(void)
{
    return s_temperature_x100;
}


DS18B20_State DRV_DS18B20_GetState(void)
{
    return s_state;
}