idf_component_register(
    SRCS "main.c" "rgb_led.c"
    INCLUDE_DIRS "."
    REQUIRES led_strip freertos
)