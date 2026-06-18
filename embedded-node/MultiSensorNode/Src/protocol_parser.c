#include "protocol_parser.h"

#include <string.h>


bool Protocol_ParseFrame(const char *frame, ProtocolCommand *command)
{
    if (frame == NULL || command == NULL)
    {
        return false;
    }

    size_t frame_length = strlen(frame);

    if (frame_length == 0 || frame_length >= APP_PROTOCOL_MAX_FRAME_LEN)
    {
        return false;
    }

    memset(command, 0, sizeof(ProtocolCommand));

    strncpy(command->raw_frame, frame, sizeof(command->raw_frame) - 1U);

    char field[APP_PROTOCOL_MAX_ARG_LEN];
    uint16_t field_length = 0;
    uint8_t field_index = 0;

    for (size_t i = 0; i <= frame_length; i++)
    {
        char ch = frame[i];

        if (ch == APP_PROTOCOL_FIELD_SEPARATOR || ch == '\0')
        {
            if (field_length == 0)
            {
                return false;
            }

            field[field_length] = '\0';

            if (field_index == 0)
            {
                strncpy(command->command, field, sizeof(command->command) - 1U);
            }
            else
            {
                if (command->arg_count >= APP_PROTOCOL_MAX_ARGS)
                {
                    return false;
                }

                strncpy(
                    command->args[command->arg_count],
                    field,
                    APP_PROTOCOL_MAX_ARG_LEN - 1U
                );

                command->arg_count++;
            }

            field_length = 0;
            field_index++;

            continue;
        }

        if (!Protocol_IsValidFrameChar(ch))
        {
            return false;
        }

        if (field_length >= APP_PROTOCOL_MAX_ARG_LEN - 1U)
        {
            return false;
        }

        field[field_length++] = ch;
    }

    return command->command[0] != '\0';
}