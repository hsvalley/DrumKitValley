#ifndef PROTOCOL_HANDLER_H
#define PROTOCOL_HANDLER_H

#include <stdint.h>

/**
 * @brief 处理TCP协议消息
 *
 * @param request 请求数据
 * @param request_len 请求长度
 * @param response 响应缓冲区
 * @param response_max_len 响应缓冲区最大长度
 * @return int 响应长度，0表示无响应，-1表示错误
 */
int protocol_handler_process(const char *request, int request_len,
                             char *response, int response_max_len);

#endif // PROTOCOL_HANDLER_H
