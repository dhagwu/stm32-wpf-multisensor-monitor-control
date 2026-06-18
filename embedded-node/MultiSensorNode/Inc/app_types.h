#ifndef APP_TYPES_H
#define APP_TYPES_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "app_config.h"


/* ============================================================
 * Common Result Type
 * ============================================================ */

typedef enum
{
    APP_OK = 0,
    APP_ERROR = -1,
    APP_TIMEOUT = -2,
    APP_INVALID_PARAM = -3,
    APP_NOT_READY = -4,
    APP_NOT_FOUND = -5,
    APP_BUSY = -6
} AppResult;


/* ============================================================
 * Device Mode
 * ============================================================ */

typedef enum
{
    DEVICE_MODE_MONITOR = 0,
    DEVICE_MODE_MANUAL = 1,
    DEVICE_MODE_CALIBRATION = 2,
    DEVICE_MODE_SELF_TEST = 3,
    DEVICE_MODE_ALARM = 4
} DeviceMode;


/* ============================================================
 * Sensor Status Bit Mask
 * ============================================================ */

typedef enum
{
    SENSOR_STATUS_NONE          = 0x00000000U,
    SENSOR_STATUS_ADC_OK        = 0x00000001U,
    SENSOR_STATUS_DS18B20_OK    = 0x00000002U,
    SENSOR_STATUS_MPU6050_OK    = 0x00000004U,
    SENSOR_STATUS_KEY_OK        = 0x00000008U,
    SENSOR_STATUS_UART_OK       = 0x00000010U
} SensorStatusMask;


/* ============================================================
 * Alarm Bit Mask
 * ============================================================ */

typedef enum
{
    ALARM_NONE                  = 0x00000000U,

    ALARM_TEMP_HIGH             = 0x00000001U,
    ALARM_TILT_HIGH             = 0x00000002U,
    ALARM_VIBRATION_HIGH        = 0x00000004U,

    ALARM_DS18B20_ERROR         = 0x00000008U,
    ALARM_MPU6050_ERROR         = 0x00000010U,
    ALARM_ADC_ERROR             = 0x00000020U,

    ALARM_COMM_TIMEOUT          = 0x00000040U,
    ALARM_LOCAL_TRIGGER         = 0x00000080U
} AlarmMask;


/* ============================================================
 * LED
 * ============================================================ */

typedef enum
{
    LED_CHANNEL_GREEN = 1,
    LED_CHANNEL_YELLOW = 2,
    LED_CHANNEL_RED = 3,
    LED_CHANNEL_HEARTBEAT = 4
} LedChannel;

typedef enum
{
    LED_STATE_OFF = 0,
    LED_STATE_ON = 1,
    LED_STATE_BLINK = 2,
    LED_STATE_PWM = 3
} LedState;


/* ============================================================
 * Buzzer
 * ============================================================ */

typedef enum
{
    BUZZER_STATE_OFF = 0,
    BUZZER_STATE_ON = 1,
    BUZZER_STATE_BEEP = 2,
    BUZZER_STATE_ALARM = 3
} BuzzerState;


/* ============================================================
 * Key
 * ============================================================ */

typedef enum
{
    KEY_ID_NONE = 0,
    KEY_ID_MODE = 1,
    KEY_ID_ACK = 2,
    KEY_ID_CALIB = 3,
    KEY_ID_TEST = 4
} KeyId;

typedef enum
{
    KEY_EVENT_NONE = 0,
    KEY_EVENT_DOWN = 1,
    KEY_EVENT_UP = 2,
    KEY_EVENT_SHORT_PRESS = 3,
    KEY_EVENT_LONG_PRESS = 4
} KeyEventType;

typedef enum
{
    KEY_MASK_NONE       = 0x0000U,
    KEY_MASK_MODE       = 0x0001U,
    KEY_MASK_ACK        = 0x0002U,
    KEY_MASK_CALIB      = 0x0004U,
    KEY_MASK_TEST       = 0x0008U
} KeyMask;


/* ============================================================
 * Device Information
 * ============================================================ */

typedef struct
{
    const char *device_id;
    const char *device_name;
    const char *project_name;

    uint8_t protocol_version_major;
    uint8_t protocol_version_minor;

    uint8_t firmware_version_major;
    uint8_t firmware_version_minor;
    uint8_t firmware_version_patch;

    uint8_t hardware_version_major;
    uint8_t hardware_version_minor;
} DeviceInfo;


/* ============================================================
 * Device Runtime Configuration
 * ============================================================ */

typedef struct
{
    uint16_t telemetry_period_ms;
    uint16_t adc_sample_period_ms;
    uint16_t imu_sample_period_ms;
    uint16_t temp_sample_period_ms;

    int16_t temp_high_x100;
    int16_t tilt_high_x100;
    uint16_t vibration_high_mg;

    uint32_t comm_timeout_ms;

    bool buzzer_enabled;
    bool alarm_latch_enabled;
    bool auto_upload_enabled;
} DeviceConfig;


/* ============================================================
 * Telemetry Data
 *
 * 单位说明：
 *
 * temperature_x100:
 *   25.34°C -> 2534
 *
 * pot_permille:
 *   0 ~ 1000 表示 0.0% ~ 100.0%
 *
 * acc_x_mg:
 *   加速度，单位 mg
 *
 * gyro_x_dps_x100:
 *   角速度，单位 0.01 dps
 *
 * roll_x100 / pitch_x100:
 *   姿态角，单位 0.01°
 *
 * vibration_mg:
 *   振动强度，单位 mg
 * ============================================================ */

typedef struct
{
    uint32_t sequence;
    uint32_t uptime_ms;

    DeviceMode mode;

    uint32_t sensor_status_mask;
    uint32_t alarm_mask;

    int16_t temperature_x100;

    uint16_t pot_raw;
    uint16_t pot_permille;

    int16_t acc_x_mg;
    int16_t acc_y_mg;
    int16_t acc_z_mg;

    int32_t gyro_x_dps_x100;
    int32_t gyro_y_dps_x100;
    int32_t gyro_z_dps_x100;

    int16_t roll_x100;
    int16_t pitch_x100;

    uint16_t vibration_mg;

    uint16_t key_mask;
    uint16_t led_mask;

    BuzzerState buzzer_state;
} TelemetryData;


/* ============================================================
 * Key Event
 * ============================================================ */

typedef struct
{
    uint32_t timestamp_ms;
    KeyId key_id;
    KeyEventType event_type;
} KeyEvent;


/* ============================================================
 * Alarm Event
 * ============================================================ */

typedef struct
{
    uint32_t timestamp_ms;
    uint32_t alarm_mask;
    uint8_t active;
    uint8_t acknowledged;
} AlarmEvent;


/* ============================================================
 * Communication Statistics
 * ============================================================ */

typedef struct
{
    uint32_t rx_bytes;
    uint32_t tx_bytes;

    uint32_t rx_frames;
    uint32_t tx_frames;

    uint32_t parsed_frames;
    uint32_t dropped_frames;

    uint32_t checksum_errors;
    uint32_t format_errors;
    uint32_t unknown_commands;

    uint32_t last_rx_time_ms;
    uint32_t last_tx_time_ms;
} CommStats;


/* ============================================================
 * Self Test Result
 * ============================================================ */

typedef struct
{
    uint8_t led_ok;
    uint8_t buzzer_ok;
    uint8_t adc_ok;
    uint8_t ds18b20_ok;
    uint8_t mpu6050_ok;
    uint8_t uart_ok;

    uint32_t result_mask;
} SelfTestResult;


/* ============================================================
 * Global Application Context
 * ============================================================ */

typedef struct
{
    DeviceInfo device_info;
    DeviceConfig config;
    TelemetryData telemetry;
    CommStats comm_stats;

    DeviceMode mode;

    uint32_t alarm_mask;
    uint32_t sensor_status_mask;

    uint32_t boot_time_ms;
    uint32_t last_telemetry_time_ms;
} AppContext;


#ifdef __cplusplus
}
#endif

#endif /* APP_TYPES_H */