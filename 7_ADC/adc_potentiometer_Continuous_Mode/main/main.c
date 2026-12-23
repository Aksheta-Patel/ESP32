#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_adc/adc_continuous.h"
#include "esp_log.h"

#define ADC_UNIT                ADC_UNIT_1
#define ADC_CHANNEL             ADC_CHANNEL_3
#define ADC_ATTEN               ADC_ATTEN_DB_12
#define ADC_BIT_WIDTH           ADC_BITWIDTH_12

#define ADC_SAMPLE_FREQ         1000
#define ADC_READ_LENGTH         256
#define ADC_BUFFER_SIZE         1024

#define ADC_MAX_VALUE           4095.0
#define ADC_REFERENCE_VOLTAGE   3.3

#define READ_DELAY              100

void app_main(void)
{
    uint8_t result[ADC_READ_LENGTH];
    uint32_t ret_num = 0;

    int total = 0;
    int count = 0;

    adc_continuous_handle_t adc_handle;

    // ADC continuous mode handle configuration
    adc_continuous_handle_cfg_t adc_config = {
        .max_store_buf_size = ADC_BUFFER_SIZE,
        .conv_frame_size = ADC_READ_LENGTH,
    };

    adc_continuous_new_handle(&adc_config, &adc_handle);

    // ADC channel configuration
    adc_digi_pattern_config_t adc_pattern = {
        .atten = ADC_ATTEN,
        .channel = ADC_CHANNEL,
        .unit = ADC_UNIT,
        .bit_width = ADC_BIT_WIDTH,
    };

    // Continuous mode configuration
    adc_continuous_config_t continuous_config = {
        .sample_freq_hz = ADC_SAMPLE_FREQ,
        .conv_mode = ADC_CONV_SINGLE_UNIT_1,
        .format = ADC_DIGI_OUTPUT_FORMAT_TYPE2,
        .pattern_num = 1,
        .adc_pattern = &adc_pattern,
    };

    adc_continuous_config(adc_handle, &continuous_config);

    // Start ADC continuous conversion
    adc_continuous_start(adc_handle);

    printf("ADC Continuous Mode Started\n");

    while (1)
    {
        // Read ADC data from DMA buffer
        esp_err_t ret = adc_continuous_read(
            adc_handle,
            result,
            ADC_READ_LENGTH,
            &ret_num,
            1000
        );

        if (ret == ESP_OK)
        {
            total = 0;
            count = 0;

            // Process ADC samples
            for (int i = 0; i < ret_num; i += SOC_ADC_DIGI_RESULT_BYTES)
            {
                adc_digi_output_data_t *data =
                    (adc_digi_output_data_t *)&result[i];

                total += data->type2.data;
                count++;
            }

            // Calculate average ADC reading
            if (count > 0)
            {
                int adc_reading = total / count;

                float voltage =
                    (adc_reading / ADC_MAX_VALUE) * ADC_REFERENCE_VOLTAGE;

                printf("ADC Reading: %d | Voltage: %.3f V\n",
                       adc_reading, voltage);
            }
        }
        else
        {
            printf("ADC Read Error: %d\n", ret);
        }

        vTaskDelay(pdMS_TO_TICKS(READ_DELAY));
    }
}