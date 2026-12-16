#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "flash.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define SPI_HOST SPI2_HOST

#define MOSI_PIN 11 // MOSI pin
#define MISO_PIN 13 // MISO pin
#define CLK_PIN  12 // Clock pin
#define CS_PIN   5  // Chip Select pin

#define WP_PIN    14 // Write Protect pin
#define RESET_PIN 9  // Reset pin

#define CMD_READ_ID      0x9F // Read Flash ID
#define CMD_WRITE_ENABLE 0x06 // Enable writing
#define CMD_READ_STATUS  0x05 // Read status register
#define CMD_ERASE        0x20 // Erase 4KB sector
#define CMD_WRITE        0x02 // Write data
#define CMD_READ         0x03 // Read data

static spi_device_handle_t spi; // SPI device handle


// Send one command
static void send_command(uint8_t command)
{
    spi_transaction_t t = {
        .length = 8,
        .tx_buffer = &command
    };

    spi_device_transmit(spi, &t); // Send command
}


// Read status register
static uint8_t read_status(void)
{
    uint8_t tx[2] = {CMD_READ_STATUS, 0};
    uint8_t rx[2] = {0};

    spi_transaction_t t = {
        .length = 16,
        .tx_buffer = tx,
        .rx_buffer = rx
    };

    spi_device_transmit(spi, &t); // Read status

    return rx[1]; // Return status byte
}


// Wait until Flash is ready
static void wait_flash(void)
{
    while (read_status() & 0x01) // Check WIP bit
        vTaskDelay(pdMS_TO_TICKS(10)); // Wait 10 ms
}


// Initialize SPI
esp_err_t flash_init(void)
{
    gpio_set_direction(WP_PIN, GPIO_MODE_OUTPUT);
    gpio_set_direction(RESET_PIN, GPIO_MODE_OUTPUT);

    gpio_set_level(WP_PIN, 1); // Keep WP high
    gpio_set_level(RESET_PIN, 1); // Keep RESET high

    spi_bus_config_t bus = {
        .mosi_io_num = MOSI_PIN,
        .miso_io_num = MISO_PIN,
        .sclk_io_num = CLK_PIN,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096
    };

    spi_device_interface_config_t device = {
        .clock_speed_hz = 100000, // SPI speed: 100 kHz
        .mode = 0, // SPI Mode 0
        .spics_io_num = CS_PIN,
        .queue_size = 1
    };

    esp_err_t ret = spi_bus_initialize(SPI_HOST, &bus, SPI_DMA_CH_AUTO);

    if (ret != ESP_OK)
        return ret; // Check SPI initialization

    return spi_bus_add_device(SPI_HOST, &device, &spi); // Add Flash device
}


// Read Flash ID
void flash_read_id(void)
{
    uint8_t tx[4] = {CMD_READ_ID, 0, 0, 0};
    uint8_t rx[4] = {0};

    spi_transaction_t t = {
        .length = 32,
        .tx_buffer = tx,
        .rx_buffer = rx
    };

    spi_device_transmit(spi, &t); // Read chip ID

    printf("\nFLASH ID: %02X %02X %02X\n", rx[1], rx[2], rx[3]);
}


// Erase 4KB sector
void flash_erase_sector(uint32_t address)
{
    uint8_t tx[4] = {
        CMD_ERASE,
        (address >> 16) & 0xFF,
        (address >> 8) & 0xFF,
        address & 0xFF
    };

    wait_flash(); // Wait until Flash is ready
    send_command(CMD_WRITE_ENABLE); // Enable writing

    if (!(read_status() & 0x02)) // Check WEL bit
    {
        printf("Write Enable Failed!\n");
        return;
    }

    spi_transaction_t t = {
        .length = 32,
        .tx_buffer = tx
    };

    spi_device_transmit(spi, &t); // Send erase command

    vTaskDelay(pdMS_TO_TICKS(500)); // Wait for sector erase
    wait_flash(); // Wait until erase completes

    uint8_t erased[8] = {0};

    flash_read_data(address, erased, 8); // Read erased memory

    printf("\nErased Data: ");

    for (int i = 0; i < 8; i++)
        printf("%02X ", erased[i]); // Print erased bytes

    printf("\n");
}


// Write data
void flash_write_data(uint32_t address, uint8_t *data, int length)
{
    if (length <= 0 || length > 256)
        return; // Check data length

    uint8_t tx[260];

    tx[0] = CMD_WRITE;
    tx[1] = (address >> 16) & 0xFF;
    tx[2] = (address >> 8) & 0xFF;
    tx[3] = address & 0xFF;

    memcpy(&tx[4], data, length); // Copy data after command and address

    wait_flash(); // Wait until Flash is ready
    send_command(CMD_WRITE_ENABLE); // Enable writing

    if (!(read_status() & 0x02)) // Check WEL bit
    {
        printf("Write Enable Failed!\n");
        return;
    }

    spi_transaction_t t = {
        .length = (length + 4) * 8,
        .tx_buffer = tx
    };

    spi_device_transmit(spi, &t); // Send data to Flash

    wait_flash(); // Wait until programming completes

    printf("Data Written Successfully!\n");
}


// Read data
void flash_read_data(uint32_t address, uint8_t *data, int length)
{
    if (data == NULL || length <= 0 || length > 256)
        return; // Check input and length

    uint8_t tx[260] = {0};
    uint8_t rx[260] = {0};

    tx[0] = CMD_READ;
    tx[1] = (address >> 16) & 0xFF;
    tx[2] = (address >> 8) & 0xFF;
    tx[3] = address & 0xFF;

    spi_transaction_t t = {
        .length = (length + 4) * 8,
        .tx_buffer = tx,
        .rx_buffer = rx
    };

    spi_device_transmit(spi, &t); // Receive data from Flash

    memcpy(data, &rx[4], length); // Copy received data into read buffer
}