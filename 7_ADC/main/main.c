#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

void app_main(void)
{
    int adc_reading = 0; // Store raw ADC reading from 0-4095
    float voltage = 0.0; // Store calculated voltage

    // Create ADC unit handle
    adc_oneshot_unit_handle_t adc_handle; // ID to communicate with ADC driver

    adc_oneshot_unit_init_cfg_t init_config = {
        .unit_id = ADC_UNIT_1,
    };

    adc_oneshot_new_unit(&init_config, &adc_handle);

    // Configure ADC channel GPIO4 = ADC1_CHANNEL_3
    adc_oneshot_chan_cfg_t channel_config = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_12,
    };

    adc_oneshot_config_channel(adc_handle, ADC_CHANNEL_3, &channel_config);

    while (1)
    {
        // Read ADC value
        esp_err_t ret = adc_oneshot_read(adc_handle, ADC_CHANNEL_3, &adc_reading);

        if (ret == ESP_OK)
        {
            // Convert digital value into estimated voltage
            voltage = (adc_reading / 4095.0) * 3.3;

            printf("Potentiometer ADC Reading: %d\n", adc_reading);
            printf("Estimated Voltage: %.3f V\n", voltage);
        }
        else
        {
            printf("ADC Read Error: %d\n", ret);
        }

        vTaskDelay(pdMS_TO_TICKS(1000)); // Delay between next cycle
    }
}