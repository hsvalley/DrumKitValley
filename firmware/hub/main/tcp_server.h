#ifndef TCP_SERVER_H
#define TCP_SERVER_H

#include <stdint.h>
#include "esp_err.h"

#define TCP_SERVER_PORT 8080
#define TCP_MAX_CLIENTS 4

/**
 * @brief 初始化TCP服务器
 */
esp_err_t tcp_server_init(void);

/**
 * @brief 停止TCP服务器
 */
void tcp_server_stop(void);

#endif // TCP_SERVER_H
