#include <Arduino.h>
#include <string.h>
#include <esp_now_handling.h>
#include "hub_common.h"

DeviceInfo devices[100]; // Support up to 100 devices
int device_count = 0;

DeviceInfo *find_device_by_mac(const uint8_t *mac)
{
    for (int i = 0; i < device_count; i++)
    {
        if (memcmp(devices[i].mac, mac, MAC_ADDR_LEN) == 0)
        {
            return &devices[i];
        }
    }
    return nullptr;
}

DeviceInfo *find_or_create_device(const uint8_t *mac)
{
    DeviceInfo *dev = find_device_by_mac(mac);
    if (dev)
        return dev;

    if (device_count < 100)
    {
        dev = &devices[device_count++];
        memcpy(dev->mac, mac, MAC_ADDR_LEN);
        memset(&dev->message, 0, sizeof(esp_now_event_t));
        memset(dev->wake_msg, 0, sizeof(dev->wake_msg));
        memset(dev->encryption_key, 0, sizeof(dev->encryption_key));
    }
    return dev;
}
