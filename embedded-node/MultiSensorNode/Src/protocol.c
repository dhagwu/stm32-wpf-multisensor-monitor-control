#include "protocol.h"
#include "protocol_parser.h"
#include "protocol_command.h"

#include <stdio.h>
#include <string.h>


static UART_HandleTypeDef *s_protocol_uart = NULL;

static uint8_t s_rx_byte = 0;

static uint8_t s_rx_ring[APP_UART_RX_RING_SIZE];
static volatile uint16_t s_rx_head = 0;
static volatile uint16_t s_rx_tail = 0;

static char s_frame_buffer[APP_PROTOCOL_MAX_FRAME_LEN];
static uint16_t s_frame_length = 0;
static bool s_in_frame = false;

static CommStats s_comm_stats;

static ProtocolRuntimeSnapshot s_runtime_snapshot;


static uint16_t Ring_NextIndex(uint16_t index)
{
    return (uint16_t)((index + 1U) % APP_UART_RX_RING_SIZE);
}


static bool Ring_IsFull(void)
{
    return Ring_NextIndex(s_rx_head) == s_rx_tail;
}


static bool Ring_IsEmpty(void)
{
    return s_rx_head == s_rx_tail;
}


static void Ring_PushFromIsr(uint8_t data)
{
    if (Ring_IsFull())
    {
        s_comm_stats.dropped_frames++;
        return;
    }

    s_rx_ring[s_rx_head] = data;
    s_rx_head = Ring_NextIndex(s_rx_head);
}


static bool Ring_Pop(uint8_t *data)
{
    bool result = false;

    __disable_irq();

    if (!Ring_IsEmpty())
    {
        *data = s_rx_ring[s_rx_tail];
        s_rx_tail = Ring_NextIndex(s_rx_tail);
        result = true;
    }

    __enable_irq();

    return result;
}


const char *Protocol_ErrorCodeToString(ProtocolErrorCode error_code)
{
    switch (error_code)
    {
        case PROTOCOL_ERR_NONE:
            return "NONE";

        case PROTOCOL_ERR_UNKNOWN_CMD:
            return "UNKNOWN_CMD";

        case PROTOCOL_ERR_BAD_PARAM:
            return "BAD_PARAM";

        case PROTOCOL_ERR_BAD_FORMAT:
            return "BAD_FORMAT";

        case PROTOCOL_ERR_FRAME_TOO_LONG:
            return "FRAME_TOO_LONG";

        case PROTOCOL_ERR_NOT_READY:
            return "NOT_READY";

        case PROTOCOL_ERR_BUSY:
            return "BUSY";

        case PROTOCOL_ERR_INTERNAL:
            return "INTERNAL";

        default:
            return "UNKNOWN_ERROR";
    }
}


bool Protocol_IsValidFrameChar(char ch)
{
    if (ch < 32 || ch > 126)
    {
        return false;
    }

    if (ch == APP_PROTOCOL_FRAME_BEGIN || ch == APP_PROTOCOL_FRAME_END)
    {
        return false;
    }

    return true;
}


void Protocol_Init(UART_HandleTypeDef *huart)
{
    s_protocol_uart = huart;

    s_rx_head = 0;
    s_rx_tail = 0;

    s_frame_length = 0;
    s_in_frame = false;

    memset(&s_comm_stats, 0, sizeof(s_comm_stats));
    memset(&s_runtime_snapshot, 0, sizeof(s_runtime_snapshot));

    s_runtime_snapshot.mode = DEVICE_MODE_MONITOR;

    Protocol_CommandInit();

    if (s_protocol_uart != NULL)
    {
        HAL_UART_Receive_IT(s_protocol_uart, &s_rx_byte, 1);
    }
}


void Protocol_Process(void)
{
    uint8_t byte = 0;

    while (Ring_Pop(&byte))
    {
        if (byte == APP_PROTOCOL_FRAME_BEGIN)
        {
            if (!s_in_frame)
            {
                s_in_frame = true;
                s_frame_length = 0;
                memset(s_frame_buffer, 0, sizeof(s_frame_buffer));
            }
            else
            {
                s_frame_buffer[s_frame_length] = '\0';
                s_in_frame = false;

                if (s_frame_length == 0)
                {
                    s_comm_stats.format_errors++;
                    Protocol_SendError(PROTOCOL_ERR_BAD_FORMAT);
                    continue;
                }

                s_comm_stats.rx_frames++;

                ProtocolCommand command;

                if (!Protocol_ParseFrame(s_frame_buffer, &command))
                {
                    s_comm_stats.format_errors++;
                    Protocol_SendError(PROTOCOL_ERR_BAD_FORMAT);
                    continue;
                }

                s_comm_stats.parsed_frames++;
                Protocol_HandleCommand(&command);
            }

            continue;
        }

        if (!s_in_frame)
        {
            continue;
        }

        if (!Protocol_IsValidFrameChar((char)byte))
        {
            s_in_frame = false;
            s_frame_length = 0;
            s_comm_stats.format_errors++;
            Protocol_SendError(PROTOCOL_ERR_BAD_FORMAT);
            continue;
        }

        if (s_frame_length >= APP_PROTOCOL_MAX_FRAME_LEN - 1U)
        {
            s_in_frame = false;
            s_frame_length = 0;
            s_comm_stats.dropped_frames++;
            Protocol_SendError(PROTOCOL_ERR_FRAME_TOO_LONG);
            continue;
        }

        s_frame_buffer[s_frame_length++] = (char)byte;
    }
}


AppResult Protocol_SendFrame(const char *payload)
{
    if (s_protocol_uart == NULL || payload == NULL)
    {
        return APP_INVALID_PARAM;
    }

    char tx_buffer[APP_UART_TX_BUFFER_SIZE];

    int length = snprintf(
        tx_buffer,
        sizeof(tx_buffer),
        "$%s$\r\n",
        payload
    );

    if (length <= 0 || length >= (int)sizeof(tx_buffer))
    {
        return APP_ERROR;
    }

    HAL_StatusTypeDef status = HAL_UART_Transmit(
        s_protocol_uart,
        (uint8_t *)tx_buffer,
        (uint16_t)length,
        100
    );

    if (status != HAL_OK)
    {
        return APP_ERROR;
    }

    s_comm_stats.tx_frames++;
    s_comm_stats.tx_bytes += (uint32_t)length;
    s_comm_stats.last_tx_time_ms = HAL_GetTick();

    return APP_OK;
}


AppResult Protocol_SendError(ProtocolErrorCode error_code)
{
    char payload[APP_UART_TX_BUFFER_SIZE];

    int length = snprintf(
        payload,
        sizeof(payload),
        "%s,%d,%s",
        PROTOCOL_FRAME_ERR,
        (int)error_code,
        Protocol_ErrorCodeToString(error_code)
    );

    if (length <= 0 || length >= (int)sizeof(payload))
    {
        return APP_ERROR;
    }

    return Protocol_SendFrame(payload);
}


AppResult Protocol_SendAck(const char *source)
{
    if (source == NULL)
    {
        return APP_INVALID_PARAM;
    }

    char payload[APP_UART_TX_BUFFER_SIZE];

    int length = snprintf(
        payload,
        sizeof(payload),
        "%s,%s",
        PROTOCOL_FRAME_ACK,
        source
    );

    if (length <= 0 || length >= (int)sizeof(payload))
    {
        return APP_ERROR;
    }

    return Protocol_SendFrame(payload);
}


AppResult Protocol_SendAck1(const char *source, const char *arg1)
{
    if (source == NULL || arg1 == NULL)
    {
        return APP_INVALID_PARAM;
    }

    char payload[APP_UART_TX_BUFFER_SIZE];

    int length = snprintf(
        payload,
        sizeof(payload),
        "%s,%s,%s",
        PROTOCOL_FRAME_ACK,
        source,
        arg1
    );

    if (length <= 0 || length >= (int)sizeof(payload))
    {
        return APP_ERROR;
    }

    return Protocol_SendFrame(payload);
}


AppResult Protocol_SendAck2(const char *source, const char *arg1, const char *arg2)
{
    if (source == NULL || arg1 == NULL || arg2 == NULL)
    {
        return APP_INVALID_PARAM;
    }

    char payload[APP_UART_TX_BUFFER_SIZE];

    int length = snprintf(
        payload,
        sizeof(payload),
        "%s,%s,%s,%s",
        PROTOCOL_FRAME_ACK,
        source,
        arg1,
        arg2
    );

    if (length <= 0 || length >= (int)sizeof(payload))
    {
        return APP_ERROR;
    }

    return Protocol_SendFrame(payload);
}


AppResult Protocol_SendInfo(const DeviceInfo *info)
{
    if (info == NULL)
    {
        return APP_INVALID_PARAM;
    }

    char payload[APP_UART_TX_BUFFER_SIZE];

    int length = snprintf(
        payload,
        sizeof(payload),
        "%s,%s,%s,%u,%u,%u,%u,%u,%u,%u",
        PROTOCOL_FRAME_INFO,
        info->device_id,
        info->device_name,
        info->protocol_version_major,
        info->protocol_version_minor,
        info->firmware_version_major,
        info->firmware_version_minor,
        info->firmware_version_patch,
        info->hardware_version_major,
        info->hardware_version_minor
    );

    if (length <= 0 || length >= (int)sizeof(payload))
    {
        return APP_ERROR;
    }

    return Protocol_SendFrame(payload);
}


AppResult Protocol_SendStatus(DeviceMode mode,
                              uint32_t sensor_status_mask,
                              uint32_t alarm_mask)
{
    char payload[APP_UART_TX_BUFFER_SIZE];

    int length = snprintf(
        payload,
        sizeof(payload),
        "%s,%u,%lu,%lu",
        PROTOCOL_FRAME_STATUS,
        (unsigned int)mode,
        (unsigned long)sensor_status_mask,
        (unsigned long)alarm_mask
    );

    if (length <= 0 || length >= (int)sizeof(payload))
    {
        return APP_ERROR;
    }

    return Protocol_SendFrame(payload);
}


AppResult Protocol_SendConfig(const DeviceConfig *config)
{
    if (config == NULL)
    {
        return APP_INVALID_PARAM;
    }

    char payload[APP_UART_TX_BUFFER_SIZE];

    int length = snprintf(
        payload,
        sizeof(payload),
        "%s,%u,%u,%u,%u,%d,%d,%u,%lu,%u,%u,%u",
        PROTOCOL_FRAME_CONFIG,
        config->telemetry_period_ms,
        config->adc_sample_period_ms,
        config->imu_sample_period_ms,
        config->temp_sample_period_ms,
        config->temp_high_x100,
        config->tilt_high_x100,
        config->vibration_high_mg,
        (unsigned long)config->comm_timeout_ms,
        config->buzzer_enabled ? 1U : 0U,
        config->alarm_latch_enabled ? 1U : 0U,
        config->auto_upload_enabled ? 1U : 0U
    );

    if (length <= 0 || length >= (int)sizeof(payload))
    {
        return APP_ERROR;
    }

    return Protocol_SendFrame(payload);
}


AppResult Protocol_SendStats(const CommStats *stats)
{
    if (stats == NULL)
    {
        return APP_INVALID_PARAM;
    }

    char payload[APP_UART_TX_BUFFER_SIZE];

    int length = snprintf(
        payload,
        sizeof(payload),
        "%s,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu",
        PROTOCOL_FRAME_STATS,
        (unsigned long)stats->rx_bytes,
        (unsigned long)stats->tx_bytes,
        (unsigned long)stats->rx_frames,
        (unsigned long)stats->tx_frames,
        (unsigned long)stats->parsed_frames,
        (unsigned long)stats->dropped_frames,
        (unsigned long)stats->format_errors,
        (unsigned long)stats->unknown_commands,
        (unsigned long)stats->last_rx_time_ms
    );

    if (length <= 0 || length >= (int)sizeof(payload))
    {
        return APP_ERROR;
    }

    return Protocol_SendFrame(payload);
}


AppResult Protocol_SendTelemetry(const TelemetryData *telemetry)
{
    if (telemetry == NULL)
    {
        return APP_INVALID_PARAM;
    }

    char payload[APP_UART_TX_BUFFER_SIZE];

    int length = snprintf(
        payload,
        sizeof(payload),
        "%s,%lu,%lu,%u,%lu,%lu,%d,%u,%u,%d,%d,%d,%ld,%ld,%ld,%d,%d,%u,%u,%u,%u",
        PROTOCOL_FRAME_TEL,
        (unsigned long)telemetry->sequence,
        (unsigned long)telemetry->uptime_ms,
        (unsigned int)telemetry->mode,
        (unsigned long)telemetry->sensor_status_mask,
        (unsigned long)telemetry->alarm_mask,
        telemetry->temperature_x100,
        telemetry->pot_raw,
        telemetry->pot_permille,
        telemetry->acc_x_mg,
        telemetry->acc_y_mg,
        telemetry->acc_z_mg,
        (long)telemetry->gyro_x_dps_x100,
        (long)telemetry->gyro_y_dps_x100,
        (long)telemetry->gyro_z_dps_x100,
        telemetry->roll_x100,
        telemetry->pitch_x100,
        telemetry->vibration_mg,
        telemetry->key_mask,
        telemetry->led_mask,
        (unsigned int)telemetry->buzzer_state
    );

    if (length <= 0 || length >= (int)sizeof(payload))
    {
        return APP_ERROR;
    }

    return Protocol_SendFrame(payload);
}


AppResult Protocol_SendEvent(uint32_t timestamp_ms,
                             const char *event_type,
                             const char *event_code,
                             const char *value)
{
    if (event_type == NULL || event_code == NULL || value == NULL)
    {
        return APP_INVALID_PARAM;
    }

    char payload[APP_UART_TX_BUFFER_SIZE];

    int length = snprintf(
        payload,
        sizeof(payload),
        "%s,%lu,%s,%s,%s",
        PROTOCOL_FRAME_EVT,
        (unsigned long)timestamp_ms,
        event_type,
        event_code,
        value
    );

    if (length <= 0 || length >= (int)sizeof(payload))
    {
        return APP_ERROR;
    }

    return Protocol_SendFrame(payload);
}


AppResult Protocol_SendSelfTest(const SelfTestResult *result)
{
    if (result == NULL)
    {
        return APP_INVALID_PARAM;
    }

    char payload[APP_UART_TX_BUFFER_SIZE];

    int length = snprintf(
        payload,
        sizeof(payload),
        "%s,%u,%u,%u,%u,%u,%u,%lu",
        PROTOCOL_FRAME_SELFTEST,
        result->led_ok,
        result->buzzer_ok,
        result->adc_ok,
        result->ds18b20_ok,
        result->mpu6050_ok,
        result->uart_ok,
        (unsigned long)result->result_mask
    );

    if (length <= 0 || length >= (int)sizeof(payload))
    {
        return APP_ERROR;
    }

    return Protocol_SendFrame(payload);
}


const CommStats *Protocol_GetCommStats(void)
{
    return &s_comm_stats;
}


void Protocol_UpdateRuntimeSnapshot(const ProtocolRuntimeSnapshot *snapshot)
{
    if (snapshot == NULL)
    {
        return;
    }

    s_runtime_snapshot = *snapshot;
}


void Protocol_RecordUnknownCommand(void)
{
    s_comm_stats.unknown_commands++;
}


void Protocol_ClearCommStats(void)
{
    memset(&s_comm_stats, 0, sizeof(s_comm_stats));
}


void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (s_protocol_uart == NULL)
    {
        return;
    }

    if (huart == s_protocol_uart)
    {
        Ring_PushFromIsr(s_rx_byte);

        s_comm_stats.rx_bytes++;
        s_comm_stats.last_rx_time_ms = HAL_GetTick();

        HAL_UART_Receive_IT(s_protocol_uart, &s_rx_byte, 1);
    }
}