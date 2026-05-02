#include "tcp_server.h"
#include "protocol_handler.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/sockets.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define TCP_RX_BUFFER_SIZE 512
#define TCP_TX_BUFFER_SIZE 2048
#define TCP_SERVER_TASK_STACK_SIZE 8192

static const char *TAG = "TCP_SERVER";
static int server_socket = -1;
static bool server_running = false;

static void handle_client(int client_socket)
{
    char *rx_buffer = malloc(TCP_RX_BUFFER_SIZE);
    char *tx_buffer = malloc(TCP_TX_BUFFER_SIZE);
    if (!rx_buffer || !tx_buffer) {
        ESP_LOGE(TAG, "Failed to allocate TCP buffers");
        free(rx_buffer);
        free(tx_buffer);
        close(client_socket);
        return;
    }

    while (1) {
        int len = recv(client_socket, rx_buffer, TCP_RX_BUFFER_SIZE - 1, 0);
        if (len < 0) {
            ESP_LOGE(TAG, "Receive failed");
            break;
        } else if (len == 0) {
            ESP_LOGI(TAG, "Client disconnected");
            break;
        }

        rx_buffer[len] = '\0';
        ESP_LOGI(TAG, "Received %d bytes: %s", len, rx_buffer);

        int response_len = protocol_handler_process(rx_buffer, len, tx_buffer, TCP_TX_BUFFER_SIZE);
        if (response_len > 0) {
            int sent = send(client_socket, tx_buffer, response_len, 0);
            if (sent < 0) {
                ESP_LOGE(TAG, "Send failed");
                break;
            }
        }
    }

    free(rx_buffer);
    free(tx_buffer);
    close(client_socket);
}

static void tcp_server_task(void *pvParameters)
{
    struct sockaddr_in server_addr = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = htonl(INADDR_ANY),
        .sin_port = htons(TCP_SERVER_PORT),
    };

    server_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server_socket < 0) {
        ESP_LOGE(TAG, "Failed to create socket");
        vTaskDelete(NULL);
        return;
    }

    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        ESP_LOGE(TAG, "Bind failed");
        close(server_socket);
        vTaskDelete(NULL);
        return;
    }

    if (listen(server_socket, TCP_MAX_CLIENTS) < 0) {
        ESP_LOGE(TAG, "Listen failed");
        close(server_socket);
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG, "TCP server started, port: %d", TCP_SERVER_PORT);
    server_running = true;

    while (server_running) {
        struct sockaddr_in client_addr;
        socklen_t client_addr_len = sizeof(client_addr);

        int client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_addr_len);
        if (client_socket < 0) {
            if (server_running) {
                ESP_LOGE(TAG, "Accept failed");
            }
            continue;
        }

        ESP_LOGI(TAG, "Client connected");
        handle_client(client_socket);
    }

    close(server_socket);
    server_socket = -1;
    vTaskDelete(NULL);
}

esp_err_t tcp_server_init(void)
{
    BaseType_t ok = xTaskCreate(tcp_server_task,
                                "tcp_server",
                                TCP_SERVER_TASK_STACK_SIZE,
                                NULL,
                                5,
                                NULL);
    return ok == pdPASS ? ESP_OK : ESP_FAIL;
}

void tcp_server_stop(void)
{
    server_running = false;
    if (server_socket >= 0) {
        close(server_socket);
    }
}
