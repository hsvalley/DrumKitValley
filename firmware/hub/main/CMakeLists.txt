idf_component_register(
    SRCS
        "main.c"
        "espnow_receiver.c"
        "audio_mixer.c"
        "i2s_output.c"
        "wifi_ap.c"
        "tcp_server.c"
        "config_manager.c"
        "sound_bank.c"
        "protocol_handler.c"
    INCLUDE_DIRS "."
    REQUIRES
        esp_wifi
        driver
        nvs_flash
        json
)
