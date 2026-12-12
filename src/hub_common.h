#pragma once

#include <stdint.h>
#include "esp_now_handling.h"
#include "event_dispatcher.h"
#include "event.h"

// Standardized event type names (the helper does not define them).
#define ESP_NOW_EVENT_RECEIVED_ESP_NOW "received_esp_now"
#define ESP_NOW_EVENT_SERIAL "received_serial"

#define MAC_ADDR_LEN 6

struct DeviceInfo {
    uint8_t mac[MAC_ADDR_LEN];
    esp_now_event_t message; // cmd msg stored from a serial command line
    char wake_msg[16];
    char encryption_key[16];
};

// Payload of the standardized `received esp now event` event.
struct ReceivedEspNowEvent {
    uint8_t mac[MAC_ADDR_LEN];
    esp_now_event_t event;
};

extern DeviceInfo devices[100];
extern int device_count;

void onEspNowEvent(const Event &ev);
void handle_serial_data(const char *data);
DeviceInfo *find_device_by_mac(const uint8_t *mac);
DeviceInfo *find_or_create_device(const uint8_t *mac);
void publish_cmd_msg(DeviceInfo *device);
void esp_now_recv_callback(uint8_t *mac_addr, uint8_t *data, uint8_t len);
void send_to_host(const ReceivedEspNowEvent *received);
bool is_wake_event(const esp_now_event_t *msg, const char *wake_msg);
