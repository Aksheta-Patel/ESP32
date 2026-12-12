#include "spi.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"

#define MOSI_PIN GPIO_NUM_11
#define MISO_PIN GPIO_NUM_13
#define SCLK_PIN GPIO_NUM_12
#define CS_PIN   GPIO_NUM_10

static spi_device_handle_t spi;

esp_err_t spi_init(void)
{
    spi_bus_config_t bus_config = {
        .mosi_io_num = MOSI_PIN,
        .miso_io_num = MISO_PIN,
        .sclk_io_num = SCLK_PIN,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 32
    };

    spi_device_interface_config_t device_config = {
        .clock_speed_hz = 1000000,
        .mode = 0,
        .spics_io_num = CS_PIN,
        .queue_size = 1
    };

    esp_err_t ret = spi_bus_initialize(SPI2_HOST, &bus_config, SPI_DMA_DISABLED);

    if (ret != ESP_OK)
        return ret;

    return spi_bus_add_device(SPI2_HOST, &device_config, &spi);
}

// SPI WRITE FUNCTION
esp_err_t spi_write(uint8_t *data, int length)
{
    spi_transaction_t transaction = {0};

    transaction.length = length * 8;
    transaction.tx_buffer = data;

    return spi_device_transmit(spi, &transaction);
}

// SPI READ FUNCTION
esp_err_t spi_read(uint8_t *data, int length)
{
    spi_transaction_t transaction = {0};

    transaction.length = length * 8;
    transaction.rxlength = length * 8;
    transaction.rx_buffer = data;

    return spi_device_transmit(spi, &transaction);
}