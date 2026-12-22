#include <stdio.h>       // Used for printf()
#include <stdint.h>      // Provides fixed-size data types like uint32_t and uint8_t
#include <string.h>      // Provides memcpy(), memset() and memcmp()
#include <inttypes.h>    // Provides format specifiers for fixed-size integers

#include "flash.h"       // Includes external SPI Flash function declarations

#define STORE_BASE      0x400000UL  // Starting address in external Flash where records are stored
#define STORE_SIZE      4096        // Total storage area is 4 KB
#define SLOT_SIZE       16          // Each record occupies 16 bytes
#define SLOT_COUNT      (STORE_SIZE / SLOT_SIZE) // Total number of records = 4096 / 16 = 256
#define PAGE_SIZE       256         // Flash page size is 256 bytes

#define MAGIC_NUMBER    0x12345678UL // Fixed number used to identify our stored record
#define DEFAULT_VALUE   0            // Initial value when no valid record is found

// Create a structure containing all information that we want to store in Flash
typedef struct
{
    uint32_t magic_number;  // 4 bytes: identifies whether this is our record
    int32_t value;          // 4 bytes: stores the actual integer value
    uint32_t seq;            // 4 bytes: stores the record sequence number
    uint32_t crc;            // 4 bytes: stores CRC for checking data correctness
} record_t;                  // record_t is the name of this structure

static uint8_t store[STORE_SIZE]; // Creates a 4 KB RAM array to temporarily hold data read from Flash

// Calculate CRC to check whether the structure data is corrupted
static uint32_t calc_crc(record_t *r)
{
    uint8_t *p = (uint8_t *)r;       // Treat the complete structure as individual bytes
    uint32_t crc = 0xFFFFFFFF;       // Set the initial CRC value

    for (int i = 0; i < 12; i++)    // Process first 12 bytes (magic number, value and sequence)
    {
        crc ^= p[i];                // Combine the current data byte with CRC

        for (int b = 0; b < 8; b++) // Process all 8 bits of the current byte
        {
            crc = (crc >> 1) ^ (0xEDB88320 & (0 - (crc & 1))); // Calculate the next CRC value
        }
    }

    return ~crc;                    // Invert CRC and return the final result
}

// Check whether the structure contains valid data
static int record_valid(record_t *r)
{
    return (r->magic_number == MAGIC_NUMBER && // Check whether the magic number matches
            r->crc == calc_crc(r));            // Check whether the stored CRC matches calculated CRC
}

// Read the complete 4 KB storage area from external Flash into RAM
static esp_err_t load_store(void)
{
    for (int i = 0; i < STORE_SIZE; i += PAGE_SIZE) // Read 256 bytes at a time until all 4 KB are read
    {
        if (flash_read_data(STORE_BASE + i, &store[i], PAGE_SIZE) != ESP_OK) // Read Flash data into RAM
        {
            return ESP_FAIL; // Stop and report failure if reading fails
        }
    }

    return ESP_OK; // Return success after reading the complete 4 KB
}

// Search all slots and find the latest valid structure
static int find_latest(record_t *best)
{
    int index = -1; // -1 means no valid record has been found yet

    for (int i = 0; i < SLOT_COUNT; i++) // Check all 256 record slots
    {
        record_t r; // Create a temporary structure to hold one record

        memcpy(&r, &store[i * SLOT_SIZE], sizeof(r)); // Copy 16 bytes from RAM into the temporary structure

        if (record_valid(&r) && (index == -1 || r.seq > best->seq)) // Check validity and compare sequence numbers
        {
            *best = r; // Save this record as the latest valid record
            index = i; // Remember the slot number where this record was found
        }
    }

    return index; // Return the slot number of the latest valid record, or -1 if none exists
}

// Find the next empty slot where a new record can be saved
static int find_free_slot(int index)
{
    for (int i = index + 1; i < SLOT_COUNT; i++) // Start searching after the latest valid record
    {
        int blank = 1; // Assume the slot is empty initially

        for (int j = 0; j < SLOT_SIZE; j++) // Check all 16 bytes of this slot
        {
            if (store[i * SLOT_SIZE + j] != 0xFF) // Flash erased memory contains 0xFF
            {
                blank = 0; // Mark the slot as occupied
                break;    // Stop checking this slot
            }
        }

        if (blank) // If all 16 bytes are 0xFF, the slot is empty
        {
            return i; // Return the empty slot number
        }
    }

    return -1; // Return -1 if no empty slot is available
}

// Save a new structure into external SPI Flash
static esp_err_t append_record(record_t *r, int index)
{
    record_t verify; // Create a structure to hold data read back from Flash

    int slot = find_free_slot(index); // Find the next available empty slot

    // Erase the sector if no empty slot is available
    if (slot == -1)
    {
        printf("Store full, erasing sector...\n"); // Display message when storage is full

        if (flash_erase_sector(STORE_BASE) != ESP_OK) // Erase the 4 KB sector starting at STORE_BASE
        {
            return ESP_FAIL; // Stop if sector erase fails
        }

        memset(store, 0xFF, STORE_SIZE); // Update RAM copy to show that all bytes are erased
        slot = 0; // Start storing again from the first slot
    }

    r->crc = calc_crc(r); // Calculate CRC and store it inside the structure

    uint32_t address = STORE_BASE + slot * SLOT_SIZE; // Calculate the Flash address of the selected slot

    // Send the complete 16-byte structure to external Flash
    if (flash_write_data(address, (uint8_t *)r, sizeof(*r)) != ESP_OK) // Write structure bytes into Flash
    {
        return ESP_FAIL; // Stop if writing fails
    }

    // Read the written structure back from Flash and verify it
    if (flash_read_data(address, (uint8_t *)&verify, sizeof(verify)) != ESP_OK || // Read the 16 bytes back
        memcmp(r, &verify, sizeof(*r)) != 0) // Compare written data with the data read back
    {
        printf("Structure Verification Failed!\n"); // Display error if the data does not match
        return ESP_FAIL; // Return failure
    }

    printf("Saved in slot %d\n", slot); // Display the slot number where the record was saved

    return ESP_OK; // Return success after writing and verification
}

// Main application starts running here
void app_main(void)
{
    record_t current; // Structure to hold the previous record read from Flash
    record_t next;    // Structure to hold the new record that we want to save

    printf("\nESP32 START\n"); // Display program starting message

    // Initialize communication between ESP32 and external SPI Flash
    if (flash_init() != ESP_OK) // Check whether SPI Flash initialization succeeded
    {
        printf("Flash Initialization Failed!\n"); // Display initialization error
        return; // Stop the application
    }

    flash_read_id(); // Read and display the Flash chip identification number

    // Read previously stored structures from external Flash
    if (load_store() != ESP_OK) // Load the complete 4 KB Flash area into RAM
    {
        printf("Flash Read Failed!\n"); // Display reading error
        return; // Stop the application
    }

    int index = find_latest(&current); // Find the latest valid record and store it in current

    memset(&next, 0, sizeof(next)); // Set all bytes of the new structure to zero
    next.magic_number = MAGIC_NUMBER; // Set the identification number in the new structure

    // Check whether this is the first time the program is running
    if (index == -1) // No valid previous record was found
    {
        printf("\nFirst Time: Invalid Structure!\n"); // Display first-time message

        next.value = DEFAULT_VALUE; // Set the initial value to 0
        next.seq = 1;                // Set the first sequence number to 1
    }
    else // A valid previous record was found
    {
        printf("\nExisting Structure Found!\n"); // Display that previous data exists
        printf("Previous Value: %" PRId32 " (seq %" PRIu32 ")\n",
               current.value, current.seq); // Display previous value and sequence number

        next.value = current.value + 1; // Increase the previous value by 1
        next.seq = current.seq + 1;      // Increase the sequence number by 1
    }

    // Save the new structure into external Flash
    if (append_record(&next, index) != ESP_OK) // Calculate CRC, write data and verify it
    {
        printf("Save Failed!\n"); // Display saving error
        return; // Stop the application
    }

    printf("Current Value: %" PRId32 "\n", next.value); // Display the newly saved value
    printf("\nFinal Validation Successful!\n"); // Display final success message
}