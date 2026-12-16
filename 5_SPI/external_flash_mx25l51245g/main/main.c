#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "flash.h"

#define FLASH_ADDRESS 0x000000  // Starting Flash memory address

void app_main(void)
{
    uint8_t write_data[] = "Hello External Flash"; // Data to write into Flash
    uint8_t read_data[256] = {0};                  // Buffer to store read data

    int length = strlen((char *)write_data);       // Calculate data length

    if (flash_init() != ESP_OK)                    // Initialize SPI communication
    {
        printf("Flash Initialization Failed!\n");
        return;
    }

    flash_read_id();                               // Read Flash chip ID

    flash_erase_sector(FLASH_ADDRESS);             // Erase 4KB sector

    flash_write_data(FLASH_ADDRESS, write_data, length); // Write data into Flash

    flash_read_data(FLASH_ADDRESS, read_data, length);   // Read data from Flash

    printf("\n--- FLASH READ DATA ---\n");
    printf("Received Data: %s\n", read_data);       // Display received data

    if (memcmp(write_data, read_data, length) == 0) // Compare original and received data
    {
        printf("\nDATA VERIFIED SUCCESSFULLY!\n"); // Data matches
    }
    else
    {
        printf("\nDATA VERIFICATION FAILED!\n");   // Data does not match
    }
}