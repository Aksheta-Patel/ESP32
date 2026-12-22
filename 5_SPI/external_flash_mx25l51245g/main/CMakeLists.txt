idf_component_register(
    SRCS "main.c" "flash.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES esp_driver_spi esp_driver_gpio freertos esp_common
)