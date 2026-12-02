file(GLOB SRCS *.c polices/*.c)
idf_component_register(SRCS ${SRCS} INCLUDE_DIRS "."
    REQUIRES lvgl esp_lcd esp_lcd_touch esp_lcd_touch_gt911 driver esp_timer nvs_flash bt fatfs sdmmc esp_wifi
             esp_http_client esp_netif esp_event esp-tls esp_system esp_psram esp_https_ota app_update)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-format-truncation)
