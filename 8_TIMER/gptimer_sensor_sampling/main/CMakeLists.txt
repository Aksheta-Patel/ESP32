idf_component_register(
    SRCS "main.c" "sensor_sampling.c"
    INCLUDE_DIRS "."
    REQUIRES esp_driver_gptimer esp_driver_tsens
)