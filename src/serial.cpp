#include <Arduino.h>
#include <esp_now_handling.h>
#include <string.h>
#include "hub_common.h"

static int hex_val(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// Parse a MAC string like "AA_BB_CC_DD_EE_00" (dash-separated also accepted).
static bool parse_mac(const char *text, uint8_t *mac)
{
    int idx = 0;
    int i = 0;
    while (idx < MAC_ADDR_LEN) {
        if (text[i] == '\0') return false;
        if (text[i] == '_' || text[i] == '-') { i++; continue; }
        int hi = hex_val(text[i]);
        int lo = hex_val(text[i + 1]);
        if (hi < 0 || lo < 0) return false;
        mac[idx++] = (uint8_t)((hi << 4) | lo);
        i += 2;
    }
    return text[i] == '\0';
}

void handle_serial_data(const char *data)
{
    // Serial line: [<mac>]<payload>
    const char *open = strchr(data, '[');
    if (open == nullptr) return;
    const char *close = strchr(data, ']');
    if (close == nullptr) return;

    // Extract the mac text between '[' and ']'.
    char mac_text[32];
    size_t n = (size_t)(close - (open + 1));
    if (n == 0 || n >= sizeof(mac_text)) return;
    memcpy(mac_text, open + 1, n);
    mac_text[n] = '\0';

    uint8_t mac[MAC_ADDR_LEN];
    if (!parse_mac(mac_text, mac)) return;

    const char *payload = close + 1;

    // Setup line: [<mac>]setup/<encryption_key>/<wake_msg>
    if (strncmp(payload, "setup/", 7) == 0) {
        const char *p = payload + 7; // "<encryption_key>/<wake_msg>"
        const char *sep = strchr(p, '/');
        if (sep == nullptr) return;

        DeviceInfo *dev = find_or_create_device(mac);
        if (dev == nullptr) return;

        // encKey a [p, sep), wakeMsg a (sep, end]
        size_t enc_len = (size_t)(sep - p);
        if (enc_len == 0 || enc_len >= sizeof(dev->encryption_key)) return;
        memcpy(dev->encryption_key, p, enc_len);
        dev->encryption_key[enc_len] = '\0';

        const char *wake = sep + 1;
        size_t wake_len = strlen(wake);
        if (wake_len >= sizeof(dev->wake_msg)) return;
        memcpy(dev->wake_msg, wake, wake_len);
        dev->wake_msg[wake_len] = '\0';

        // A (re)setup redefines key/wake for the device; drop any stored cmd.
        memset(&dev->message, 0, sizeof(dev->message));
        return;
    }

    // Command line: [<mac>]"<key>:<value>",... -> store in memory for later
    // wake delivery. The cmd msg originated from the host via serial, so
    // it is stored directly and no event is published for it.
    if (payload[0] == '"') {
        DeviceInfo *dev = find_or_create_device(mac);
        if (dev == nullptr) return;
        esp_now_event_t msg;
        if (!string_to_msg(payload, &msg)) return;
        free_msg(&dev->message); // drop previously stored cmd
        dev->message = msg;
    }
}

void send_to_host(const char *line)
{
    Serial.println(line);
}
