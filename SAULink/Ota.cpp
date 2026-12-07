#include "Ota.h"
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
#include <ctime>

namespace {
int hexValue(char input) {
    if (input >= '0' && input <= '9') return input - '0';
    if (input >= 'a' && input <= 'f') return input - 'a' + 10;
    if (input >= 'A' && input <= 'F') return input - 'A' + 10;
    return -1;
}
}

bool validOtaRequest(const String& url, const String& hash) {
    if (!url.startsWith("https://") || url.length() <= 8 || hash.length() != 64) return false;
    for (unsigned i = 0; i < hash.length(); ++i)
        if (hexValue(hash[i]) < 0) return false;
    return true;
}

const char* installOta(const String& url, const String& hash) {
    if (!validOtaRequest(url, hash)) return "HTTPS-URL oder SHA-256 ungueltig";
    if (std::time(nullptr) < 1700000000) return "Uhrzeit fehlt. WLAN / NTP pruefen.";
    const auto* partition = esp_ota_get_next_update_partition(nullptr);
    if (!partition) return "Keine OTA-Partition";
    esp_http_client_config_t options{};
    options.url = url.c_str();
    options.crt_bundle_attach = esp_crt_bundle_attach;
    options.timeout_ms = 5000;
    options.disable_auto_redirect = true;
    const auto client = esp_http_client_init(&options);
    if (!client) return "HTTP-Initialisierung fehlgeschlagen";
    const char* error = "HTTPS-Download fehlgeschlagen";
    esp_ota_handle_t handle = 0;
    bool otaOpen = false;
    mbedtls_sha256_context sha;
    mbedtls_sha256_init(&sha);
    do {
        if (esp_http_client_open(client, 0) != ESP_OK) break;
        const auto size = esp_http_client_fetch_headers(client);
        if (esp_http_client_get_status_code(client) != 200 || size <= 0 || size > partition->size) {
            error = "HTTP 200 / passende Content-Length erforderlich";
            break;
        }
        if (esp_ota_begin(partition, size, &handle) != ESP_OK) {
            error = "OTA-Schreibbeginn fehlgeschlagen";
            break;
        }
        otaOpen = true;
        if (mbedtls_sha256_starts(&sha, 0) != 0) break;
        char buffer[4096];
        int64_t written = 0;
        const uint32_t start = millis();
        while (written < size && millis() - start < 180000) {
            const auto count = esp_http_client_read(client, buffer, sizeof(buffer));
            if (count <= 0 || written + count > size) break;
            if (mbedtls_sha256_update(&sha, reinterpret_cast<const uint8_t*>(buffer), count) != 0 ||
                esp_ota_write(handle, buffer, count) != ESP_OK) break;
            written += count;
        }
        if (written != size || !esp_http_client_is_complete_data_received(client)) break;
        uint8_t digest[32];
        if (mbedtls_sha256_finish(&sha, digest) != 0) break;
        bool matches = true;
        for (unsigned i = 0; i < sizeof(digest); ++i)
            matches &= digest[i] == ((hexValue(hash[2 * i]) << 4) | hexValue(hash[2 * i + 1]));
        if (!matches) { error = "SHA-256 stimmt nicht ueberein"; break; }
        otaOpen = false;
        if (esp_ota_end(handle) != ESP_OK || esp_ota_set_boot_partition(partition) != ESP_OK) {
            error = "OTA-Image ungueltig";
            break;
        }
        error = nullptr;
    } while (false);
    if (otaOpen) esp_ota_abort(handle);
    mbedtls_sha256_free(&sha);
    esp_http_client_cleanup(client);
    return error;
}

void confirmRunningImage() {
    esp_ota_img_states_t state;
    if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK &&
        state == ESP_OTA_IMG_PENDING_VERIFY) esp_ota_mark_app_valid_cancel_rollback();
}
