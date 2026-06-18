#include "protocol_command.h"

#include "app.h"

#include "bsp_led.h"
#include "bsp_buzzer.h"
#include "bsp_adc.h"
#include "bsp_key.h"

#include <stdlib.h>
#include <string.h>

#include "stm32f1xx_hal.h"


static DeviceConfig s_config;

static DeviceInfo s_device_info;


static char ToUpperAscii(char ch)
{
    if (ch >= 'a' && ch <= 'z')
    {
        return (char)(ch - 'a' + 'A');
    }

    return ch;
}


static bool StringEqualsIgnoreCase(const char *a, const char *b)
{
    if (a == NULL || b == NULL)
    {
        return false;
    }

    while (*a != '\0' && *b != '\0')
    {
        if (ToUpperAscii(*a) != ToUpperAscii(*b))
        {
            return false;
        }

        a++;
        b++;
    }

    return *a == '\0' && *b == '\0';
}


static bool ParseInt32(const char *text, int32_t *value)
{
    if (text == NULL || value == NULL || text[0] == '\0')
    {
        return false;
    }

    char *end_ptr = NULL;
    long result = strtol(text, &end_ptr, 10);

    if (end_ptr == NULL || *end_ptr != '\0')
    {
        return false;
    }

    *value = (int32_t)result;
    return true;
}


static bool ParseUInt32(const char *text, uint32_t *value)
{
    if (text == NULL || value == NULL || text[0] == '\0')
    {
        return false;
    }

    char *end_ptr = NULL;
    unsigned long result = strtoul(text, &end_ptr, 10);

    if (end_ptr == NULL || *end_ptr != '\0')
    {
        return false;
    }

    *value = (uint32_t)result;
    return true;
}


static AppResult HandleGetCommand(const ProtocolCommand *command)
{
    if (command->arg_count < 1)
    {
        return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
    }

    const char *target = command->args[0];

    if (StringEqualsIgnoreCase(target, PROTOCOL_GET_INFO))
    {
        return Protocol_SendInfo(&s_device_info);
    }

    if (StringEqualsIgnoreCase(target, PROTOCOL_GET_STATUS))
    {
        return Protocol_SendStatus(
            App_GetMode(),
            App_GetSensorStatusMask(),
            App_GetAlarmMask()
        );
    }

    if (StringEqualsIgnoreCase(target, PROTOCOL_GET_CONFIG))
    {
        return Protocol_SendConfig(&s_config);
    }

    if (StringEqualsIgnoreCase(target, PROTOCOL_GET_STATS))
    {
        return Protocol_SendStats(Protocol_GetCommStats());
    }

    if (StringEqualsIgnoreCase(target, PROTOCOL_GET_SELFTEST))
    {
        return Protocol_SendSelfTest(App_GetSelfTestResult());
    }

    Protocol_RecordUnknownCommand();
    return Protocol_SendError(PROTOCOL_ERR_UNKNOWN_CMD);
}


static AppResult HandleSetCommand(const ProtocolCommand *command)
{
    if (command->arg_count < 2)
    {
        return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
    }

    const char *target = command->args[0];
    const char *value_text = command->args[1];

    int32_t signed_value = 0;
    uint32_t unsigned_value = 0;

    if (StringEqualsIgnoreCase(target, PROTOCOL_SET_RATE))
    {
        if (!ParseUInt32(value_text, &unsigned_value))
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        if (unsigned_value < 20U || unsigned_value > 5000U)
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        s_config.telemetry_period_ms = (uint16_t)unsigned_value;
        return Protocol_SendAck2(PROTOCOL_FRAME_SET, PROTOCOL_SET_RATE, value_text);
    }

    if (StringEqualsIgnoreCase(target, PROTOCOL_SET_TEMP_HI))
    {
        if (!ParseInt32(value_text, &signed_value))
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        if (signed_value < -5500 || signed_value > 12500)
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        s_config.temp_high_x100 = (int16_t)signed_value;
        return Protocol_SendAck2(PROTOCOL_FRAME_SET, PROTOCOL_SET_TEMP_HI, value_text);
    }

    if (StringEqualsIgnoreCase(target, PROTOCOL_SET_TILT_HI))
    {
        if (!ParseInt32(value_text, &signed_value))
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        if (signed_value < 0 || signed_value > 9000)
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        s_config.tilt_high_x100 = (int16_t)signed_value;
        return Protocol_SendAck2(PROTOCOL_FRAME_SET, PROTOCOL_SET_TILT_HI, value_text);
    }

    if (StringEqualsIgnoreCase(target, PROTOCOL_SET_VIB_HI))
    {
        if (!ParseUInt32(value_text, &unsigned_value))
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        if (unsigned_value > 5000U)
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        s_config.vibration_high_mg = (uint16_t)unsigned_value;
        return Protocol_SendAck2(PROTOCOL_FRAME_SET, PROTOCOL_SET_VIB_HI, value_text);
    }

    if (StringEqualsIgnoreCase(target, PROTOCOL_SET_BUZZER))
    {
        if (!ParseUInt32(value_text, &unsigned_value))
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        if (unsigned_value > 1U)
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        s_config.buzzer_enabled = unsigned_value != 0U;

        if (!s_config.buzzer_enabled)
        {
            BSP_Buzzer_Off();
        }

        return Protocol_SendAck2(PROTOCOL_FRAME_SET, PROTOCOL_SET_BUZZER, value_text);
    }

    if (StringEqualsIgnoreCase(target, PROTOCOL_SET_AUTO_UPLOAD))
    {
        if (!ParseUInt32(value_text, &unsigned_value))
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        if (unsigned_value > 1U)
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        s_config.auto_upload_enabled = unsigned_value != 0U;
        return Protocol_SendAck2(PROTOCOL_FRAME_SET, PROTOCOL_SET_AUTO_UPLOAD, value_text);
    }

    Protocol_RecordUnknownCommand();
    return Protocol_SendError(PROTOCOL_ERR_UNKNOWN_CMD);
}


static AppResult HandleDoLedCommand(const ProtocolCommand *command)
{
    if (command->arg_count < 3)
    {
        return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
    }

    uint32_t channel_value = 0U;

    if (!ParseUInt32(command->args[1], &channel_value))
    {
        return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
    }

    if (channel_value < LED_CHANNEL_GREEN || channel_value > LED_CHANNEL_HEARTBEAT)
    {
        return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
    }

    LedChannel channel = (LedChannel)channel_value;
    const char *action = command->args[2];

    if (StringEqualsIgnoreCase(action, PROTOCOL_TEXT_ON))
    {
        if (BSP_LED_SetState(channel, LED_STATE_ON) != APP_OK)
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        return Protocol_SendAck2(PROTOCOL_FRAME_DO, PROTOCOL_DO_LED, PROTOCOL_TEXT_ON);
    }

    if (StringEqualsIgnoreCase(action, PROTOCOL_TEXT_OFF))
    {
        if (BSP_LED_SetState(channel, LED_STATE_OFF) != APP_OK)
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        return Protocol_SendAck2(PROTOCOL_FRAME_DO, PROTOCOL_DO_LED, PROTOCOL_TEXT_OFF);
    }

    if (StringEqualsIgnoreCase(action, PROTOCOL_TEXT_BLINK))
    {
        if (BSP_LED_SetState(channel, LED_STATE_BLINK) != APP_OK)
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        return Protocol_SendAck2(PROTOCOL_FRAME_DO, PROTOCOL_DO_LED, PROTOCOL_TEXT_BLINK);
    }

    if (StringEqualsIgnoreCase(action, PROTOCOL_TEXT_BRI))
    {
        if (command->arg_count < 4)
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        uint32_t brightness = 0U;

        if (!ParseUInt32(command->args[3], &brightness))
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        if (brightness > APP_LED_BRIGHTNESS_MAX)
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        if (BSP_LED_SetBrightness(channel, (uint16_t)brightness) != APP_OK)
        {
            return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
        }

        return Protocol_SendAck2(PROTOCOL_FRAME_DO, PROTOCOL_DO_LED, PROTOCOL_TEXT_BRI);
    }

    return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
}


static AppResult HandleDoBuzzCommand(const ProtocolCommand *command)
{
    if (command->arg_count < 2)
    {
        return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
    }

    if (!s_config.buzzer_enabled)
    {
        BSP_Buzzer_Off();
        return Protocol_SendError(PROTOCOL_ERR_NOT_READY);
    }

    const char *action = command->args[1];

    if (StringEqualsIgnoreCase(action, PROTOCOL_TEXT_ON))
    {
        BSP_Buzzer_On();
        return Protocol_SendAck2(PROTOCOL_FRAME_DO, PROTOCOL_DO_BUZZ, PROTOCOL_TEXT_ON);
    }

    if (StringEqualsIgnoreCase(action, PROTOCOL_TEXT_OFF))
    {
        BSP_Buzzer_Off();
        return Protocol_SendAck2(PROTOCOL_FRAME_DO, PROTOCOL_DO_BUZZ, PROTOCOL_TEXT_OFF);
    }

    uint32_t duration_ms = 0U;

    if (!ParseUInt32(action, &duration_ms))
    {
        return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
    }

    if (duration_ms == 0U || duration_ms > 10000U)
    {
        return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
    }

    BSP_Buzzer_Beep(duration_ms);

    return Protocol_SendAck2(PROTOCOL_FRAME_DO, PROTOCOL_DO_BUZZ, action);
}


static AppResult HandleDoCommand(const ProtocolCommand *command)
{
    if (command->arg_count < 1)
    {
        return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
    }

    const char *target = command->args[0];

    if (StringEqualsIgnoreCase(target, PROTOCOL_DO_LED))
    {
        return HandleDoLedCommand(command);
    }

    if (StringEqualsIgnoreCase(target, PROTOCOL_DO_BUZZ))
    {
        return HandleDoBuzzCommand(command);
    }

    Protocol_RecordUnknownCommand();
    return Protocol_SendError(PROTOCOL_ERR_UNKNOWN_CMD);
}


static AppResult HandleActCommand(const ProtocolCommand *command)
{
    if (command->arg_count < 1)
    {
        return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
    }

    const char *target = command->args[0];

    if (StringEqualsIgnoreCase(target, PROTOCOL_ACT_ACK_ALARM))
    {
        App_AcknowledgeAlarm();
        return Protocol_SendAck2(PROTOCOL_FRAME_ACT, PROTOCOL_ACT_ACK_ALARM, PROTOCOL_TEXT_OK);
    }

    if (StringEqualsIgnoreCase(target, PROTOCOL_ACT_CLEAR_ALARM))
    {
        App_ClearAlarm();
        return Protocol_SendAck2(PROTOCOL_FRAME_ACT, PROTOCOL_ACT_CLEAR_ALARM, PROTOCOL_TEXT_OK);
    }

    if (StringEqualsIgnoreCase(target, PROTOCOL_ACT_CLEAR_STATS))
    {
        AppResult result = Protocol_SendAck2(
            PROTOCOL_FRAME_ACT,
            PROTOCOL_ACT_CLEAR_STATS,
            PROTOCOL_TEXT_OK
        );

        Protocol_ClearCommStats();

        return result;
    }

    if (StringEqualsIgnoreCase(target, PROTOCOL_ACT_CAL_IMU))
    {
        if (App_CalibrateImu() != APP_OK)
        {
            return Protocol_SendError(PROTOCOL_ERR_NOT_READY);
        }

        return Protocol_SendAck2(PROTOCOL_FRAME_ACT, PROTOCOL_ACT_CAL_IMU, PROTOCOL_TEXT_OK);
    }

    if (StringEqualsIgnoreCase(target, PROTOCOL_ACT_SELF_TEST))
    {
        AppResult result = App_StartSelfTest();

        if (result == APP_BUSY)
        {
            return Protocol_SendError(PROTOCOL_ERR_BUSY);
        }

        if (result != APP_OK)
        {
            return Protocol_SendError(PROTOCOL_ERR_INTERNAL);
        }

        return Protocol_SendAck2(PROTOCOL_FRAME_ACT, PROTOCOL_ACT_SELF_TEST, "START");
    }

    if (StringEqualsIgnoreCase(target, PROTOCOL_ACT_REBOOT))
    {
        AppResult result = Protocol_SendAck2(
            PROTOCOL_FRAME_ACT,
            PROTOCOL_ACT_REBOOT,
            PROTOCOL_TEXT_OK
        );

        HAL_Delay(100U);
        NVIC_SystemReset();

        return result;
    }

    Protocol_RecordUnknownCommand();
    return Protocol_SendError(PROTOCOL_ERR_UNKNOWN_CMD);
}


static AppResult HandleModeCommand(const ProtocolCommand *command)
{
    if (command->arg_count < 1)
    {
        return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
    }

    uint32_t mode_value = 0U;

    if (!ParseUInt32(command->args[0], &mode_value))
    {
        return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
    }

    if (mode_value > DEVICE_MODE_ALARM)
    {
        return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
    }

    App_SetMode((DeviceMode)mode_value);

    return Protocol_SendAck2(PROTOCOL_FRAME_MODE, command->args[0], PROTOCOL_TEXT_OK);
}


void Protocol_CommandInit(void)
{
    s_device_info.device_id = APP_DEVICE_ID;
    s_device_info.device_name = APP_DEVICE_NAME;
    s_device_info.project_name = APP_PROJECT_NAME;

    s_device_info.protocol_version_major = APP_PROTOCOL_VERSION_MAJOR;
    s_device_info.protocol_version_minor = APP_PROTOCOL_VERSION_MINOR;

    s_device_info.firmware_version_major = APP_FIRMWARE_VERSION_MAJOR;
    s_device_info.firmware_version_minor = APP_FIRMWARE_VERSION_MINOR;
    s_device_info.firmware_version_patch = APP_FIRMWARE_VERSION_PATCH;

    s_device_info.hardware_version_major = APP_HARDWARE_VERSION_MAJOR;
    s_device_info.hardware_version_minor = APP_HARDWARE_VERSION_MINOR;

    s_config.telemetry_period_ms = APP_TASK_TELEMETRY_PERIOD_MS;
    s_config.adc_sample_period_ms = APP_TASK_ADC_SAMPLE_PERIOD_MS;
    s_config.imu_sample_period_ms = APP_TASK_IMU_SAMPLE_PERIOD_MS;
    s_config.temp_sample_period_ms = APP_TASK_TEMP_SAMPLE_PERIOD_MS;

    s_config.temp_high_x100 = APP_DEFAULT_TEMP_HIGH_X100;
    s_config.tilt_high_x100 = APP_DEFAULT_TILT_HIGH_X100;
    s_config.vibration_high_mg = APP_DEFAULT_VIBRATION_HIGH_MG;

    s_config.comm_timeout_ms = APP_DEFAULT_COMM_TIMEOUT_MS;

    s_config.buzzer_enabled = true;
    s_config.alarm_latch_enabled = false;
    s_config.auto_upload_enabled = true;
}


const DeviceConfig *Protocol_GetConfig(void)
{
    return &s_config;
}


AppResult Protocol_HandleCommand(const ProtocolCommand *command)
{
    if (command == NULL)
    {
        return Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
    }

    if (StringEqualsIgnoreCase(command->command, PROTOCOL_FRAME_PING))
    {
        return Protocol_SendAck(PROTOCOL_FRAME_PING);
    }

    if (StringEqualsIgnoreCase(command->command, PROTOCOL_FRAME_GET))
    {
        return HandleGetCommand(command);
    }

    if (StringEqualsIgnoreCase(command->command, PROTOCOL_FRAME_SET))
    {
        return HandleSetCommand(command);
    }

    if (StringEqualsIgnoreCase(command->command, PROTOCOL_FRAME_DO))
    {
        return HandleDoCommand(command);
    }

    if (StringEqualsIgnoreCase(command->command, PROTOCOL_FRAME_ACT))
    {
        return HandleActCommand(command);
    }

    if (StringEqualsIgnoreCase(command->command, PROTOCOL_FRAME_MODE))
    {
        return HandleModeCommand(command);
    }

    Protocol_RecordUnknownCommand();
    return Protocol_SendError(PROTOCOL_ERR_UNKNOWN_CMD);
}