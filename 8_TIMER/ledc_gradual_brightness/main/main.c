#include "freertos/FreeRTOS.h"   // FreeRTOS definitions
#include "freertos/task.h"      // Provides vTaskDelay()
#include "driver/ledc.h"        // Provides LEDC PWM functions
#include "driver/gpio.h"        // Provides GPIO definitions

#define LED_PIN GPIO_NUM_4      // LED connected to GPIO 4
#define PWM_FREQ 5000           // PWM frequency = 5000 Hz
#define MAX_DUTY 255            // Maximum duty value for 8-bit resolution
#define DELAY_MS 200            // Delay between brightness changes = 200 ms

void app_main(void)              // Main function; program starts here
{
    ledc_timer_config_t timer = { // Create and configure timer structure
        .speed_mode = LEDC_LOW_SPEED_MODE, // Select low-speed mode
        .timer_num = LEDC_TIMER_0,         // Select timer 0
        .duty_resolution = LEDC_TIMER_8_BIT, // Set 8-bit resolution (0-255)
        .freq_hz = PWM_FREQ,               // Set PWM frequency to 5000 Hz
        .clk_cfg = LEDC_AUTO_CLK           // Automatically select clock source
    };

    ledc_timer_config(&timer);  // Pass timer structure address to configure timer

    ledc_channel_config_t channel = { // Create and configure channel structure
        .gpio_num = LED_PIN,           // Select GPIO 4 for PWM output
        .speed_mode = LEDC_LOW_SPEED_MODE, // Use low-speed mode
        .channel = LEDC_CHANNEL_0,     // Select LEDC channel 0
        .timer_sel = LEDC_TIMER_0,     // Connect channel to timer 0
        .duty = 0                      // Start with duty 0 (LED OFF)
    };

    ledc_channel_config(&channel); // Pass channel structure address to configure channel

    for (int i = 0; i <= MAX_DUTY; i++) // Increase duty from 0 to 255
    {
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, i); // Set new duty value

        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0); // Apply new duty value

        vTaskDelay(pdMS_TO_TICKS(DELAY_MS)); // Wait 200 ms before next brightness step
    }
}

