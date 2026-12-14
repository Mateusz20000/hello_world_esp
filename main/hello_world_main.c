/*
 * SPDX-FileCopyrightText: 2010-2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#include <stdio.h>
#include <inttypes.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_system.h"

#include "esp_log.h"
#include "esp_timer.h"
#include "esp_random.h"

// Intorducing multi-threading FreeRTOS in hello world app

static const char *TAG = "MULTI_TASK";
static const char *TAG_DELAY = "TASK_DELAY";
static const char *TAG_STACK = "STACK_CHECK";

void high_priority_task(void *pvParameter){
    int count = 0;
    ESP_LOGI(TAG, "High Priority Task started on core %d", xPortGetCoreID());

    while(1){
        count++;
        ESP_LOGI(TAG, "High Priority Task running (%d)...", count);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void low_priority_task(void *pvParameter){
    int count = 0;
    ESP_LOGI(TAG, "Low Priority Task started on core %d", xPortGetCoreID());

    while(1){
        count++;
        ESP_LOGI(TAG, "Low Priority Task running (%d)...", count);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void relative_delay_task(void *pvParameter){
    ESP_LOGI(TAG_DELAY, "Relativr Delay Task started.");
    
    while(1){
        long long time_before = esp_timer_get_time();
        ESP_LOGI(TAG_DELAY, "Relative Task executing...");
        vTaskDelay(pdMS_TO_TICKS(50 + (esp_random() % 50)));
        long long time_after = esp_timer_get_time();
        ESP_LOGI(TAG_DELAY, "Relative Task work took %lld micro seconds", time_after - time_before);
        
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void fixed_frequency_task(void *pvParameter)
{
    ESP_LOGI(TAG_DELAY, "Fixed Frequency Task started.");
    TickType_t xLastWakeTime;
    const TickType_t xFrequency = pdMS_TO_TICKS(1000);

    xLastWakeTime = xTaskGetTickCount();

    while(1) {
        long long time_before = esp_timer_get_time();
        ESP_LOGI(TAG_DELAY, "Fixed Freq Task executing...");
        vTaskDelay(pdMS_TO_TICKS(50 + (esp_random() % 50)));
        long long time_after = esp_timer_get_time();
        ESP_LOGI(TAG_DELAY, "Fixed Freq Task work took %lld micro seconds", time_after - time_before);

        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}

void recursive_function(int depth, volatile uint8_t buffer[100]){
    buffer[depth % 100] = depth;
    ESP_LOGD(TAG_STACK, "Recursion depth: %d, Stack HWM: %u bytes", depth, uxTaskGetStackHighWaterMark(NULL));
    if(depth > 0){
        recursive_function(depth - 1, buffer);
    }
}

void stack_check_task(void *pvParameter){
    ESP_LOGI(TAG_STACK, "Stack Check Task started.");
    UBaseType_t hwm_initial;

    hwm_initial = uxTaskGetStackHighWaterMark(NULL);
    ESP_LOGI(TAG_STACK, "Initial Stack High Water Mark: %u bytes", hwm_initial);

    volatile uint8_t local_buffer[512];

    local_buffer[0] = 1;
    local_buffer[511] = 2;

    UBaseType_t hwm_after_alloc = uxTaskGetStackHighWaterMark(NULL);
    ESP_LOGI(TAG_STACK, "Stack HWM after local_buffer alloc: %u bytes (Used approx %u bytes)",
             hwm_after_alloc, hwm_initial - hwm_after_alloc);

    ESP_LOGI(TAG_STACK, "Calling recursive function...");

    recursive_function(5, local_buffer);

    UBaseType_t hwm_after_func = uxTaskGetStackHighWaterMark(NULL);
    ESP_LOGI(TAG_STACK, "Stack HWM after recursive_function: %u bytes (Used approx %u bytes)",
             hwm_after_func, hwm_initial - hwm_after_func);

    ESP_LOGI(TAG_STACK, "Stack Check Task finished checks. Looping.");

    while(1) {
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

void app_main(void)
{
    printf("My first own program in ESP_STUDIO!!!\n");

    ESP_LOGI(TAG, "App Main started on core %d", xPortGetCoreID());
    ESP_LOGI(TAG_DELAY, "Starting tasks with different delay types.");
    ESP_LOGI(TAG_STACK, "Starting Stack Check Task.");

    xTaskCreate(
        high_priority_task,
        "HighPriTask",
        2048,
        NULL,
        10,
        NULL
    );
    ESP_LOGI(TAG, "High Priority Task created.");

    xTaskCreate(
        low_priority_task,
        "LowPriTask",
        2048,
        NULL,
        3,
        NULL
    );
    ESP_LOGI(TAG, "Low Priority Task created.");

    xTaskCreate(
        relative_delay_task,
        "RelativeDelay",
        3072,
        NULL,
        5,
        NULL
    );
    ESP_LOGI(TAG, "Relative Delay Task created.");

    xTaskCreate(
        fixed_frequency_task,
        "FixedFrequency",
        3072,
        NULL,
        5,
        NULL
    );
    ESP_LOGI(TAG, "Fixed Frequency Task created.");

    xTaskCreate(
        stack_check_task,
        "StackCheck",
        3072,
        NULL,
        5,
        NULL
    );

    // app_main task can continue doing other things or just exit/delete itself
    // If app_main exits, the other tasks will continue running.
    ESP_LOGI(TAG, "app_main finished creating tasks. It could now exit or do other work.");
    // For this example, let app_main just idle.
    // Note: If app_main returns, its task is deleted automatically by ESP-IDF.
    // If you want app_main to persist, it needs its own loop or blocking call.

    while(1){
        vTaskDelay(pdMS_TO_TICKS(1000));
    }


    // static const uint32_t large_constant_array[1024] = {2, 1, 3, 7};

    /* Print chip information */
    // esp_chip_info_t chip_info;
    // uint32_t flash_size;
    // esp_chip_info(&chip_info);
    // printf("This is %s chip with %d CPU core(s), %s%s%s%s%s%s, ",
    //        CONFIG_IDF_TARGET,
    //        chip_info.cores,
    //        (chip_info.features & CHIP_FEATURE_WIFI_BGN) ? "WiFi" : "",
    //        ((chip_info.features & CHIP_FEATURE_WIFI_BGN) && (chip_info.features & (CHIP_FEATURE_BT | CHIP_FEATURE_BLE))) ? "/" : "",
    //        (chip_info.features & CHIP_FEATURE_BT) ? "BT" : "",
    //        ((chip_info.features & CHIP_FEATURE_BT) && (chip_info.features & CHIP_FEATURE_BLE)) ? "/" : "",
    //        (chip_info.features & CHIP_FEATURE_BLE) ? "BLE" : "",
    //        (chip_info.features & CHIP_FEATURE_IEEE802154) ? ", 802.15.4 (Zigbee/Thread)" : "");

    // unsigned major_rev = chip_info.revision / 100;
    // unsigned minor_rev = chip_info.revision % 100;
    // printf("silicon revision v%d.%d, ", major_rev, minor_rev);
    // if(esp_flash_get_size(NULL, &flash_size) != ESP_OK) {
    //     printf("Get flash size failed");
    //     return;
    // }

    // printf("%" PRIu32 "MB %s flash\n", flash_size / (uint32_t)(1024 * 1024),
    //        (chip_info.features & CHIP_FEATURE_EMB_FLASH) ? "embedded" : "external");

    // printf("Minimum free heap size: %" PRIu32 " bytes\n", esp_get_minimum_free_heap_size());

    // for (int i = 10; i >= 0; i--) {
    //     printf("Restarting in %d seconds...\n", i);
    //     vTaskDelay(1000 / portTICK_PERIOD_MS);
    // }
    // printf("Restarting now.\n");
    // fflush(stdout);
    // esp_restart();

    // int16_t i = 0;

    // while(true){
    //     printf("Iteration number %d \n", i);
    //     i++;
    //     vTaskDelay(1000 / portTICK_PERIOD_MS);
    // }


    fflush(stdout);
    esp_restart();

}
