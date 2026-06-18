#include "app_alarm.h"

#include "protocol.h"

#include "stm32f1xx_hal.h"
#include "app_config.h"


static uint32_t s_active_alarm_mask = ALARM_NONE;
static uint32_t s_previous_alarm_mask = ALARM_NONE;

static uint32_t s_newly_active_mask = ALARM_NONE;
static uint32_t s_recovered_mask = ALARM_NONE;

static uint32_t s_acknowledged_mask = ALARM_NONE;
static uint32_t s_local_trigger_mask = ALARM_NONE;


static int32_t Abs32(int32_t value)
{
    return value < 0 ? -value : value;
}


static bool IsSensorOnline(uint32_t sensor_status_mask, uint32_t sensor_bit)
{
    return (sensor_status_mask & sensor_bit) != 0U;
}


static uint32_t EvaluateRawAlarms(const TelemetryData *telemetry,
                                  const DeviceConfig *config,
                                  const CommStats *comm_stats)
{
    uint32_t mask = ALARM_NONE;

    if (telemetry == NULL || config == NULL)
    {
        return ALARM_NONE;
    }

    if (telemetry->temperature_x100 != APP_DS18B20_INVALID_TEMP_X100)
    {
        if (telemetry->temperature_x100 > config->temp_high_x100)
        {
            mask |= ALARM_TEMP_HIGH;
        }
    }

    if (Abs32(telemetry->roll_x100) > config->tilt_high_x100 ||
        Abs32(telemetry->pitch_x100) > config->tilt_high_x100)
    {
        mask |= ALARM_TILT_HIGH;
    }

    if (telemetry->vibration_mg > config->vibration_high_mg)
    {
        mask |= ALARM_VIBRATION_HIGH;
    }

#if APP_FEATURE_DS18B20_ENABLE
    if (!IsSensorOnline(telemetry->sensor_status_mask, SENSOR_STATUS_DS18B20_OK))
    {
        mask |= ALARM_DS18B20_ERROR;
    }
#endif

#if APP_FEATURE_MPU6050_ENABLE
    if (!IsSensorOnline(telemetry->sensor_status_mask, SENSOR_STATUS_MPU6050_OK))
    {
        mask |= ALARM_MPU6050_ERROR;
    }
#endif

#if APP_FEATURE_ADC_ENABLE
    if (!IsSensorOnline(telemetry->sensor_status_mask, SENSOR_STATUS_ADC_OK))
    {
        mask |= ALARM_ADC_ERROR;
    }
#endif

    if (comm_stats != NULL)
    {
        /*
        * comm_timeout_ms = 0 表示禁用通信超时报警。
        * 当前手动串口测试阶段建议禁用。
        * 后续 WPF 上位机实现心跳包后，可以重新启用。
        */
        if (config->comm_timeout_ms > 0U && comm_stats->last_rx_time_ms != 0U)
        {
            uint32_t now = HAL_GetTick();

            if ((now - comm_stats->last_rx_time_ms) > config->comm_timeout_ms)
            {
                mask |= ALARM_COMM_TIMEOUT;
            }
        }
    }

    mask |= s_local_trigger_mask;

    return mask;
}


void AppAlarm_Init(void)
{
    s_active_alarm_mask = ALARM_NONE;
    s_previous_alarm_mask = ALARM_NONE;

    s_newly_active_mask = ALARM_NONE;
    s_recovered_mask = ALARM_NONE;

    s_acknowledged_mask = ALARM_NONE;
    s_local_trigger_mask = ALARM_NONE;
}


uint32_t AppAlarm_Update(const TelemetryData *telemetry,
                         const DeviceConfig *config,
                         const CommStats *comm_stats)
{
    uint32_t raw_mask = EvaluateRawAlarms(telemetry, config, comm_stats);

    s_previous_alarm_mask = s_active_alarm_mask;

    if (config != NULL && config->alarm_latch_enabled)
    {
        s_active_alarm_mask |= raw_mask;
    }
    else
    {
        s_active_alarm_mask = raw_mask;
    }

    s_newly_active_mask = s_active_alarm_mask & (~s_previous_alarm_mask);
    s_recovered_mask = s_previous_alarm_mask & (~s_active_alarm_mask);

    /*
     * 已确认的报警如果已经恢复，则从 acknowledged_mask 中清除。
     */
    s_acknowledged_mask &= s_active_alarm_mask;

    return s_active_alarm_mask;
}


void AppAlarm_Acknowledge(void)
{
    s_acknowledged_mask |= s_active_alarm_mask;
}


void AppAlarm_ClearAll(void)
{
    s_active_alarm_mask = ALARM_NONE;
    s_previous_alarm_mask = ALARM_NONE;

    s_newly_active_mask = ALARM_NONE;
    s_recovered_mask = ALARM_NONE;

    s_acknowledged_mask = ALARM_NONE;
    s_local_trigger_mask = ALARM_NONE;
}


void AppAlarm_TriggerLocal(void)
{
    s_local_trigger_mask |= ALARM_LOCAL_TRIGGER;
}


uint32_t AppAlarm_GetActiveMask(void)
{
    return s_active_alarm_mask;
}


uint32_t AppAlarm_GetNewlyActiveMask(void)
{
    return s_newly_active_mask;
}


uint32_t AppAlarm_GetRecoveredMask(void)
{
    return s_recovered_mask;
}


uint32_t AppAlarm_GetAcknowledgedMask(void)
{
    return s_acknowledged_mask;
}


uint32_t AppAlarm_GetUnacknowledgedMask(void)
{
    return s_active_alarm_mask & (~s_acknowledged_mask);
}


bool AppAlarm_HasActiveAlarm(void)
{
    return s_active_alarm_mask != ALARM_NONE;
}


bool AppAlarm_HasUnacknowledgedAlarm(void)
{
    return AppAlarm_GetUnacknowledgedMask() != ALARM_NONE;
}


AppAlarmStatus AppAlarm_GetStatus(void)
{
    AppAlarmStatus status;

    status.active_mask = s_active_alarm_mask;
    status.newly_active_mask = s_newly_active_mask;
    status.recovered_mask = s_recovered_mask;
    status.acknowledged_mask = s_acknowledged_mask;
    status.unacknowledged_mask = AppAlarm_GetUnacknowledgedMask();

    return status;
}


const char *AppAlarm_MaskToEventCode(uint32_t alarm_bit)
{
    switch (alarm_bit)
    {
        case ALARM_TEMP_HIGH:
            return PROTOCOL_EVT_CODE_TEMP_HIGH;

        case ALARM_TILT_HIGH:
            return PROTOCOL_EVT_CODE_TILT_HIGH;

        case ALARM_VIBRATION_HIGH:
            return PROTOCOL_EVT_CODE_VIB_HIGH;

        case ALARM_DS18B20_ERROR:
            return PROTOCOL_EVT_CODE_DS18B20_ERROR;

        case ALARM_MPU6050_ERROR:
            return PROTOCOL_EVT_CODE_MPU6050_ERROR;

        case ALARM_ADC_ERROR:
            return PROTOCOL_EVT_CODE_ADC_ERROR;

        case ALARM_COMM_TIMEOUT:
            return PROTOCOL_EVT_CODE_COMM_TIMEOUT;

        case ALARM_LOCAL_TRIGGER:
            return "LOCAL_TRIGGER";

        default:
            return "UNKNOWN_ALARM";
    }
}