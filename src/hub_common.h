#pragma once

#include <stdint.h>
#include "esp_now_handling.h"
#include "event_dispatcher.h"
#include "event.h"

// Standardized event type names. The helper does not define them; the hub
// defines the ones it subscribes to.
#define ESP_NOW_EVENT_ESP_NOW "espnow"

#define MAC_ADDR_LEN 6

struct DeviceInfo {
    uint8_t mac[MAC_ADDR_LEN];
    esp_now_event_t message; // cmd msg stored from a serial command line
    char wake_msg[16];
    char encryption_key[16];
};

// An ESP-NOW message received from a device: source MAC + decrypted event
// body. This is the payload of the standardized `esp now event received`
// event (ESP_NOW_EVENT_ESP_NOW) dispatched through the event dispatcher.
struct EspNowEventReceived {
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
void send_to_host(const char *line);
void esp_now_recv_callback(uint8_t *mac_addr, uint8_t *data, uint8_t len);
bool is_wake_event(const esp_now_event_t *msg, const char *wake_msg);

