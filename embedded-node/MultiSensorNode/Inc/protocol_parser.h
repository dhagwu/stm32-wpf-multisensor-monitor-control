#ifndef PROTOCOL_PARSER_H
#define PROTOCOL_PARSER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include "protocol.h"

/*
 * 解析不包含首尾 '$' 的协议 payload。
 *
 * Example:
 *   输入 frame = "SET,RATE,100"
 *
 * 输出：
 *   command.command = "SET"
 *   command.arg_count = 2
 *   command.args[0] = "RATE"
 *   command.args[1] = "100"
 */
bool Protocol_ParseFrame(const char *frame, ProtocolCommand *command);

#ifdef __cplusplus
}
#endif

#endif /* PROTOCOL_PARSER_H */