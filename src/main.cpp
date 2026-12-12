#include <Arduino.h>
#include "hub_common.h"

void setup()
{
    Serial.begin(115200);

    // Initialize ESP-NOW
    init_esp_now();

    // Register the receive callback
    esp_now_register_recv_cb(esp_now_recv_callback);

    // Subscribe to device events via the helper event dispatcher
    EventDispatcher::getInstance().subscribe(hashString(ESP_NOW_EVENT_RECEIVED_ESP_NOW), onEspNowEvent);
    EventDispatcher::getInstance().subscribe(hashString(ESP_NOW_EVENT_SERIAL), onEspNowEvent);

    Serial.println("Hub ready");
}

void loop()
{
    // Drain the event dispatcher queue
    EventDispatcher::getInstance().dispatch();

    // Check for serial commands from host
    if (Serial.available() > 0)
    {
        String line = Serial.readStringUntil('\n');
        line.trim();
        handle_serial_data(line.c_str());
    }
}
