#include <stdint.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include <stdlib.h>
#include "can_reader.h"
#include "freertos/projdefs.h"
#include "screen_driver.h"

void app_main(void) {
    twai_init();
    screen_init();

    char temp_str[16];
    itoa(twai_get_engine_temp(), temp_str, 10);
    screen_print_string_at_start(temp_str);

    for (uint8_t i = 0;;i++) {
        uint8_t rgb[3] = {255 + i, 127 + i, i};
        screen_change_backlight_color(rgb);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
