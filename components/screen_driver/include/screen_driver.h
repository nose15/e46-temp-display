#pragma once

#include <stdint.h>

void screen_init();
void screen_print_character(char character, uint8_t posY, uint8_t posX);
void screen_print_string_at_start(const char * str);
void screen_change_backlight_color(uint8_t rgb[3]);