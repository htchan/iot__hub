#include <Arduino.h>
#include <esp_now_handling.h>
#include <stdlib.h>
#include <string.h>
#include "hub_common.h"

void esp_now_recv_callback(uint8_t *mac_addr, uint8_t *data, uint8_t len)
{
    // The ESP-NOW callback is only the driver boundary: identify the device
    // by MAC, decrypt the packet with that device's encryption key, convert
    // the decrypted event body into the standardized `esp now event
    // received` event and let the event dispatcher trigger the domain
    // handler.
    DeviceInfo *dev = find_device_by_mac(mac_addr);
    if (dev == nullptr || dev->encryption_key[0] == '\0') return;
    if (len < sizeof(encrypted_packet_t)) return;

    encrypted_packet_t packet;
    memcpy(&packet, data, sizeof(packet));
    esp_now_event_t event;
    if (!decrypt_event(packet, dev->encryption_key, event)) return;

    // Heap-allocate the received event so it stays alive until dispatch.
    EspNowEventReceived *received = (EspNowEventReceived *)malloc(sizeof(EspNowEventReceived));
    if (received == nullptr) {
        free_msg(&event);
        return;
    }
    memcpy(received->mac, mac_addr, MAC_ADDR_LEN);
    received->event = event;

    Event ev(hashString(ESP_NOW_EVENT_ESP_NOW), received);
    EventDispatcher::getInstance().publish(ev);
}

// EventDispatcher callback: react to esp now events received from devices
void onEspNowEvent(const Event &ev)
{
    EspNowEventReceived *received = (EspNowEventReceived *)ev.payload;
    if (received == nullptr) return;

    esp_now_event_t *msg = &received->event;
    DeviceInfo *dev = find_device_by_mac(received->mac);

    // Forward to host via serial. msg_to_string returns a static buffer,
    // so it is consumed before any further msg_to_string call.
    send_to_host(msg_to_string(msg));

    // A wake cmd is an esp now msg that contains the wake msg; reply
    // with the cmd stored from serial.
    if (dev != nullptr && is_wake_event(msg, dev->wake_msg)) {
        publish_cmd_msg(dev);
    }

    // The received event body is no longer needed.
    free_msg(msg);
    memset(msg, 0, sizeof(*msg));
    free(received);
}

void publish_cmd_msg(DeviceInfo *device)
{
    // The stored cmd (from a serial command line) is sent to the device.
    if (device->message.count == 0) return;
    if (device->encryption_key[0] == '\0') return;

    // Register peer for ESP-NOW communication (must be done before sending)
    add_esp_now_peer(device->mac);
    // Send to device with the device specific encryption key
    send_esp_now_event((const char *)device->mac, device->message, device->encryption_key);
    // Remove peer after sending to avoid peer table overflow
    remove_esp_now_peer(device->mac);

    // The stored cmd has been consumed.
    free_msg(&device->message);
    memset(&device->message, 0, sizeof(device->message));
}

// Wake detection: substring search over the serialized event body for
// the wake msg. strstr already performs the substring search.
bool is_wake_event(const esp_now_event_t *msg, const char *wake_msg)
{
    if (msg == nullptr || wake_msg == nullptr || wake_msg[0] == '\0') return false;
    const char *msg_str = msg_to_string(msg);
    return strstr(msg_str, wake_msg) != nullptr;
}
