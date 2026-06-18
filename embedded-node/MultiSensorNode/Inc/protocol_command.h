#ifndef PROTOCOL_COMMAND_H
#define PROTOCOL_COMMAND_H

#ifdef __cplusplus
extern "C" {
#endif

#include "protocol.h"

/*
 * 初始化命令处理模块中的默认配置。
 */
void Protocol_CommandInit(void);

/*
 * 处理已经解析完成的命令。
 */
AppResult Protocol_HandleCommand(const ProtocolCommand *command);

#ifdef __cplusplus
}
#endif

#endif /* PROTOCOL_COMMAND_H */