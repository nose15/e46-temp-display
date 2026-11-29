/*
    Version: 1.0
*/

#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include <stdlib.h>
#include "can_reader.h"
#include "freertos/projdefs.h"
#include "screen_driver.h"
#include "bluetooth_broadcast.h"

static uint8_t bmw_rgb[3] = { 255, 63, 0 };

void app_main(void) {
    twai_init();
    screen_init();
    bluetooth_broadcast_init();

    screen_change_backlight_color(bmw_rgb);

    uint8_t engine_temp = 0;
    char temp_str[16];

    while (true) {
        engine_temp = twai_get_engine_temp();

        itoa(engine_temp, temp_str, 10);

        screen_print_string_at_start(temp_str);
        bluetooth_broadcast_set_engine_temp(engine_temp);

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
