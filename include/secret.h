#ifndef SECRET_H
#define SECRET_H

// PMK for ESP-NOW encryption (must be 16 bytes)
#define ESP_NOW_PMK (uint8_t *)"iot_hub_pmk_2024"

// Hub MAC address for ESP-NOW communication (6 bytes)
#define CUSTOM_MAC_ADDR (uint8_t[]){0x24, 0x0A, 0xC4, 0x00, 0x01, 0x02}

#endif
