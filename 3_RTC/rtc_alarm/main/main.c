#include <stdio.h>
#include <time.h>
#include <sys/time.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define ALARM_HOUR 17
#define ALARM_MINUTE 24
#define ALARM_SECOND 28


void app_main(void)
{
    // Set initial time
    struct tm initial_time = {
        .tm_year = 2026 - 1900,
        .tm_mon = 12 - 1,
        .tm_mday = 2,
        .tm_hour = 17,
        .tm_min = 24,
        .tm_sec = 0
    };

    time_t t = mktime(&initial_time);

    struct timeval tv = {
        .tv_sec = t,
        .tv_usec = 0
    };

    settimeofday(&tv, NULL);

    printf("Polling Alarm Started\n");

    int alarm_done = 0;
    int previous_second = -1;
    while (1)
    {
        // Get current time
        time_t now = time(NULL);
        struct tm *current_time = localtime(&now);

       if (current_time->tm_sec != previous_second)
        {
            printf("Current Time: %02d:%02d:%02d\n",
                current_time->tm_hour,
                current_time->tm_min,
                current_time->tm_sec);

            previous_second = current_time->tm_sec;
        }

        // Check alarm time
         if (current_time->tm_hour == ALARM_HOUR &&
        current_time->tm_min == ALARM_MINUTE &&
        current_time->tm_sec == ALARM_SECOND &&
        alarm_done == 0)

            
        {
            printf("ALARM TRIGGERED!\n");

            alarm_done = 1;
        }

        // Check again after one second
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}