#include "usmart_port.h"
#include "uart_service.h"
#include <stdarg.h>
#include <stdio.h>

void USMART_Printf(const char *fmt, ...)
{
    /* 可容纳一条完整参数字符串或一行帮助信息。 */
    char buffer[PARM_LEN + 1];
    va_list args;
    va_start(args, fmt);
    int length = vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);
    if (length <= 0 || (size_t)length >= sizeof(buffer)) {
        return;
    }

    /* 守门员按值复制。临时补结束符，入队后恢复下一段的首字节。 */
    for (size_t pos = 0; pos < (size_t)length; pos += UART_MAX_BYTES) {
        size_t end = pos + UART_MAX_BYTES;
        if (end > (size_t)length) {
            end = (size_t)length;
        }
        char saved = buffer[end];
        buffer[end] = '\0';
        UART_Result result = UARTService_SendWait(buffer + pos, portMAX_DELAY);
        buffer[end] = saved;
        if (result != UART_QUEUED) {
            return;
        }
    }
}
