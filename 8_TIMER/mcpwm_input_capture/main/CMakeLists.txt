idf_component_register(
    SRCS "main.c" "input_capture.c"
    INCLUDE_DIRS "."
    REQUIRES esp_driver_mcpwm esp_driver_ledc esp_driver_gpio
)