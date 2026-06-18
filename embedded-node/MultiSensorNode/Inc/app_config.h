#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================
 * Project Information
 * ============================================================ */

#define APP_PROJECT_NAME              "MultiSensorNode"
#define APP_DEVICE_NAME               "STM32F103-MultiSensor-Node"

#define APP_PROTOCOL_VERSION_MAJOR    1
#define APP_PROTOCOL_VERSION_MINOR    0

#define APP_FIRMWARE_VERSION_MAJOR    1
#define APP_FIRMWARE_VERSION_MINOR    0
#define APP_FIRMWARE_VERSION_PATCH    0

#define APP_HARDWARE_VERSION_MAJOR    1
#define APP_HARDWARE_VERSION_MINOR    0

/*
 * 设备 ID：
 * 这里先使用固定字符串，后续如果需要可以改成读取 STM32 唯一 ID。
 */
#define APP_DEVICE_ID                 "MSN-F103-0001"


/* ============================================================
 * System Clock
 * ============================================================ */

#define APP_SYSCLK_HZ                 72000000UL


/* ============================================================
 * UART / Protocol Settings
 * ============================================================ */

#define APP_UART_BAUDRATE             115200UL

#define APP_PROTOCOL_FRAME_BEGIN      '$'
#define APP_PROTOCOL_FRAME_END        '$'
#define APP_PROTOCOL_FIELD_SEPARATOR  ','

#define APP_PROTOCOL_MAX_FRAME_LEN    192
#define APP_PROTOCOL_MAX_ARGS         12
#define APP_PROTOCOL_MAX_ARG_LEN      24

#define APP_UART_RX_RING_SIZE         256
#define APP_UART_TX_BUFFER_SIZE       256


/* ============================================================
 * Task Period Settings
 * ============================================================ */

#define APP_TASK_KEY_SCAN_PERIOD_MS       10U
#define APP_TASK_ADC_SAMPLE_PERIOD_MS     50U
#define APP_TASK_IMU_SAMPLE_PERIOD_MS     20U
#define APP_TASK_TEMP_SAMPLE_PERIOD_MS    1000U
#define APP_TASK_TELEMETRY_PERIOD_MS      100U
#define APP_TASK_HEARTBEAT_PERIOD_MS      500U
#define APP_TASK_COMM_CHECK_PERIOD_MS     1000U


/* ============================================================
 * ADC Settings
 * ============================================================ */

#define APP_ADC_MAX_VALUE             4095U
#define APP_ADC_MIN_VALUE             0U

#define APP_POT_PERCENT_MAX           1000U
#define APP_POT_PERCENT_MIN           0U


/* ============================================================
 * PWM LED Settings
 * ============================================================ */

#define APP_LED_PWM_MAX               999U
#define APP_LED_PWM_MIN               0U

#define APP_LED_BRIGHTNESS_MAX        1000U
#define APP_LED_BRIGHTNESS_MIN        0U


/* ============================================================
 * Default Thresholds
 *
 * 注意：
 * 为了避免 STM32F103 上频繁使用 printf 浮点输出，
 * 协议中多数小数统一使用定点整数表示。
 *
 * temp_x100:       35.00°C  -> 3500
 * angle_x100:      30.00°   -> 3000
 * vibration_mg:    200mg    -> 200
 * ============================================================ */

#define APP_DEFAULT_TEMP_HIGH_X100        3500
#define APP_DEFAULT_TILT_HIGH_X100        3000
#define APP_DEFAULT_VIBRATION_HIGH_MG     200U

#define APP_DEFAULT_COMM_TIMEOUT_MS       0U

#define APP_ALARM_STARTUP_MUTE_MS      5000U
/* ============================================================
 * Sensor Range Settings
 * ============================================================ */

#define APP_DS18B20_INVALID_TEMP_X100     32767

#define APP_MPU6050_I2C_ADDR_LOW          0x68U
#define APP_MPU6050_I2C_ADDR_HIGH         0x69U


/* ============================================================
 * Feature Switches
 * ============================================================ */

#define APP_FEATURE_DS18B20_ENABLE        1
#define APP_FEATURE_MPU6050_ENABLE        1
#define APP_FEATURE_ADC_ENABLE            1
#define APP_FEATURE_KEY_ENABLE            1
#define APP_FEATURE_BUZZER_ENABLE         1
#define APP_FEATURE_LED_PWM_ENABLE        1


#ifdef __cplusplus
}
#endif

#endif /* APP_CONFIG_H */