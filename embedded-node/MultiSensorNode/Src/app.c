#include "app.h"

#include "protocol.h"
#include "app_alarm.h"
#include "app_selftest.h"

#include "bsp_led.h"
#include "bsp_buzzer.h"
#include "bsp_key.h"
#include "bsp_adc.h"
#include "bsp_delay.h"

#include "drv_ds18b20.h"
#include "drv_mpu6050.h"

#include <string.h>


static DeviceMode s_mode = DEVICE_MODE_MONITOR;
static DeviceMode s_mode_before_selftest = DEVICE_MODE_MONITOR;

static uint32_t s_sensor_status_mask = 0U;
static uint32_t s_alarm_mask = 0U;

static TelemetryData s_telemetry;

static uint32_t s_sequence = 0U;

static uint32_t s_last_telemetry_ms = 0U;
static uint32_t s_last_heartbeat_ms = 0U;
static uint32_t s_last_snapshot_ms = 0U;

static uint32_t s_boot_time_ms = 0U;

static bool s_boot_event_sent = false;


static const char *App_ModeToString(DeviceMode mode)
{
    switch (mode)
    {
        case DEVICE_MODE_MONITOR:
            return "MONITOR";

        case DEVICE_MODE_MANUAL:
            return "MANUAL";

        case DEVICE_MODE_CALIBRATION:
            return "CALIBRATION";

        case DEVICE_MODE_SELF_TEST:
            return "SELF_TEST";

        case DEVICE_MODE_ALARM:
            return "ALARM";

        default:
            return "UNKNOWN";
    }
}


static const char *App_KeyIdToString(KeyId key_id)
{
    switch (key_id)
    {
        case KEY_ID_MODE:
            return PROTOCOL_EVT_CODE_KEY_MODE;

        case KEY_ID_ACK:
            return PROTOCOL_EVT_CODE_KEY_ACK;

        case KEY_ID_CALIB:
            return PROTOCOL_EVT_CODE_KEY_CALIB;

        case KEY_ID_TEST:
            return PROTOCOL_EVT_CODE_KEY_TEST;

        default:
            return "NONE";
    }
}


static const char *App_KeyEventToString(KeyEventType event_type)
{
    switch (event_type)
    {
        case KEY_EVENT_DOWN:
            return PROTOCOL_TEXT_DOWN;

        case KEY_EVENT_UP:
            return PROTOCOL_TEXT_UP;

        case KEY_EVENT_SHORT_PRESS:
            return PROTOCOL_TEXT_SHORT;

        case KEY_EVENT_LONG_PRESS:
            return PROTOCOL_TEXT_LONG;

        default:
            return "NONE";
    }
}


static void App_CycleMode(void)
{
    switch (s_mode)
    {
        case DEVICE_MODE_MONITOR:
            App_SetMode(DEVICE_MODE_MANUAL);
            break;

        case DEVICE_MODE_MANUAL:
            App_SetMode(DEVICE_MODE_CALIBRATION);
            break;

        case DEVICE_MODE_CALIBRATION:
            App_SetMode(DEVICE_MODE_SELF_TEST);
            break;

        default:
            App_SetMode(DEVICE_MODE_MONITOR);
            break;
    }
}


static void App_UpdateSensorStatus(void)
{
    uint32_t mask = 0U;

    mask |= SENSOR_STATUS_UART_OK;
    mask |= SENSOR_STATUS_ADC_OK;
    mask |= SENSOR_STATUS_KEY_OK;

    if (DRV_DS18B20_IsOnline())
    {
        mask |= SENSOR_STATUS_DS18B20_OK;
    }

    if (DRV_MPU6050_IsOnline())
    {
        mask |= SENSOR_STATUS_MPU6050_OK;
    }

    s_sensor_status_mask = mask;
}


static void App_UpdateTelemetry(void)
{
    const MPU6050_Data *imu = DRV_MPU6050_GetData();

    s_telemetry.sequence = s_sequence;
    s_telemetry.uptime_ms = HAL_GetTick();

    s_telemetry.mode = s_mode;

    s_telemetry.sensor_status_mask = s_sensor_status_mask;
    s_telemetry.alarm_mask = s_alarm_mask;

    s_telemetry.temperature_x100 = DRV_DS18B20_GetTemperatureX100();

    s_telemetry.pot_raw = BSP_ADC_GetRaw();
    s_telemetry.pot_permille = BSP_ADC_GetPermille();

    if (imu != NULL)
    {
        s_telemetry.acc_x_mg = imu->acc_x_mg;
        s_telemetry.acc_y_mg = imu->acc_y_mg;
        s_telemetry.acc_z_mg = imu->acc_z_mg;

        s_telemetry.gyro_x_dps_x100 = imu->gyro_x_dps_x100;
        s_telemetry.gyro_y_dps_x100 = imu->gyro_y_dps_x100;
        s_telemetry.gyro_z_dps_x100 = imu->gyro_z_dps_x100;

        s_telemetry.roll_x100 = imu->roll_x100;
        s_telemetry.pitch_x100 = imu->pitch_x100;

        s_telemetry.vibration_mg = imu->vibration_mg;
    }
    else
    {
        s_telemetry.acc_x_mg = 0;
        s_telemetry.acc_y_mg = 0;
        s_telemetry.acc_z_mg = 0;

        s_telemetry.gyro_x_dps_x100 = 0;
        s_telemetry.gyro_y_dps_x100 = 0;
        s_telemetry.gyro_z_dps_x100 = 0;

        s_telemetry.roll_x100 = 0;
        s_telemetry.pitch_x100 = 0;

        s_telemetry.vibration_mg = 0U;
    }

    s_telemetry.key_mask = BSP_Key_GetMask();
    s_telemetry.led_mask = BSP_LED_GetLedMask();
    s_telemetry.buzzer_state = BSP_Buzzer_GetState();
}


static void App_PublishRuntimeSnapshot(void)
{
    uint32_t now = HAL_GetTick();

    if ((now - s_last_snapshot_ms) < 50U)
    {
        return;
    }

    s_last_snapshot_ms = now;

    ProtocolRuntimeSnapshot snapshot;

    snapshot.mode = s_mode;
    snapshot.sensor_status_mask = s_sensor_status_mask;
    snapshot.alarm_mask = s_alarm_mask;
    snapshot.telemetry = &s_telemetry;
    snapshot.self_test = NULL;

    Protocol_UpdateRuntimeSnapshot(&snapshot);
}


static void App_SendAlarmEvents(uint32_t mask, const char *value)
{
    const uint32_t alarm_bits[] =
    {
        ALARM_TEMP_HIGH,
        ALARM_TILT_HIGH,
        ALARM_VIBRATION_HIGH,
        ALARM_DS18B20_ERROR,
        ALARM_MPU6050_ERROR,
        ALARM_ADC_ERROR,
        ALARM_COMM_TIMEOUT,
        ALARM_LOCAL_TRIGGER
    };

    for (uint8_t i = 0U; i < sizeof(alarm_bits) / sizeof(alarm_bits[0]); i++)
    {
        if ((mask & alarm_bits[i]) == 0U)
        {
            continue;
        }

        (void)Protocol_SendEvent(
            HAL_GetTick(),
            PROTOCOL_EVT_ALARM,
            AppAlarm_MaskToEventCode(alarm_bits[i]),
            value
        );
    }
}


static void App_AlarmIndicatorTask(void)
{
    const DeviceConfig *config = Protocol_GetConfig();

    /*
     * 自检期间 LED / 蜂鸣器由自检状态机接管，
     * 报警指示不能覆盖自检效果。
     */
    if (AppSelfTest_IsRunning())
    {
        return;
    }

    /*
     * 手动模式 / 校准模式下，LED 和蜂鸣器交给上位机命令控制。
     */
    if (s_mode == DEVICE_MODE_MANUAL ||
        s_mode == DEVICE_MODE_CALIBRATION)
    {
        return;
    }

    /*
     * 上电静音时间。
     * 即使刚启动时出现传感器抖动或报警，也不让蜂鸣器立刻响。
     */
    bool startup_mute_active =
        (HAL_GetTick() - s_boot_time_ms) < APP_ALARM_STARTUP_MUTE_MS;

    /*
     * 无报警时，MONITOR 模式显示正常运行状态。
     */
    if (s_alarm_mask == ALARM_NONE)
    {
        BSP_LED_SetState(LED_CHANNEL_GREEN, LED_STATE_ON);
        BSP_LED_SetState(LED_CHANNEL_YELLOW, LED_STATE_OFF);
        BSP_LED_SetState(LED_CHANNEL_RED, LED_STATE_OFF);
        BSP_Buzzer_Off();
        return;
    }

    /*
     * 有报警时，报警系统接管指示灯。
     */
    BSP_LED_SetState(LED_CHANNEL_GREEN, LED_STATE_OFF);

    if ((s_alarm_mask & (ALARM_DS18B20_ERROR |
                         ALARM_MPU6050_ERROR |
                         ALARM_ADC_ERROR |
                         ALARM_COMM_TIMEOUT)) != 0U)
    {
        BSP_LED_SetState(LED_CHANNEL_YELLOW, LED_STATE_BLINK);
    }
    else
    {
        BSP_LED_SetState(LED_CHANNEL_YELLOW, LED_STATE_OFF);
    }

    BSP_LED_SetState(LED_CHANNEL_RED, LED_STATE_BLINK);

    /*
     * 上电静音期间，不允许报警蜂鸣器响。
     */
    if (startup_mute_active)
    {
        BSP_Buzzer_Off();
        return;
    }

    if (config != NULL &&
        config->buzzer_enabled &&
        AppAlarm_HasUnacknowledgedAlarm())
    {
        BSP_Buzzer_AlarmOn();
    }
    else
    {
        BSP_Buzzer_Off();
    }
}


static void App_AlarmTask(void)
{
    const DeviceConfig *config = Protocol_GetConfig();
    const CommStats *comm_stats = Protocol_GetCommStats();

    s_alarm_mask = AppAlarm_Update(&s_telemetry, config, comm_stats);

    s_telemetry.alarm_mask = s_alarm_mask;

    uint32_t newly_active = AppAlarm_GetNewlyActiveMask();
    uint32_t recovered = AppAlarm_GetRecoveredMask();

    if (newly_active != ALARM_NONE)
    {
        App_SendAlarmEvents(newly_active, "1");
    }

    if (recovered != ALARM_NONE)
    {
        App_SendAlarmEvents(recovered, "0");
    }

    App_AlarmIndicatorTask();
}


static void App_TelemetryTask(void)
{
    const DeviceConfig *config = Protocol_GetConfig();

    if (config == NULL)
    {
        return;
    }

    if (!config->auto_upload_enabled)
    {
        return;
    }

    uint16_t period_ms = config->telemetry_period_ms;

    if (period_ms == 0U)
    {
        period_ms = APP_TASK_TELEMETRY_PERIOD_MS;
    }

    uint32_t now = HAL_GetTick();

    if ((now - s_last_telemetry_ms) < period_ms)
    {
        return;
    }

    s_last_telemetry_ms = now;

    s_sequence++;
    App_UpdateTelemetry();

    (void)Protocol_SendTelemetry(&s_telemetry);
}


static void App_HeartbeatTask(void)
{
    uint32_t now = HAL_GetTick();

    if ((now - s_last_heartbeat_ms) < APP_TASK_HEARTBEAT_PERIOD_MS)
    {
        return;
    }

    s_last_heartbeat_ms = now;

    BSP_LED_ToggleHeartbeat();
}


static void App_HandleKeyEvent(const KeyEvent *event)
{
    if (event == NULL)
    {
        return;
    }

    (void)Protocol_SendEvent(
        event->timestamp_ms,
        PROTOCOL_EVT_KEY,
        App_KeyIdToString(event->key_id),
        App_KeyEventToString(event->event_type)
    );

    if (event->event_type == KEY_EVENT_LONG_PRESS &&
        event->key_id == KEY_ID_TEST)
    {
        App_TriggerLocalAlarm();
        return;
    }

    if (event->event_type != KEY_EVENT_SHORT_PRESS)
    {
        return;
    }

    switch (event->key_id)
    {
        case KEY_ID_MODE:
            App_CycleMode();
            break;

        case KEY_ID_ACK:
            App_AcknowledgeAlarm();
            break;

        case KEY_ID_CALIB:
            if (App_CalibrateImu() == APP_OK)
            {
                (void)Protocol_SendEvent(
                    HAL_GetTick(),
                    PROTOCOL_EVT_SYSTEM,
                    PROTOCOL_ACT_CAL_IMU,
                    PROTOCOL_TEXT_OK
                );
            }
            else
            {
                (void)Protocol_SendEvent(
                    HAL_GetTick(),
                    PROTOCOL_EVT_SYSTEM,
                    PROTOCOL_ACT_CAL_IMU,
                    PROTOCOL_TEXT_FAIL
                );
            }
            break;

        case KEY_ID_TEST:
            if (App_StartSelfTest() == APP_OK)
            {
                (void)Protocol_SendEvent(
                    HAL_GetTick(),
                    PROTOCOL_EVT_SELFTEST,
                    PROTOCOL_ACT_SELF_TEST,
                    "START"
                );
            }
            else
            {
                (void)Protocol_SendEvent(
                    HAL_GetTick(),
                    PROTOCOL_EVT_SELFTEST,
                    PROTOCOL_ACT_SELF_TEST,
                    PROTOCOL_ERR_BUSY == PROTOCOL_ERR_BUSY ? "BUSY" : "FAIL"
                );
            }
            break;

        default:
            break;
    }
}


static void App_KeyEventTask(void)
{
    KeyEvent event;

    while (BSP_Key_PopEvent(&event))
    {
        App_HandleKeyEvent(&event);
    }
}
static void App_SelfTestTask(void)
{
    AppSelfTest_Task();

    if (!AppSelfTest_HasFinished())
    {
        return;
    }

    const SelfTestResult *result = AppSelfTest_GetResult();

    if (result != NULL)
    {
        (void)Protocol_SendSelfTest(result);

        (void)Protocol_SendEvent(
            HAL_GetTick(),
            PROTOCOL_EVT_SELFTEST,
            PROTOCOL_ACT_SELF_TEST,
            result->result_mask == 0U ? PROTOCOL_TEXT_OK : PROTOCOL_TEXT_FAIL
        );
    }

    AppSelfTest_ClearFinishedFlag();

    if (s_mode == DEVICE_MODE_SELF_TEST)
    {
        App_SetMode(s_mode_before_selftest);
    }
}

static void App_BootEventTask(void)
{
    if (s_boot_event_sent)
    {
        return;
    }

    s_boot_event_sent = true;

    (void)Protocol_SendEvent(
        HAL_GetTick(),
        PROTOCOL_EVT_SYSTEM,
        PROTOCOL_EVT_CODE_BOOT,
        PROTOCOL_TEXT_OK
    );
}


void App_Init(void)
{
    memset(&s_telemetry, 0, sizeof(s_telemetry));

    s_mode = DEVICE_MODE_MONITOR;

    s_sensor_status_mask = 0U;
    s_alarm_mask = 0U;

    s_sequence = 0U;

    s_boot_time_ms = HAL_GetTick();

    s_last_telemetry_ms = s_boot_time_ms;
    s_last_heartbeat_ms = s_boot_time_ms;
    s_last_snapshot_ms = s_boot_time_ms;

    s_boot_event_sent = false;

    BSP_Delay_Init();

    BSP_LED_Init();
    BSP_Buzzer_Init();
    BSP_Buzzer_Off();

    BSP_Key_Init();
    BSP_ADC_Init();

    DRV_DS18B20_Init();
    DRV_MPU6050_Init();

    AppAlarm_Init();
    AppSelfTest_Init();

    App_UpdateSensorStatus();
    App_UpdateTelemetry();
}


void App_Loop(void)
{
    Protocol_Process();

    BSP_LED_Task();
    BSP_Buzzer_Task();
    BSP_Key_Task();
    BSP_ADC_Task();

    DRV_DS18B20_Task();
    DRV_MPU6050_Task();

    App_UpdateSensorStatus();
    App_UpdateTelemetry();

    App_BootEventTask();
    App_SelfTestTask();
    App_AlarmTask();

    App_KeyEventTask();
    App_HeartbeatTask();
    App_PublishRuntimeSnapshot();
    App_TelemetryTask();
}


void App_SetMode(DeviceMode mode)
{
    if (mode > DEVICE_MODE_ALARM)
    {
        return;
    }

    s_mode = mode;

    (void)Protocol_SendEvent(
        HAL_GetTick(),
        PROTOCOL_EVT_MODE,
        PROTOCOL_EVT_CODE_MODE_CHANGED,
        App_ModeToString(mode)
    );
}


DeviceMode App_GetMode(void)
{
    return s_mode;
}


uint32_t App_GetSensorStatusMask(void)
{
    return s_sensor_status_mask;
}


uint32_t App_GetAlarmMask(void)
{
    return s_alarm_mask;
}


const TelemetryData *App_GetTelemetry(void)
{
    return &s_telemetry;
}


void App_ClearAlarm(void)
{
    AppAlarm_ClearAll();

    s_alarm_mask = ALARM_NONE;
    s_telemetry.alarm_mask = ALARM_NONE;

    BSP_Buzzer_Off();
    BSP_LED_SetState(LED_CHANNEL_RED, LED_STATE_OFF);
}


void App_AcknowledgeAlarm(void)
{
    AppAlarm_Acknowledge();

    BSP_Buzzer_Off();
}


void App_TriggerLocalAlarm(void)
{
    AppAlarm_TriggerLocal();
}


AppResult App_CalibrateImu(void)
{
    return DRV_MPU6050_CalibrateZero();
}

AppResult App_StartSelfTest(void)
{
    if (AppSelfTest_IsRunning())
    {
        return APP_BUSY;
    }

    s_mode_before_selftest = s_mode;

    App_SetMode(DEVICE_MODE_SELF_TEST);

    return AppSelfTest_Start();
}


bool App_IsSelfTestRunning(void)
{
    return AppSelfTest_IsRunning();
}


const SelfTestResult *App_GetSelfTestResult(void)
{
    return AppSelfTest_GetResult();
}