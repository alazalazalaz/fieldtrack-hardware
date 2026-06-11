#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"

#define BLINK_GPIO 48  // ESP32-S3-DevKitC-1 板载 LED

static const char *TAG = "blink";

void app_main(void)
{
    ESP_LOGI(TAG, "Blink started on GPIO %d", BLINK_GPIO);

    // 初始化 GPIO
    gpio_reset_pin(BLINK_GPIO);
    gpio_set_direction(BLINK_GPIO, GPIO_MODE_OUTPUT);

    while (1) {
        // 点亮
        gpio_set_level(BLINK_GPIO, 1);
        ESP_LOGI(TAG, "GPIO48 = HIGH");
        vTaskDelay(3000 / portTICK_PERIOD_MS);
    }
}
