#include <Arduino.h>
#include <EEPROM.h>
#include <esp_now_handling.h>

// MAC address is 6 bytes
#define MAC_ADDR_LEN 6
// PMK for ESP-NOW encryption (must be 16 bytes)
#define ESP_NOW_PMK "iot_hub_pmk_2024"

// Device info structure
struct DeviceInfo {
    uint8_t mac[MAC_ADDR_LEN];
    esp_now_event_t message;
};

// Global state
DeviceInfo devices[100];  // Support up to 100 devices
int device_count = 0;

// Forward declarations
void handle_serial_data(const char *data);
DeviceInfo* find_device_by_mac(const uint8_t *mac);
DeviceInfo* find_or_create_device(const uint8_t *mac);
void send_to_host(const char *line);
void publish_cmd_msg(DeviceInfo *device);

// ESP-NOW callback (ESP8266 only)
void esp_now_recv_callback(uint8_t *mac_addr, uint8_t *data, uint8_t len)
{
    if (len >= sizeof(esp_now_event_t)) {
        const esp_now_event_t *event = (const esp_now_event_t *)data;
        
        // Forward to host via serial using msg_to_string (static buffer)
        send_to_host(msg_to_string(mac_addr, event));
        
        // Check if it's a device awake message
        if (strcmp(event->event, ESP_NOW_EVENT_AWAKE) == 0) {
            DeviceInfo *dev = find_device_by_mac(mac_addr);
            if (dev) {
                publish_cmd_msg(dev);
            }
        }
    }
}

void setup() {
    Serial.begin(115200);
    
    // Initialize ESP-NOW
    init_esp_now();
    
    // Register receive callback
    esp_now_register_recv_cb(esp_now_recv_callback);
    
    // Initialize EEPROM for persistence (1024 bytes)
    EEPROM.begin(1024);
    
    Serial.println("Hub ready");
}

void loop() {
    // Check for serial commands from host
    if (Serial.available() > 0) {
        String line = Serial.readStringUntil('\n');
        line.trim();
        handle_serial_data(line.c_str());
    }
}

// Handle received serial data from host
// Format: mac_str:event_str:key1:value1:...
void handle_serial_data(const char *data) {
    uint8_t mac[MAC_ADDR_LEN];
    esp_now_event_t msg;
    
    if (!string_to_msg(data, mac, &msg)) {
        return;
    }
    
    DeviceInfo *dev = find_or_create_device(mac);
    if (dev) {
        dev->message = msg;
    }
}

// Find device by MAC address
DeviceInfo* find_device_by_mac(const uint8_t *mac) {
    for (int i = 0; i < device_count; i++) {
        if (memcmp(devices[i].mac, mac, MAC_ADDR_LEN) == 0) {
            return &devices[i];
        }
    }
    return nullptr;
}

// Find or create device
DeviceInfo* find_or_create_device(const uint8_t *mac) {
    DeviceInfo *dev = find_device_by_mac(mac);
    if (dev) return dev;
    
    if (device_count < 100) {
        dev = &devices[device_count++];
        memcpy(dev->mac, mac, MAC_ADDR_LEN);
        memset(&dev->message, 0, sizeof(esp_now_event_t));
    }
    return dev;
}

// Publish cmd message to device via ESP-NOW
void publish_cmd_msg(DeviceInfo *device) {
    esp_now_event_t event;
    memset(&event, 0, sizeof(event));
    
    // Copy the stored message
    if (strlen(device->message.event) > 0) {
        event = device->message;
    } else {
        // If no message stored, use cmd event type
        strncpy(event.event, ESP_NOW_EVENT_CMD, sizeof(event.event) - 1);
    }
    
    // Register peer for ESP-NOW communication (must be done before sending)
    add_esp_now_peer(device->mac);
    
    // Send to device
    send_esp_now_event((const char *)device->mac, event);
    
    // Remove peer after sending to avoid peer table overflow
    remove_esp_now_peer(device->mac);
    
    // Clear message after sending
    memset(&device->message, 0, sizeof(esp_now_event_t));
}

// Send line to host via serial
void send_to_host(const char *line) {
    Serial.println(line);
}
