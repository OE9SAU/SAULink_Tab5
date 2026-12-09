#include "Ota.h"
#include "OtaRelease.h"
#include "Version.h"
#include <cJSON.h>
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
#include <ctime>
#include <algorithm>

namespace {
int hexValue(char input) {
    if (input >= '0' && input <= '9') return input - '0';
    if (input >= 'a' && input <= 'f') return input - 'a' + 10;
    if (input >= 'A' && input <= 'F') return input - 'A' + 10;
    return -1;
}

bool readHttps(const char* url, size_t limit, String& body) {
    esp_http_client_config_t options{};
    options.url = url;
    options.crt_bundle_attach = esp_crt_bundle_attach;
    options.timeout_ms = 5000;
    options.disable_auto_redirect = true;
    const auto client = esp_http_client_init(&options);
    if (!client) return false;
    esp_http_client_set_header(client, "User-Agent", "SAULink-Tab5");
    bool valid = false;
    if (esp_http_client_open(client, 0) == ESP_OK) {
        const auto length = esp_http_client_fetch_headers(client);
        if (esp_http_client_get_status_code(client) == 200 &&
            (esp_http_client_is_chunked_response(client) || (length > 0 && length <= limit))) {
            const uint32_t started = millis();
            char chunk[1024];
            while (millis() - started < 20000) {
                const int count = esp_http_client_read(client, chunk, sizeof(chunk));
                if (count < 0 || body.length() + count > limit) break;
                if (count && !body.concat(chunk, count)) break;
                if (esp_http_client_is_complete_data_received(client)) {
                    valid = !body.isEmpty();
                    break;
                }
                if (!count) break;
            }
        }
    }
    esp_http_client_cleanup(client);
    return valid;
}

constexpr std::string_view GithubRaw = "https://raw.githubusercontent.com/OE9SAU/SAULink_Tab5/";

bool githubAppPath(std::string_view url) {
    if (url.substr(0, GithubRaw.size()) != GithubRaw) return false;
    url.remove_prefix(GithubRaw.size());
    const auto slash = url.find('/');
    const auto revision = url.substr(0, slash);
    if (slash == std::string_view::npos || revision.empty() || revision == "." || revision == ".." ||
        revision.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.") != std::string_view::npos)
        return false;
    url.remove_prefix(slash + 1);
    constexpr std::string_view prefix = "release/SAULink-Tab5-";
    return url.size() > prefix.size() + 8 && url.substr(0, prefix.size()) == prefix &&
        url.substr(url.size() - 8) == "-app.bin" &&
        url.substr(prefix.size()).find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.") == std::string_view::npos;
}

}

bool validOtaRequest(const String& url, const String& hash) {
    if (!url.startsWith("https://") || url.length() <= 8) return false;
    if (hash.isEmpty()) return githubAppPath(url.c_str());
    if (hash.length() != 64) return false;
    for (unsigned i = 0; i < hash.length(); ++i)
        if (hexValue(hash[i]) < 0) return false;
    return true;
}

const char* installOta(const String& url, const String& hash, OtaProgress progress) {
    if (!validOtaRequest(url, hash)) return "HTTPS-URL oder SHA-256 ungueltig";
    if (std::time(nullptr) < 1700000000) return "Uhrzeit fehlt. WLAN / NTP pruefen.";
    if (hash.isEmpty()) {
        const auto separator = url.lastIndexOf('/');
        const String filename = url.substring(separator + 1);
        String sums;
        if (!readHttps((url.substring(0, separator + 1) + "SHA256SUMS.txt").c_str(), 8192, sums))
            return "GitHub-Pruefsummen fehlen.";
        const auto digest = ota::appChecksum({sums.c_str(), sums.length()}, filename.c_str());
        if (digest.size() != 64) return "Pruefsumme der App-BIN fehlt.";
        return installOta(url, String(digest.data(), digest.size()), progress);
    }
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
            progress(written * 99 / size);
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

const char* installGithubOta(OtaProgress progress) {
    if (std::time(nullptr) < 1700000000) return "Uhrzeit fehlt. WLAN / NTP pruefen.";
    String response;
    if (!readHttps("https://api.github.com/repos/OE9SAU/SAULink_Tab5/releases/latest", 32768, response))
        return "GitHub-Release nicht abrufbar.";
    auto* release = cJSON_ParseWithLength(response.c_str(), response.length());
    const auto* tagValue = cJSON_GetObjectItemCaseSensitive(release, "tag_name");
    const char* tagText = cJSON_GetStringValue(tagValue);
    const std::string_view tag = tagText ? tagText : "";
    std::array<unsigned, 3> current{}, offered{};
    const auto version = tag.substr(std::min(tag.size(), ota::TagPrefix.size()));
    const bool validTag = tag.substr(0, ota::TagPrefix.size()) == ota::TagPrefix &&
        ota::parseVersion(version, offered) && ota::parseVersion(FirmwareVersion, current);
    const String releaseTag = validTag ? String(tagText) : String();
    cJSON_Delete(release);
    response = String();
    if (!validTag) return "GitHub-Release hat ein ungueltiges Versionsformat.";
    if (offered <= current) return "SAULink ist bereits aktuell.";

    const String path = String("https://raw.githubusercontent.com/OE9SAU/SAULink_Tab5/") +
        releaseTag + "/release/";
    const String filename = "SAULink-Tab5-" + releaseTag.substring(ota::TagPrefix.size()) + "-app.bin";
    return installOta(path + filename, "", progress);
}

void confirmRunningImage() {
    esp_ota_img_states_t state;
    if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK &&
        state == ESP_OTA_IMG_PENDING_VERIFY) esp_ota_mark_app_valid_cancel_rollback();
}
