#ifndef ESP32_DISPLAY_H
#define ESP32_DISPLAY_H

void display_init(void);
void display_on_band(const unsigned char *indices, unsigned int first_line, unsigned int lines);

#endif
