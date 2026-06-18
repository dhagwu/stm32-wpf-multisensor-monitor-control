#ifndef PROTOCOL_H
#define PROTOCOL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#include "stm32f1xx_hal.h"
#include "app_config.h"
#include "app_types.h"


/* ============================================================
 * Protocol Overview
 *
 * Frame format:
 *
 *   $TYPE,FIELD1,FIELD2,...$
 *
 * Examples:
 *
 *   $PING$
 *   $GET,INFO$
 *   $SET,RATE,100$
 *   $DO,LED,1,ON$
 *   $ACT,SELF_TEST$
 *
 * 下位机主动上传：
 *
 *   $TEL,...$
 *   $EVT,...$
 *   $INFO,...$
 *   $CONFIG,...$
 *   $STATS,...$
 *   $SELFTEST,...$
 *
 * 下位机回复：
 *
 *   $ACK,...$
 *   $ERR,...$
 * ============================================================ */


/* ============================================================
 * Frame Type
 * ============================================================ */

#define PROTOCOL_FRAME_PING       "PING"
#define PROTOCOL_FRAME_GET        "GET"
#define PROTOCOL_FRAME_SET        "SET"
#define PROTOCOL_FRAME_DO         "DO"
#define PROTOCOL_FRAME_ACT        "ACT"
#define PROTOCOL_FRAME_MODE       "MODE"

#define PROTOCOL_FRAME_ACK        "ACK"
#define PROTOCOL_FRAME_ERR        "ERR"
#define PROTOCOL_FRAME_INFO       "INFO"
#define PROTOCOL_FRAME_STATUS     "STATUS"
#define PROTOCOL_FRAME_TEL        "TEL"
#define PROTOCOL_FRAME_EVT        "EVT"
#define PROTOCOL_FRAME_CONFIG     "CONFIG"
#define PROTOCOL_FRAME_STATS      "STATS"
#define PROTOCOL_FRAME_SELFTEST   "SELFTEST"


/* ============================================================
 * GET Targets
 * ============================================================ */

#define PROTOCOL_GET_INFO         "INFO"
#define PROTOCOL_GET_STATUS       "STATUS"
#define PROTOCOL_GET_CONFIG       "CONFIG"
#define PROTOCOL_GET_STATS        "STATS"
#define PROTOCOL_GET_SELFTEST     "SELFTEST"


/* ============================================================
 * SET Targets
 * ============================================================ */

#define PROTOCOL_SET_RATE         "RATE"
#define PROTOCOL_SET_TEMP_HI      "TEMP_HI"
#define PROTOCOL_SET_TILT_HI      "TILT_HI"
#define PROTOCOL_SET_VIB_HI       "VIB_HI"
#define PROTOCOL_SET_BUZZER       "BUZZER"
#define PROTOCOL_SET_AUTO_UPLOAD  "AUTO_UPLOAD"


/* ============================================================
 * DO Targets
 * ============================================================ */

#define PROTOCOL_DO_LED           "LED"
#define PROTOCOL_DO_BUZZ          "BUZZ"


/* ============================================================
 * ACT Targets
 * ============================================================ */

#define PROTOCOL_ACT_ACK_ALARM    "ACK_ALARM"
#define PROTOCOL_ACT_CLEAR_ALARM  "CLEAR_ALARM"
#define PROTOCOL_ACT_CLEAR_STATS  "CLEAR_STATS"
#define PROTOCOL_ACT_CAL_IMU      "CAL_IMU"
#define PROTOCOL_ACT_SELF_TEST    "SELF_TEST"
#define PROTOCOL_ACT_REBOOT       "REBOOT"


/* ============================================================
 * Event Type
 * ============================================================ */

#define PROTOCOL_EVT_KEY          "KEY"
#define PROTOCOL_EVT_ALARM        "ALARM"
#define PROTOCOL_EVT_SENSOR       "SENSOR"
#define PROTOCOL_EVT_MODE         "MODE"
#define PROTOCOL_EVT_SELFTEST     "SELFTEST"
#define PROTOCOL_EVT_SYSTEM       "SYSTEM"


/* ============================================================
 * Event Code
 * ============================================================ */

#define PROTOCOL_EVT_CODE_KEY_MODE        "MODE"
#define PROTOCOL_EVT_CODE_KEY_ACK         "ACK"
#define PROTOCOL_EVT_CODE_KEY_CALIB       "CALIB"
#define PROTOCOL_EVT_CODE_KEY_TEST        "TEST"

#define PROTOCOL_EVT_CODE_TEMP_HIGH       "TEMP_HIGH"
#define PROTOCOL_EVT_CODE_TILT_HIGH       "TILT_HIGH"
#define PROTOCOL_EVT_CODE_VIB_HIGH        "VIB_HIGH"

#define PROTOCOL_EVT_CODE_DS18B20_ERROR   "DS18B20_ERROR"
#define PROTOCOL_EVT_CODE_MPU6050_ERROR   "MPU6050_ERROR"
#define PROTOCOL_EVT_CODE_ADC_ERROR       "ADC_ERROR"

#define PROTOCOL_EVT_CODE_COMM_TIMEOUT    "COMM_TIMEOUT"
#define PROTOCOL_EVT_CODE_MODE_CHANGED    "MODE_CHANGED"
#define PROTOCOL_EVT_CODE_BOOT            "BOOT"


/* ============================================================
 * Text Constants
 * ============================================================ */

#define PROTOCOL_TEXT_ON           "ON"
#define PROTOCOL_TEXT_OFF          "OFF"
#define PROTOCOL_TEXT_BLINK        "BLINK"
#define PROTOCOL_TEXT_PWM          "PWM"
#define PROTOCOL_TEXT_BRI          "BRI"

#define PROTOCOL_TEXT_DOWN         "DOWN"
#define PROTOCOL_TEXT_UP           "UP"
#define PROTOCOL_TEXT_SHORT        "SHORT"
#define PROTOCOL_TEXT_LONG         "LONG"

#define PROTOCOL_TEXT_OK           "OK"
#define PROTOCOL_TEXT_FAIL         "FAIL"


/* ============================================================
 * Protocol Error Code
 * ============================================================ */

typedef enum
{
    PROTOCOL_ERR_NONE = 0,

    PROTOCOL_ERR_UNKNOWN_CMD = 1,
    PROTOCOL_ERR_BAD_PARAM = 2,
    PROTOCOL_ERR_BAD_FORMAT = 3,
    PROTOCOL_ERR_FRAME_TOO_LONG = 4,
    PROTOCOL_ERR_NOT_READY = 5,
    PROTOCOL_ERR_BUSY = 6,
    PROTOCOL_ERR_INTERNAL = 7
} ProtocolErrorCode;


/* ============================================================
 * Parsed Command Packet
 *
 * raw_frame:
 *   不包含首尾 '$' 的原始帧内容。
 *
 * command:
 *   第一段字段，例如 PING / GET / SET / DO / ACT。
 *
 * args:
 *   command 后面的参数列表。
 *
 * Example:
 *
 *   原始输入：
 *     $SET,RATE,100$
 *
 *   解析结果：
 *     command   = "SET"
 *     arg_count = 2
 *     args[0]   = "RATE"
 *     args[1]   = "100"
 * ============================================================ */

typedef struct
{
    char raw_frame[APP_PROTOCOL_MAX_FRAME_LEN];

    char command[APP_PROTOCOL_MAX_ARG_LEN];

    uint8_t arg_count;
    char args[APP_PROTOCOL_MAX_ARGS][APP_PROTOCOL_MAX_ARG_LEN];
} ProtocolCommand;


/* ============================================================
 * Protocol Runtime Snapshot
 *
 * 这个结构用于后续 App 层把当前设备状态同步给协议层。
 * 阶段 2 先不强依赖它，后续阶段 6 / 7 集成遥测和报警时使用。
 * ============================================================ */

typedef struct
{
    DeviceMode mode;

    uint32_t sensor_status_mask;
    uint32_t alarm_mask;

    const TelemetryData *telemetry;
    const SelfTestResult *self_test;
} ProtocolRuntimeSnapshot;


/* ============================================================
 * Device Info Frame
 *
 * Format:
 *
 *   $INFO,
 *      device_id,
 *      device_name,
 *      protocol_major,
 *      protocol_minor,
 *      firmware_major,
 *      firmware_minor,
 *      firmware_patch,
 *      hardware_major,
 *      hardware_minor
 *   $
 *
 * Example:
 *
 *   $INFO,MSN-F103-0001,STM32F103-MultiSensor-Node,1,0,1,0,0,1,0$
 * ============================================================ */


/* ============================================================
 * Status Frame
 *
 * Format:
 *
 *   $STATUS,
 *      mode,
 *      sensor_status_mask,
 *      alarm_mask
 *   $
 *
 * Example:
 *
 *   $STATUS,0,31,0$
 * ============================================================ */


/* ============================================================
 * Telemetry Frame
 *
 * Format:
 *
 *   $TEL,
 *      sequence,
 *      uptime_ms,
 *      mode,
 *      sensor_status_mask,
 *      alarm_mask,
 *      temperature_x100,
 *      pot_raw,
 *      pot_permille,
 *      acc_x_mg,
 *      acc_y_mg,
 *      acc_z_mg,
 *      gyro_x_dps_x100,
 *      gyro_y_dps_x100,
 *      gyro_z_dps_x100,
 *      roll_x100,
 *      pitch_x100,
 *      vibration_mg,
 *      key_mask,
 *      led_mask,
 *      buzzer_state
 *   $
 *
 * Example:
 *
 *   $TEL,15,12345,0,31,0,2534,2048,500,12,-8,1001,20,-12,5,120,-80,30,0,1,0$
 * ============================================================ */


/* ============================================================
 * Config Frame
 *
 * Format:
 *
 *   $CONFIG,
 *      telemetry_period_ms,
 *      adc_sample_period_ms,
 *      imu_sample_period_ms,
 *      temp_sample_period_ms,
 *      temp_high_x100,
 *      tilt_high_x100,
 *      vibration_high_mg,
 *      comm_timeout_ms,
 *      buzzer_enabled,
 *      alarm_latch_enabled,
 *      auto_upload_enabled
 *   $
 *
 * Example:
 *
 *   $CONFIG,100,50,20,1000,3500,3000,200,3000,1,1,1$
 * ============================================================ */


/* ============================================================
 * Stats Frame
 *
 * Format:
 *
 *   $STATS,
 *      rx_bytes,
 *      tx_bytes,
 *      rx_frames,
 *      tx_frames,
 *      parsed_frames,
 *      dropped_frames,
 *      format_errors,
 *      unknown_commands,
 *      last_rx_time_ms
 *   $
 *
 * Example:
 *
 *   $STATS,120,240,10,12,10,0,0,1,5678$
 * ============================================================ */


/* ============================================================
 * ACK Frame
 *
 * Format:
 *
 *   $ACK,source_command,arg1,arg2,...$
 *
 * Examples:
 *
 *   $ACK,PING$
 *   $ACK,SET,RATE,100$
 *   $ACK,ACT,SELF_TEST$
 * ============================================================ */


/* ============================================================
 * ERR Frame
 *
 * Format:
 *
 *   $ERR,error_code,error_text$
 *
 * Examples:
 *
 *   $ERR,1,UNKNOWN_CMD$
 *   $ERR,2,BAD_PARAM$
 *   $ERR,5,NOT_READY$
 * ============================================================ */


/* ============================================================
 * Event Frame
 *
 * Format:
 *
 *   $EVT,timestamp_ms,event_type,event_code,value$
 *
 * Examples:
 *
 *   $EVT,12345,KEY,MODE,DOWN$
 *   $EVT,13000,ALARM,TEMP_HIGH,1$
 *   $EVT,14000,SENSOR,MPU6050_ERROR,1$
 *   $EVT,15000,MODE,MODE_CHANGED,0$
 * ============================================================ */


/* ============================================================
 * Self Test Frame
 *
 * Format:
 *
 *   $SELFTEST,
 *      led_ok,
 *      buzzer_ok,
 *      adc_ok,
 *      ds18b20_ok,
 *      mpu6050_ok,
 *      uart_ok,
 *      result_mask
 *   $
 *
 * Example:
 *
 *   $SELFTEST,1,1,1,1,1,1,0$
 * ============================================================ */


/* ============================================================
 * Command Examples From PC To STM32
 * ============================================================ */

/*
 * Basic:
 *
 *   $PING$
 *   $GET,INFO$
 *   $GET,STATUS$
 *   $GET,CONFIG$
 *   $GET,STATS$
 *   $GET,SELFTEST$
 *
 * Configuration:
 *
 *   $SET,RATE,100$
 *   $SET,TEMP_HI,3500$
 *   $SET,TILT_HI,3000$
 *   $SET,VIB_HI,200$
 *   $SET,BUZZER,1$
 *   $SET,AUTO_UPLOAD,1$
 *
 * Control:
 *
 *   $DO,LED,1,ON$
 *   $DO,LED,1,OFF$
 *   $DO,LED,1,BRI,800$
 *   $DO,BUZZ,200$
 *
 * Action:
 *
 *   $ACT,ACK_ALARM$
 *   $ACT,CLEAR_ALARM$
 *   $ACT,CAL_IMU$
 *   $ACT,SELF_TEST$
 *
 * Mode:
 *
 *   $MODE,0$
 *   $MODE,1$
 *   $MODE,2$
 *   $MODE,3$
 */


/* ============================================================
 * Protocol Core Interface
 * ============================================================ */

/*
 * 初始化协议模块。
 *
 * 参数：
 *   huart: USART1 对应的 UART_HandleTypeDef，一般传 &huart1。
 *
 * 功能：
 *   初始化环形缓冲区、通信统计、默认配置，并启动串口中断接收。
 */
void Protocol_Init(UART_HandleTypeDef *huart);


/*
 * 协议轮询处理函数。
 *
 * 功能：
 *   从串口接收环形缓冲区中取数据；
 *   提取 $...$ 帧；
 *   调用 parser 解析；
 *   调用 command handler 执行命令。
 *
 * 使用位置：
 *   main.c 的 while(1) 中持续调用。
 */
void Protocol_Process(void);


/*
 * 发送一个 payload。
 *
 * 注意：
 *   payload 不需要包含首尾 '$'。
 *
 * Example:
 *   Protocol_SendFrame("ACK,PING");
 *
 * 实际发送：
 *   $ACK,PING$\r\n
 */
AppResult Protocol_SendFrame(const char *payload);


/*
 * 发送错误帧。
 *
 * Example:
 *   Protocol_SendError(PROTOCOL_ERR_BAD_PARAM);
 *
 * 实际发送：
 *   $ERR,2,BAD_PARAM$\r\n
 */
AppResult Protocol_SendError(ProtocolErrorCode error_code);


/*
 * 将协议错误码转换成文本。
 */
const char *Protocol_ErrorCodeToString(ProtocolErrorCode error_code);


/*
 * 判断字符是否允许出现在协议 payload 中。
 */
bool Protocol_IsValidFrameChar(char ch);


/* ============================================================
 * Protocol Send Helpers
 *
 * 这些接口用于后续阶段。
 * 阶段 2 可以先只实现其中一部分。
 * ============================================================ */

AppResult Protocol_SendAck(const char *source);

AppResult Protocol_SendAck1(const char *source, const char *arg1);

AppResult Protocol_SendAck2(const char *source, const char *arg1, const char *arg2);

AppResult Protocol_SendInfo(const DeviceInfo *info);

AppResult Protocol_SendStatus(DeviceMode mode,
                              uint32_t sensor_status_mask,
                              uint32_t alarm_mask);

AppResult Protocol_SendConfig(const DeviceConfig *config);

AppResult Protocol_SendStats(const CommStats *stats);

AppResult Protocol_SendTelemetry(const TelemetryData *telemetry);

AppResult Protocol_SendEvent(uint32_t timestamp_ms,
                             const char *event_type,
                             const char *event_code,
                             const char *value);

AppResult Protocol_SendSelfTest(const SelfTestResult *result);


/* ============================================================
 * Runtime Data Interface
 * ============================================================ */

/*
 * 获取当前协议模块保存的设备配置。
 */
const DeviceConfig *Protocol_GetConfig(void);


/*
 * 获取当前通信统计。
 */
const CommStats *Protocol_GetCommStats(void);


/*
 * 后续 App 层用于同步当前设备状态。
 * 阶段 2 可以暂时不调用。
 */
void Protocol_UpdateRuntimeSnapshot(const ProtocolRuntimeSnapshot *snapshot);


/*
 * 记录未知命令。
 *
 * protocol_command.c 在遇到未知命令时调用。
 */
void Protocol_RecordUnknownCommand(void);


/*
 * 清空通信统计。
 *
 * 后续上位机可以添加 $ACT,CLEAR_STATS$ 之类命令。
 * 当前阶段先预留。
 */
void Protocol_ClearCommStats(void);


#ifdef __cplusplus
}
#endif

#endif /* PROTOCOL_H */