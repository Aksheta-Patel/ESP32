#include "esp_err.h"          // Provides ESP-IDF error checking functions
#include "sensor_sampling.h"  // Includes our timer configuration and function declarations

void app_main(void)            // Main function: ESP32 starts program execution here
{
    sensor_config_t config = { // Create a structure variable to store timer settings

        .resolution_hz = TIMER_RESOLUTION, // Set timer resolution to 1 MHz

        .interval_ticks = TIMER_INTERVAL  // Set timer interval to 2,000,000 ticks
    };

    ESP_ERROR_CHECK(sensor_sampling_init(&config)); // Pass the structure address and initialize the timer

    sensor_sampling_run(); // Start the sensor sampling operation
}