idf_component_register(
    SRCS "main.c" "sd_card.c"
    INCLUDE_DIRS "."
    REQUIRES fatfs sdmmc esp_driver_spi
)