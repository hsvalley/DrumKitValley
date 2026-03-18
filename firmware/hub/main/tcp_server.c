#include "tcp_server.h"
#include "protocol_handler.h"
#include "esp_log.h"
#include "lwip/sockets.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

static const char *TAG = "TCP_SERVER";
static int server_socket = -1;
static bool server_running = false;

/**
 * @brief 处理客户端连接
 */
static void handle_client(int client_socket)
{
    char rx_buffer[1024];
    char tx_buffer[2048];

    while (1) {
        int len = recv(client_socket, rx_buffer, sizeof(rx_buffer) - 1, 0);
        if (len < 0) {
            ESP_LOGE(TAG, "接收错误");
            break;
        } else if (len == 0) {
            ESP_LOGI(TAG, "客户端断开连接");
            break;
        }

        rx_buffer[len] = '\0';
        ESP_LOGI(TAG, "收到数据: %s", rx_buffer);

        // 处理协议
        int response_len = protocol_handler_process(rx_buffer, len, tx_buffer, sizeof(tx_buffer));
        if (response_len > 0) {
            send(client_socket, tx_buffer, response_len, 0);
        }
    }

    close(client_socket);
}

/**
 * @brief TCP服务器任务
 */
static void tcp_server_task(void *pvParameters)
{
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(TCP_SERVER_PORT);

    server_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server_socket < 0) {
        ESP_LOGE(TAG, "创建socket失败");
        vTaskDelete(NULL);
        return;
    }

    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        ESP_LOGE(TAG, "绑定失败");
        close(server_socket);
        vTaskDelete(NULL);
        return;
    }

    if (listen(server_socket, TCP_MAX_CLIENTS) < 0) {
        ESP_LOGE(TAG, "监听失败");
        close(server_socket);
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG, "TCP服务器启动，端口: %d", TCP_SERVER_PORT);
    server_running = true;

    while (server_running) {
        struct sockaddr_in client_addr;
        socklen_t client_addr_len = sizeof(client_addr);

        int client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_addr_len);
        if (client_socket < 0) {
            if (server_running) {
                ESP_LOGE(TAG, "接受连接失败");
            }
            continue;
        }

        ESP_LOGI(TAG, "客户端连接");
        handle_client(client_socket);
    }

    close(server_socket);
    vTaskDelete(NULL);
}

esp_err_t tcp_server_init(void)
{
    xTaskCreate(tcp_server_task, "tcp_server", 4096, NULL, 5, NULL);
    return ESP_OK;
}

void tcp_server_stop(void)
{
    server_running = false;
    if (server_socket >= 0) {
        close(server_socket);
    }
}
