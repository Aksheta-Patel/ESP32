idf_component_register(
    SRCS "main.c" "sd_card.c"
    INCLUDE_DIRS "."
    REQUIRES sdmmc esp_driver_spi esp_driver_sdspi
)