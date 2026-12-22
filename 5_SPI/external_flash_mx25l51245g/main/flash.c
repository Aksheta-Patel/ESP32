#include <stdio.h>                  // Used for printf()
#include <stdint.h>                 // Provides uint8_t, uint32_t data types
#include <string.h>                 // Provides memcpy() to copy data

#include "flash.h"                  // Includes Flash function declarations
#include "driver/spi_master.h"      // Provides ESP-IDF SPI communication functions
#include "driver/gpio.h"            // Provides GPIO configuration functions
#include "freertos/FreeRTOS.h"      // Provides FreeRTOS functions
#include "freertos/task.h"          // Provides vTaskDelay()

// ---------------- SPI CONFIGURATION ----------------

#define SPI_HOST        SPI2_HOST   // Select SPI2 hardware controller

#define MOSI_PIN        11          // ESP32 sends data to Flash through this pin
#define MISO_PIN        13          // ESP32 receives data from Flash through this pin
#define CLK_PIN         12          // Clock signal synchronizes SPI communication
#define CS_PIN          5           // Selects the external Flash chip

#define WP_PIN          14          // Write Protect pin; HIGH disables hardware protection
#define RESET_PIN       9           // Reset pin; HIGH keeps Flash out of reset

// ---------------- FLASH COMMANDS ----------------

#define CMD_READ        0x03        // Command to read data from Flash
#define CMD_WRITE       0x02        // Command to program/write data into Flash
#define CMD_ERASE       0x20        // Command to erase one 4 KB sector
#define CMD_WREN        0x06        // Command to enable writing and erasing
#define CMD_RDSR        0x05        // Command to read Flash status register
#define CMD_RDID        0x9F        // Command to read Flash identification
#define CMD_EXIT_4BYTE  0xE9        // Command to exit 4-byte address mode

// ---------------- FLASH MEMORY SIZES ----------------

#define FLASH_PAGE_SIZE   256       // One Flash page contains 256 bytes
#define FLASH_SECTOR_SIZE 4096      // One Flash sector contains 4096 bytes (4 KB)

static spi_device_handle_t spi;     // Handle used to communicate with the Flash device

// ---------------- READ FLASH STATUS ----------------

// Read the status register to check whether Flash is busy or ready
// Bit 0 = WIP (1 means busy, 0 means ready)
// Bit 1 = WEL (1 means write enabled, 0 means write disabled)

static esp_err_t read_status(uint8_t *status)
{
    uint8_t tx[2] = {CMD_RDSR, 0x00}; // Send status-read command followed by a dummy byte
    uint8_t rx[2] = {0};              // Array to receive Flash response

    spi_transaction_t t = {            // Create one SPI communication transaction
        .length = 16,                  // Transfer 16 bits = 2 bytes
        .tx_buffer = tx,               // Send command and dummy byte
        .rx_buffer = rx                // Store received bytes here
    };

    esp_err_t ret = spi_device_transmit(spi, &t); // Send command and receive status

    if (ret == ESP_OK)                 // Check whether SPI communication succeeded
    {
        *status = rx[1];               // Second received byte contains status register value
    }

    return ret;                        // Return communication result
}

// ---------------- SEND SINGLE COMMAND ----------------

// Send one 8-bit command to the Flash chip

static esp_err_t send_command(uint8_t command)
{
    spi_transaction_t t = {            // Create SPI transaction
        .length = 8,                   // Send only 8 bits = 1 byte
        .tx_buffer = &command          // Send the command byte
    };

    return spi_device_transmit(spi, &t); // Transmit command to Flash and return result
}

// ---------------- ENABLE FLASH WRITING ----------------

// Flash requires WREN before every write or erase operation

static esp_err_t write_enable(void)
{
    uint8_t status;                    // Variable to store Flash status

    if (send_command(CMD_WREN) != ESP_OK) // Send WREN command (0x06)
    {
        return ESP_FAIL;               // Stop if command transmission fails
    }

    if (read_status(&status) != ESP_OK) // Read status register after WREN
    {
        return ESP_FAIL;               // Stop if status reading fails
    }

    if ((status & 0x02) == 0)          // Check bit 1 (WEL) to see whether writing is enabled
    {
        printf("Write Enable Failed!\n"); // Display error if WEL is not set
        return ESP_FAIL;               // Return failure
    }

    return ESP_OK;                     // Writing is enabled successfully
}

// ---------------- WAIT FOR FLASH ----------------

// Wait until Flash finishes its internal write or erase operation

static esp_err_t wait_flash(void)
{
    uint8_t status;                    // Stores current Flash status

    for (int i = 0; i < 500; i++)     // Check Flash status up to 500 times
    {
        if (read_status(&status) != ESP_OK) // Read status register
        {
            return ESP_FAIL;           // Stop if status reading fails
        }

        if ((status & 0x01) == 0)     // Check bit 0 (WIP); zero means Flash is ready
        {
            return ESP_OK;             // Flash operation is completed
        }

        vTaskDelay(pdMS_TO_TICKS(10)); // Wait 10 milliseconds before checking again
    }

    printf("Flash Busy Timeout!\n");   // Display message if Flash remains busy too long

    return ESP_ERR_TIMEOUT;            // Return timeout error
}

// ---------------- INITIALIZE SPI AND FLASH ----------------

// Configure GPIO pins and initialize SPI communication

esp_err_t flash_init(void)
{
    // Configure WP and RESET pins as output pins

    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << WP_PIN) | (1ULL << RESET_PIN), // Select GPIO14 and GPIO9
        .mode = GPIO_MODE_OUTPUT,       // Configure both pins as outputs
        .pull_up_en = GPIO_PULLUP_DISABLE, // Disable internal pull-up
        .pull_down_en = GPIO_PULLDOWN_DISABLE, // Disable internal pull-down
        .intr_type = GPIO_INTR_DISABLE  // Disable GPIO interrupts
    };

    if (gpio_config(&io_conf) != ESP_OK) // Apply GPIO configuration
    {
        return ESP_FAIL;                // Stop if GPIO configuration fails
    }

    gpio_set_level(WP_PIN, 1);          // Set WP HIGH to disable hardware write protection
    gpio_set_level(RESET_PIN, 1);       // Set RESET HIGH to keep Flash running normally

    // Configure SPI communication pins

    spi_bus_config_t bus = {
        .mosi_io_num = MOSI_PIN,        // Set MOSI pin to GPIO11
        .miso_io_num = MISO_PIN,        // Set MISO pin to GPIO13
        .sclk_io_num = CLK_PIN,         // Set clock pin to GPIO12
        .quadwp_io_num = -1,            // Quad WP pin is not used
        .quadhd_io_num = -1,            // Quad HOLD pin is not used
        .max_transfer_sz = FLASH_PAGE_SIZE + 4 // Maximum transfer size = 256 data bytes + 4 command/address bytes
    };

    // Configure external Flash as an SPI device

    spi_device_interface_config_t device = {
        .clock_speed_hz = 100000,       // SPI clock speed = 100 KHz
        .mode = 0,                      // SPI Mode 0: CPOL = 0 and CPHA = 0
        .spics_io_num = CS_PIN,         // Use GPIO5 as chip-select pin
        .queue_size = 1                 // Allow one queued SPI transaction
    };

    esp_err_t ret = spi_bus_initialize(
        SPI_HOST, &bus, SPI_DMA_CH_AUTO  // Initialize SPI2 bus and automatically select DMA
    );

    if (ret != ESP_OK)                  // Check whether SPI bus initialization succeeded
    {
        return ret;                     // Return error if initialization failed
    }

    ret = spi_bus_add_device(SPI_HOST, &device, &spi); // Connect Flash device to SPI bus

    if (ret != ESP_OK)                  // Check whether device registration succeeded
    {
        return ret;                     // Return error if device registration failed
    }

    // Exit 4-byte address mode

    ret = send_command(CMD_EXIT_4BYTE); // Send command 0xE9 to return to 3-byte address mode

    if (ret != ESP_OK)                  // Check whether command transmission succeeded
    {
        return ret;                     // Return error if command fails
    }

    printf("Flash Initialized Successfully!\n"); // Display initialization success

    return ESP_OK;                      // Initialization completed
}

// ---------------- READ FLASH ID ----------------

// Read the manufacturer and device identification bytes

void flash_read_id(void)
{
    uint8_t tx[4] = {CMD_RDID, 0, 0, 0}; // Send RDID command and three dummy bytes
    uint8_t rx[4] = {0};                 // Receive four bytes from Flash

    spi_transaction_t t = {
        .length = 32,                    // Transfer 32 bits = 4 bytes
        .tx_buffer = tx,                 // Send RDID command and dummy bytes
        .rx_buffer = rx                  // Receive identification response
    };

    if (spi_device_transmit(spi, &t) != ESP_OK) // Send command and receive ID
    {
        printf("Flash ID Read Failed!\n"); // Display error
        return;                           // Stop this function
    }

    printf("\nFLASH ID: %02X %02X %02X\n",
           rx[1], rx[2], rx[3]);          // Display three identification bytes

    if (rx[1] == 0xC2 &&                 // Check manufacturer ID
        rx[2] == 0x20 &&                 // Check memory type
        rx[3] == 0x1A)                   // Check device capacity ID
    {
        printf("MX25L51245G Detected!\n"); // Flash chip matches expected ID
    }
    else
    {
        printf("Unexpected Flash ID!\n"); // Display message if ID does not match
    }
}

// ---------------- READ DATA FROM FLASH ----------------

// Read data from a particular Flash address into ESP32 memory

esp_err_t flash_read_data(uint32_t address, uint8_t *data, int length)
{
    // Check whether input address, buffer and length are valid

    if (data == NULL || length <= 0 ||  // Data buffer must exist and length must be positive
        length > FLASH_PAGE_SIZE ||      // Maximum read length in this function is 256 bytes
        address > 0xFFFFFF ||            // Address must fit in 3 bytes
        (uint32_t)length > 0x1000000 - address) // Make sure reading does not exceed 16 MB address range
    {
        return ESP_ERR_INVALID_ARG;      // Return error for invalid input
    }

    uint8_t tx[FLASH_PAGE_SIZE + 4] = {0}; // Buffer for command, address and dummy transmit bytes
    uint8_t rx[FLASH_PAGE_SIZE + 4] = {0}; // Buffer for received command/address and Flash data

    // Prepare READ command and 3-byte address

    tx[0] = CMD_READ;                    // First byte is READ command (0x03)
    tx[1] = (address >> 16) & 0xFF;      // Second byte is address bits 23 to 16
    tx[2] = (address >> 8) & 0xFF;       // Third byte is address bits 15 to 8
    tx[3] = address & 0xFF;              // Fourth byte is address bits 7 to 0

    spi_transaction_t t = {
        .length = (length + 4) * 8,      // Transfer command + 3 address bytes + requested data bytes
        .tx_buffer = tx,                 // Send READ command, address and dummy bytes
        .rx_buffer = rx                  // Receive Flash response
    };

    esp_err_t ret = spi_device_transmit(spi, &t); // Perform SPI read transaction

    if (ret != ESP_OK)                   // Check whether SPI transaction succeeded
    {
        return ret;                      // Return communication error
    }

    // First 4 received bytes correspond to command/address phase.
    // Actual Flash data starts at rx[4].

    memcpy(data, &rx[4], length);        // Copy received Flash data into the caller's buffer

    return ESP_OK;                       // Data read successfully
}

// ---------------- ERASE ONE 4 KB SECTOR ----------------

// Erase one complete 4 KB sector from Flash

esp_err_t flash_erase_sector(uint32_t address)
{
    // Check that address is valid and aligned to a 4 KB sector boundary

    if (address > 0xFFFFFF ||            // Address must fit in 3 bytes
        address % FLASH_SECTOR_SIZE != 0 || // Address must be a multiple of 4096
        address > 0x1000000 - FLASH_SECTOR_SIZE) // Sector must remain within 16 MB range
    {
        return ESP_ERR_INVALID_ARG;      // Return error for invalid address
    }

    uint8_t tx[4] = {
        CMD_ERASE,                       // First byte is Sector Erase command (0x20)
        (address >> 16) & 0xFF,          // Send address bits 23 to 16
        (address >> 8) & 0xFF,           // Send address bits 15 to 8
        address & 0xFF                   // Send address bits 7 to 0
    };

    uint8_t verify[FLASH_PAGE_SIZE];     // Temporary buffer to check erased data

    // Wait until Flash is ready before starting erase

    if (wait_flash() != ESP_OK)
    {
        return ESP_FAIL;                 // Stop if Flash is busy or status read fails
    }

    // Enable writing before erase

    if (write_enable() != ESP_OK)        // Send WREN and check WEL bit
    {
        return ESP_FAIL;                 // Stop if write enable fails
    }

    // Send Sector Erase command and address

    spi_transaction_t t = {
        .length = 32,                    // Send 4 bytes = command + 3-byte address
        .tx_buffer = tx                  // Send erase command and address
    };

    if (spi_device_transmit(spi, &t) != ESP_OK) // Start sector erase operation
    {
        return ESP_FAIL;                 // Stop if command transmission fails
    }

    // Wait until Flash finishes erasing the sector

    if (wait_flash() != ESP_OK)
    {
        return ESP_FAIL;                 // Stop if erase does not finish successfully
    }

    // Verify that all 4096 bytes contain 0xFF after erase

    for (int i = 0; i < FLASH_SECTOR_SIZE; i += FLASH_PAGE_SIZE) // Check 256 bytes at a time
    {
        if (flash_read_data(address + i, verify, FLASH_PAGE_SIZE) != ESP_OK) // Read one 256-byte portion
        {
            return ESP_FAIL;             // Stop if reading fails
        }

        for (int j = 0; j < FLASH_PAGE_SIZE; j++) // Check each byte in the received data
        {
            if (verify[j] != 0xFF)       // Erased Flash should contain 0xFF
            {
                printf("Sector Erase Verification Failed!\n"); // Display erase verification error
                return ESP_FAIL;         // Return failure
            }
        }
    }

    printf("Sector Erased Successfully!\n"); // Display successful erase message

    return ESP_OK;                        // Erase and verification completed
}

// ---------------- WRITE DATA INTO FLASH ----------------

// Write data from ESP32 RAM into external SPI Flash

esp_err_t flash_write_data(uint32_t address, uint8_t *data, int length)
{
    // Check whether address, buffer and length are valid

    if (data == NULL || length <= 0 ||  // Data buffer must exist and length must be positive
        length > FLASH_PAGE_SIZE ||      // Maximum write length is 256 bytes
        address > 0xFFFFFF ||            // Address must fit in 3 bytes
        (uint32_t)length > 0x1000000 - address) // Make sure writing does not exceed 16 MB address range
    {
        return ESP_ERR_INVALID_ARG;      // Return error for invalid input
    }

    // Flash cannot program data across a 256-byte page boundary

    if ((address % FLASH_PAGE_SIZE) + length > FLASH_PAGE_SIZE) // Check whether data crosses into next page
    {
        printf("Data Crosses Page Boundary!\n"); // Display page boundary error
        return ESP_ERR_INVALID_ARG;      // Reject this write operation
    }

    uint8_t tx[FLASH_PAGE_SIZE + 4] = {0}; // Buffer for command, address and data

    // Prepare WRITE command and 3-byte address

    tx[0] = CMD_WRITE;                   // First byte is Page Program command (0x02)
    tx[1] = (address >> 16) & 0xFF;      // Send address bits 23 to 16
    tx[2] = (address >> 8) & 0xFF;       // Send address bits 15 to 8
    tx[3] = address & 0xFF;              // Send address bits 7 to 0

    // Copy structure data after command and address

    memcpy(&tx[4], data, length);        // Place actual data after the first four bytes

    // Wait until Flash is ready before writing

    if (wait_flash() != ESP_OK)
    {
        return ESP_FAIL;                 // Stop if Flash is busy or status read fails
    }

    // Enable writing before programming data

    if (write_enable() != ESP_OK)        // Send WREN and check WEL bit
    {
        return ESP_FAIL;                 // Stop if write enable fails
    }

    // Send WRITE command, address and data to Flash

    spi_transaction_t t = {
        .length = (length + 4) * 8,      // Total bits = command + address + data
        .tx_buffer = tx                  // Send prepared bytes to Flash
    };

    if (spi_device_transmit(spi, &t) != ESP_OK) // Start Flash page programming
    {
        return ESP_FAIL;                 // Stop if SPI transmission fails
    }

    // Wait until Flash finishes programming data

    if (wait_flash() != ESP_OK)
    {
        return ESP_FAIL;                 // Stop if programming does not finish
    }

    printf("Data Write Completed!\n");   // Display successful write message

    return ESP_OK;                       // Write operation completed
}