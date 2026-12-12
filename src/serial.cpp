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

// Parse a serial line of the form "[<mac>]<payload>". On success, stores
// the parsed MAC in `mac` and sets `*payload` to the text after ']'.
static bool parse_mac(const char *data, uint8_t *mac, const char **payload)
{
    const char *open = strchr(data, '[');
    if (open == nullptr) return false;
    const char *close = strchr(data, ']');
    if (close == nullptr) return false;

    // Extract the mac text between '[' and ']'.
    char mac_text[32];
    size_t n = (size_t)(close - (open + 1));
    if (n == 0 || n >= sizeof(mac_text)) return false;
    memcpy(mac_text, open + 1, n);
    mac_text[n] = '\0';

    int idx = 0;
    int i = 0;
    while (idx < MAC_ADDR_LEN) {
        if (mac_text[i] == '\0') return false;
        if (mac_text[i] == '_' || mac_text[i] == '-') { i++; continue; }
        int hi = hex_val(mac_text[i]);
        int lo = hex_val(mac_text[i + 1]);
        if (hi < 0 || lo < 0) return false;
        mac[idx++] = (uint8_t)((hi << 4) | lo);
        i += 2;
    }
    if (mac_text[i] != '\0') return false;

    *payload = close + 1;
    return true;
}

static void handle_setup_serial_msg(const uint8_t *mac, const char *payload)
{
    // payload starts with "setup/"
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
}

static void handle_cmd_serial_msg(const uint8_t *mac, const char *payload)
{
    // payload starts with '"'
    esp_now_event_t msg;
    if (!string_to_msg(payload, &msg)) return;
    DeviceInfo *dev = find_or_create_device(mac);
    if (dev == nullptr) return;
    free_msg(&dev->message); // drop previously stored cmd
    dev->message = msg;
}

void handle_serial_data(const char *data)
{
    uint8_t mac[MAC_ADDR_LEN];
    const char *payload = nullptr;
    if (!parse_mac(data, mac, &payload)) return;

    if (strncmp(payload, "setup/", 7) == 0) {
        handle_setup_serial_msg(mac, payload);
    } else if (payload[0] == '"') {
        handle_cmd_serial_msg(mac, payload);
    }
}
