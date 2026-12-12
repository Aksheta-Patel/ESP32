idf_component_register(
    SRCS "main.c" "spi.c"
    INCLUDE_DIRS "."
    REQUIRES esp_driver_spi esp_driver_gpio
)