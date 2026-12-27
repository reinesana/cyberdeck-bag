#pragma once
#include <WiFi.h>
#include <esp_http_server.h>
#include "Remote.h"
#include "Input.h"

namespace linkup {
constexpr size_t maxFrame = 12288;
struct Message {
    bool fromBag;
    char text[bag::maxText + 1];
};
struct Music {
    bool playing;
    int progress;
    char title[bag::maxText + 1];
    uint32_t updated;
};
struct Status {
    char screen = 'c';
    int track = 0, toggle = 0, clip = 0;
    Message log[4] = {};
    Music song = {};
    void append(bool bag, const char *text) {
        memmove(log, log + 1, 3 * sizeof(Message));
        log[3].fromBag = bag;
        strlcpy(log[3].text, text, sizeof(log[3].text));
    }
};
Status published;
QueueHandle_t inbox, keys, songs;
SemaphoreHandle_t lock;
uint8_t *frame;
size_t bytes = 0;
char ssid[24], password[14];
bool online;

bool printable(const char *s, size_t len) {
    if (!len || len > bag::maxText)
        return false;
    for (size_t i = 0; i < len; i++)
        if (s[i] < 32 || s[i] > 126)
            return false;
    return true;
}
bool handle(char op, char *data, size_t n) {
    if (op == 'S')
        return n == 0;
    if (op == 'K' && n == 1 && data[0] && strchr("cmfw+-0123456789.<>ELRUD", data[0]))
        return xQueueSend(keys, data, 0) == pdTRUE;
    if (op == 'C' && printable(data, n)) {
        Message msg = {};
        strlcpy(msg.text, data, sizeof(msg.text));
        return xQueueSend(inbox, &msg, 0) == pdTRUE;
    }
    if (op == 'M' && n >= 5 && (data[0] == '0' || data[0] == '1') && data[1] == ' ') {
        char *end;
        long pct = strtol(data + 2, &end, 10);
        if (end == data + 2 || *end != ' ' || pct < 0 || pct > 100 || !printable(end + 1, data + n - end - 1))
            return false;
        Music song = {data[0] == '1', int(pct), {}, millis()};
        strlcpy(song.title, end + 1, sizeof(song.title));
        return xQueueOverwrite(songs, &song) == pdTRUE;
    }
    return false;
}
esp_err_t sync(httpd_req_t *req) {
    char header[4];
    if (httpd_req_get_hdr_value_str(req, "X-Cyberdeck", header, sizeof(header)) != ESP_OK ||
        strcmp(header, "1") || req->content_len < 1 || req->content_len > maxFrame + 1)
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid request");
    char op, small[80];
    if (httpd_req_recv(req, &op, 1) != 1)
        return ESP_FAIL;
    size_t n = req->content_len - 1;
    if ((op != 'V' && n >= sizeof(small)) || (op == 'V' && (!frame || n < 4)))
        return ESP_FAIL;
    // Only the HTTP task writes the buffer. Zero length keeps the renderer out until complete.
    if (op == 'V') {
        xSemaphoreTake(lock, portMAX_DELAY);
        bytes = 0;
        xSemaphoreGive(lock);
    }
    char *data = op == 'V' ? reinterpret_cast<char *>(frame) : small;
    for (size_t offset = 0; offset < n;) {
        int got = httpd_req_recv(req, data + offset, n - offset);
        if (got <= 0)
            return ESP_FAIL;
        offset += got;
    }
    if (op != 'V') {
        small[n] = 0;
        if (!handle(op, small, n))
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid input");
    }
    xSemaphoreTake(lock, portMAX_DELAY);
    if (op == 'V' && frame[0] == 0xff && frame[1] == 0xd8)
        bytes = n;
    Status state = published;
    xSemaphoreGive(lock);
    char response[400];
    int used = snprintf(response, sizeof(response), "%c %d %d %d", state.screen, state.track, state.toggle,
                        state.clip);
    for (auto &msg : state.log)
        if (msg.text[0])
            used += snprintf(response + used, sizeof(response) - used, "\n%s: %s",
                             msg.fromBag ? "Bag" : "Phone", msg.text);
    httpd_resp_set_type(req, "text/plain");
    return httpd_resp_send(req, response, used);
}
void begin() {
    inbox = xQueueCreate(5, sizeof(Message));
    keys = xQueueCreate(8, sizeof(char));
    songs = xQueueCreate(1, sizeof(Music));
    lock = xSemaphoreCreateMutex();
    if (!inbox || !keys || !songs || !lock)
        return;
    WiFi.mode(WIFI_AP);
    snprintf(ssid, sizeof(ssid), "Cyberdeck-%04X", unsigned(ESP.getEfuseMac() & 0xffff));
    snprintf(password, sizeof(password), "%08X%04X", unsigned(esp_random()), unsigned(esp_random() & 0xffff));
    if (!WiFi.softAP(ssid, password))
        return;
    frame = static_cast<uint8_t *>(malloc(maxFrame));
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.lru_purge_enable = true;
    cfg.stack_size = 5120;
    cfg.recv_wait_timeout = 3;
    httpd_handle_t server = nullptr;
    if (httpd_start(&server, &cfg) != ESP_OK)
        return;
    httpd_uri_t page = {};
    page.uri = "/";
    page.method = HTTP_GET;
    page.handler = [](httpd_req_t *req) {
        httpd_resp_set_type(req, "text/html; charset=utf-8");
        return httpd_resp_send(req, remotePage, sizeof(remotePage) - 1);
    };
    httpd_uri_t api = {};
    api.uri = "/sync";
    api.method = HTTP_POST;
    api.handler = sync;
    online = httpd_register_uri_handler(server, &page) == ESP_OK &&
             httpd_register_uri_handler(server, &api) == ESP_OK;
}
} // namespace linkup
