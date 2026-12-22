#include <stdio.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <sys/unistd.h>
#include <dirent.h>

#include "esp_log.h"
#include "esp_spiffs.h"

#define WRITE_FILE  "/spiffs/data.txt"
#define OLD_FILE    "/spiffs/old.txt"
#define NEW_FILE    "/spiffs/new.txt"

static const char *TAG = "SPIFFS";

bool file_exists(const char *filename)
{
    struct stat buffer;
    return (stat(filename, &buffer) == 0);
}

void app_main(void)
{
    printf("\n===== SPIFFS FILE OPERATIONS =====\n");

    // 1. Mount SPIFFS
    esp_vfs_spiffs_conf_t conf = {
        .base_path = "/spiffs",
        .partition_label = NULL,
        .max_files = 5,
        .format_if_mount_failed = true
    };

    if (esp_vfs_spiffs_register(&conf) != ESP_OK)
    {
        ESP_LOGE(TAG, "Mount failed");
        return;
    }

    printf("\nSPIFFS Mounted Successfully!\n");

    // 2. Get partition information
    size_t total = 0, used = 0;

    esp_spiffs_info(NULL, &total, &used);

    printf("Total Size: %d bytes\n", (int)total);
    printf("Used Size: %d bytes\n", (int)used);

    // 3. Write file
    printf("\n1. WRITE FILE\n");

    FILE *f = fopen(WRITE_FILE, "w");

    if (f != NULL)
    {
        fprintf(f, "ESP32 SPIFFS File Storage\n");
        fprintf(f, "Temperature: 28.5 C\n");
        fclose(f);

        printf("Data written successfully!\n");
    }

    // 4. Check file
    printf("\n2. CHECK FILE\n");

    if (file_exists(WRITE_FILE))
        printf("File exists!\n");
    else
        printf("File does not exist!\n");

    // 5. Append file
    printf("\n3. APPEND FILE\n");

    f = fopen(WRITE_FILE, "a");

    if (f != NULL)
    {
        fprintf(f, "Humidity: 65.2 %%\n");
        fclose(f);

        printf("Data appended successfully!\n");
    }

    // 6. Read file
    printf("\n4. READ FILE\n");

    f = fopen(WRITE_FILE, "r");

    if (f != NULL)
    {
        char line[100];

        while (fgets(line, sizeof(line), f) != NULL)
            printf("%s", line);

        fclose(f);
    }

    // 7. Create old file
    printf("\n5. CREATE OLD FILE\n");

    f = fopen(OLD_FILE, "w");

    if (f != NULL)
    {
        fprintf(f, "This file will be renamed.\n");
        fclose(f);

        printf("Old file created!\n");
    }

    // 8. Rename file
    printf("\n6. RENAME FILE\n");

    if (file_exists(OLD_FILE))
    {
        if (rename(OLD_FILE, NEW_FILE) == 0)
            printf("File renamed successfully!\n");
    }

    // 9. Delete file
    printf("\n7. DELETE FILE\n");

    if (file_exists(NEW_FILE))
    {
        if (unlink(NEW_FILE) == 0)
            printf("File deleted successfully!\n");
    }

    // 10. List files
    printf("\n8. LIST FILES\n");

    DIR *d = opendir("/spiffs");

    if (d != NULL)
    {
        struct dirent *dir;

        while ((dir = readdir(d)) != NULL)
            printf("File: %s\n", dir->d_name);

        closedir(d);
    }

    // 11. Unmount SPIFFS
    printf("\n9. UNMOUNT SPIFFS\n");

    esp_vfs_spiffs_unregister(NULL);

    printf("SPIFFS Unmounted Successfully!\n");
}