#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

#define ADC_UNIT                ADC_UNIT_1
#define ADC_CHANNEL             ADC_CHANNEL_3
#define ADC_ATTEN               ADC_ATTEN_DB_12
#define ADC_BIT_WIDTH           ADC_BITWIDTH_12

#define ADC_MAX_VALUE           4095.0
#define ADC_REFERENCE_VOLTAGE   3.3

#define READ_DELAY              1000

void app_main(void)
{
    int adc_reading = 0;
    float voltage = 0.0;

    // Create ADC unit handle
    adc_oneshot_unit_handle_t adc_handle;

    adc_oneshot_unit_init_cfg_t init_config = {
        .unit_id = ADC_UNIT,
    };

    adc_oneshot_new_unit(&init_config, &adc_handle);

    // Configure ADC channel
    adc_oneshot_chan_cfg_t channel_config = {
        .atten = ADC_ATTEN,
        .bitwidth = ADC_BIT_WIDTH,
    };

    adc_oneshot_config_channel(adc_handle, ADC_CHANNEL, &channel_config);

    while (1)
    {
        // Read ADC value
        esp_err_t ret = adc_oneshot_read(adc_handle, ADC_CHANNEL, &adc_reading);

        if (ret == ESP_OK)
        {
            // Convert digital value into estimated voltage
            voltage = (adc_reading / ADC_MAX_VALUE) * ADC_REFERENCE_VOLTAGE;

            printf("Potentiometer ADC Reading: %d\n", adc_reading);
            printf("Estimated Voltage: %.3f V\n", voltage);
        }
        else
        {
            printf("ADC Read Error: %d\n", ret);
        }

        vTaskDelay(pdMS_TO_TICKS(READ_DELAY));
    }
}