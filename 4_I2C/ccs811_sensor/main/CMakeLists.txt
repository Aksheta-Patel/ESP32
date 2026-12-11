idf_component_register(
    SRCS "main.c"  "ccs811.c"

    INCLUDE_DIRS  "."

    REQUIRES driver esp_driver_i2c
)