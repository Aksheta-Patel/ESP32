#ifndef SD_CARD_H
#define SD_CARD_H

#include "esp_err.h"

esp_err_t sd_card_mount(void);
void sd_card_file_operations(void);
void sd_card_unmount(void);

#endif