#pragma once
#include <LovyanGFX.hpp>
#include "Keypad.h"
#include "Link.h"

namespace bag {
// Freenove FNK0114N. No global Arduino library setup files need editing.
class Display : public lgfx::LGFX_Device {
    lgfx::Bus_SPI spi;
    lgfx::Panel_ST7796 panel;

  public:
    Display() {
        auto b = spi.config();
        b.spi_host = SPI2_HOST;
        b.freq_write = 40000000;
        b.pin_sclk = 14;
        b.pin_mosi = 13;
        b.pin_miso = 12;
        b.pin_dc = 2;
        spi.config(b);
        panel.setBus(&spi);
        auto p = panel.config();
        p.pin_cs = 15;
        p.pin_rst = -1;
        panel.config(p);
        setPanel(&panel);
    }
};

Display lcd;
lgfx::LGFX_Sprite mask(&lcd);
constexpr uint16_t bg = 0x1065, white = 0xffff, pink = 0xfdbb, mint = 0x87bd, dim = 0xbe1e, panel = 0x2110;
const char *themeNames[] = {"CHROME", "BUBBLEGUM", "HOLO"};
const uint16_t accents[] = {0x9e9f, pink, mint};
int theme = 0;
linkup::Status state;
Editor editor;
bool dirty = true, frameSeen = false, maskOK = false;
uint32_t lastFrame = 0, lastDraw = 0, marqueeAt = 0;
uint32_t setupAt = 0;
char banner[maxText + 1] = {};
String hint;
constexpr uint8_t bootPin = 0;
constexpr uint8_t rotation = 0; // Set to 2 if the USB port faces the other end.

void label(String str, int x, int y, uint16_t color = white, int size = 1, int maxWidth = 300) {
    if (size == 3)
        lcd.setFont(&fonts::FreeSansBold18pt7b);
    else if (size == 2)
        lcd.setFont(&fonts::FreeSansBold12pt7b);
    else if (size == 1)
        lcd.setFont(&fonts::FreeSansBold9pt7b);
    else
        lcd.setFont(&fonts::Font2);
    lcd.setTextDatum(textdatum_t::middle_center);
    lcd.setTextColor(color);
    if (lcd.textWidth(str) > maxWidth) {
        while (str.length() && lcd.textWidth(str + "...") > maxWidth)
            str.remove(str.length() - 1);
        str += "...";
    }
    lcd.drawString(str, x, y);
}
void star(int x, int y, int r, uint16_t color) {
    int a = r / 5 + 1;
    for (int d : {-1, 1}) {
        lcd.fillTriangle(x - a, y, x + a, y, x, y + d * r, color);
        lcd.fillTriangle(x, y - a, x, y + a, x + d * r, y, color);
    }
}
void header(const char *title) {
    lcd.fillScreen(bg);
    label(title, 95, 22, pink, 1, 185);
    label(keypad::ready ? "BT ON" : "BT OFF", 266, 22, keypad::ready ? mint : dim, 0);
    lcd.drawFastHLine(16, 45, 288, 0x51d5);
}
void footer(const char *caption) {
    lcd.fillRect(0, 435, 320, 45, panel);
    label(caption, 160, 457, white, 0);
}
void settings() {
    header("CYBERDECK");
    star(54, 93, 24, mint);
    star(270, 75, 12, pink);
    label("Bag link", 160, 90, white, 3);
    if (linkup::online) {
        label("JOIN WI-FI", 160, 149, mint, 0);
        label(linkup::ssid, 160, 180, white, 2);
        label(linkup::password, 160, 217, pink, 2);
        label("Open http://192.168.4.1", 160, 261, white);
    } else
        label("Wi-Fi failed. Restart bag.", 160, 202, pink);
    lcd.fillRoundRect(10, 297, 300, 119, 14, panel);
    label(hint.length() ? hint : "Hold BOOT to find keypad", 160, 330, pink);
    label(keypad::candidate.length() ? "Tap BOOT to pair" : "Tap BOOT to continue", 160, 375, white);
    footer("ESC: setup    /    Hold BOOT: scan");
}
void chat() {
    header("BAG CHAT");
    for (int i = 0; i < 3; i++) {
        auto &m = state.log[i + 1];
        if (!m.text[0])
            continue;
        int x = m.fromBag ? 43 : 10, y = 55 + i * 70;
        lcd.fillRoundRect(x, y, 267, 64, 12, m.fromBag ? pink : panel);
        lcd.setFont(&fonts::Font2);
        lcd.setTextColor(m.fromBag ? bg : white);
        lcd.setTextDatum(textdatum_t::top_left);
        String tail = m.text;
        for (int row = 0; row < 3 && tail.length(); row++) {
            int n = tail.length();
            while (n > 0 && lcd.textWidth(tail.substring(0, n)) > 244)
                --n;
            lcd.drawString(tail.substring(0, n), x + 10, y + 6 + row * 17);
            tail.remove(0, n);
        }
    }
    if (!state.log[3].text[0]) {
        star(160, 116, 38, pink);
        label("Say something", 160, 184, white, 2);
        label("2 ABC   3 DEF   4 GHI   5 JKL", 160, 222, dim, 0);
        label("6 MNO   7 PQRS   8 TUV   9 WXYZ", 160, 244, dim, 0);
    }
    lcd.drawRoundRect(10, 279, 300, 82, 12, accents[theme]);
    String tail = editor.text;
    lcd.setFont(&fonts::FreeSansBold12pt7b);
    while (lcd.textWidth(tail) > 250)
        tail.remove(0, 1);
    label(tail.length() ? tail + "_" : "Type here", 160, 306, white, 2, 288);
    label(String(strlen(editor.text)) + "/60    " + themeNames[theme], 160, 341, accents[theme], 0);
    label("ENTER: send + wear   /   +: theme", 160, 387, pink, 0);
    label("0: space    DEL: erase    UP: wear", 160, 412, dim, 0);
    footer("LEFT / RIGHT: apps     ESC: setup");
}
bool musicLive() {
    return state.song.title[0] && millis() - state.song.updated < 5000;
}
void progress() {
    auto &song = state.song;
    lcd.fillRect(0, 330, 320, 96, bg);
    lcd.fillRoundRect(26, 340, 268, 5, 2, panel);
    if (song.progress)
        lcd.fillRoundRect(26, 340, 268 * song.progress / 100, 5, 2, mint);
    if (song.playing) {
        lcd.fillRect(148, 372, 8, 30, pink);
        lcd.fillRect(164, 372, 8, 30, pink);
    } else
        lcd.fillTriangle(149, 371, 149, 403, 176, 387, pink);
    for (int d : {-1, 1}) {
        int x = 160 + d * 78;
        lcd.fillTriangle(x, 376, x, 398, x + d * 16, 387, white);
        lcd.fillRect(x + d * 17, 376, 3, 22, white);
    }
}
void music() {
    header("NOW PLAYING");
    for (int i = 0; i < 212; i++)
        lcd.drawFastHLine(54, 62 + i, 212, lcd.color565(73 + i * 4 / 5, 56 + i / 2, 251));
    for (int i = 0; i < 6; i++)
        lcd.drawCircle(160, 168, 70 + i * 5, 0xc63f);
    star(160, 168, 90, 0x5a7f);
    star(160, 168, 74, white);
    star(226, 106, 17, mint);
    star(97, 218, 22, pink);
    if (musicLive()) {
        label(state.song.title, 160, 305, white, 2);
        progress();
    } else {
        label("Choose a song", 160, 322, white, 2);
        label("on the phone page", 160, 362, dim);
    }
    footer("UP / DOWN: track    ENTER: play/pause");
}
void feed() {
    header("CLIP FEED");
    frameSeen = false;
    label("Select videos", 160, 195, white, 2);
    label(linkup::frame ? "on the phone page" : "Frame buffer unavailable", 160, 236, pink);
    footer("UP / DOWN: clips    LEFT / RIGHT: apps");
}
uint16_t shine(int y) {
    int light = abs(48 - y);
    if (theme == 0)
        return y < 48 ? lcd.color565(255 - light * 3, 255 - light * 2, 255)
                      : lcd.color565(90 + light * 3, 100 + light * 3, 165 + light);
    if (theme == 1)
        return lcd.color565(255, 218 - light * 3, 245 - light);
    return lcd.color565(125 + light * 2, 245 - light * 2, 255 - light / 2);
}
void marquee() {
    if (!maskOK) {
        label(banner, 160, 220, pink, 2);
        return;
    }
    int width = mask.textWidth(banner);
    int x = 320 - int((millis() - marqueeAt) / 9 % (width + 365));
    mask.fillScreen(0);
    mask.drawString(banner, x, 48);
    const auto *bits = static_cast<const uint8_t *>(mask.getBuffer());
    auto lit = [bits](int col, int y) { return bits[y * 40 + col / 8] & (0x80 >> (col % 8)); };
    uint16_t row[320];
    lcd.startWrite();
    for (int y = 0; y < 100; y++) {
        uint16_t shade = shine(y);
        for (int col = 0; col < 320; col++) {
            bool shadow = y >= 5 && col >= 4 && lit(col - 4, y - 5);
            row[col] = lit(col, y) ? shade : (shadow ? 0xa157 : bg);
        }
        lcd.pushImage(0, 178 + y, 320, 1, row);
    }
    lcd.endWrite();
}
void screen(char mode) {
    if (mode == 's')
        setupAt = millis();
    editor.digit = -1;
    state.screen = mode;
    dirty = true;
}
void wear(const char *text) {
    if (!*text)
        return;
    strlcpy(banner, text, sizeof(banner));
    marqueeAt = millis();
    screen('w');
}
void key(char k) {
    if (k == 'X') {
        hint = "";
        keypad::candidate = "";
        screen('s');
        return;
    }
    if (keypad::candidate.length())
        return;
    if (k == 'c' || k == 'f' || k == 'm') {
        screen(k);
        return;
    }
    if (k == 'w') {
        wear(state.log[3].text);
        return;
    }
    if (k == '+' || k == '-') {
        theme = (theme + (k == '+' ? 1 : 2)) % 3;
        dirty = true;
        return;
    }
    char mode = state.screen;
    if (mode == 's') {
        screen('c');
        return;
    }
    if (k == 'L' || k == 'R') {
        const char *apps = "cmf";
        int pos = mode == 'w' ? 0 : int(strchr(apps, mode) - apps);
        screen(apps[(pos + (k == 'R' ? 1 : 2)) % 3]);
    } else if (mode == 'c') {
        if (k == 'E' && editor.text[0]) {
            state.append(true, editor.text);
            wear(editor.text);
            editor.clear();
        } else if (k == 'U')
            wear(state.log[3].text);
        else {
            editor.key(k, millis());
            dirty = true;
        }
    } else if (mode == 'w') {
        screen('c');
        if (k >= '0' && k <= '9')
            editor.key(k, millis());
    } else if (mode == 'm') {
        if (k == 'U' || k == 'D')
            state.track += k == 'D' ? 1 : -1;
        if (k == 'E')
            state.toggle++;
    } else if (mode == 'f' && (k == 'D' || k == 'U'))
        state.clip += k == 'D' ? 1 : -1;
}
void button() {
    static bool pressed = false;
    static uint32_t start;
    if (digitalRead(bootPin) == LOW) {
        if (!pressed)
            start = millis();
        pressed = true;
        return;
    }
    if (!pressed)
        return;
    pressed = false;
    auto held = millis() - start;
    if (held < 35)
        return;
    if (held >= 1200) {
        screen('s');
        hint = "Scanning for 5 seconds";
        settings();
        hint = keypad::search() ? keypad::candidate : "No BLE keypad found";
    } else if (keypad::candidate.length()) {
        hint = "Pairing...";
        settings();
        hint = keypad::confirm() ? "Keypad connected" : "Pairing failed";
        setupAt = millis();
    } else {
        hint = "";
        screen(state.screen == 's' ? 'c' : 's');
    }
    dirty = true;
}
void network() {
    using namespace linkup;
    if (!online)
        return;
    char k;
    while (xQueueReceive(keys, &k, 0))
        key(k);
    Message msg;
    while (xQueueReceive(inbox, &msg, 0)) {
        state.append(false, msg.text);
        if (state.screen == 's' && !keypad::candidate.length())
            screen('c');
        if (state.screen == 'c')
            dirty = true;
    }
    Music update;
    if (xQueueReceive(songs, &update, 0)) {
        bool redraw = !musicLive() || strcmp(state.song.title, update.title);
        state.song = update;
        if (state.screen == 'm') {
            if (redraw)
                dirty = true;
            else if (!dirty)
                progress();
        }
    }
    if (state.song.title[0] && !musicLive()) {
        state.song.title[0] = 0;
        if (state.screen == 'm')
            dirty = true;
    }
    xSemaphoreTake(lock, portMAX_DELAY);
    published = state;
    if (state.screen == 'f' && !dirty && bytes) {
        if (lcd.drawJpg(frame, bytes, 0, 48, 320, 384, 0, 0, 2.0f, 2.0f)) {
            lastFrame = millis();
            frameSeen = true;
        }
        bytes = 0;
    }
    xSemaphoreGive(lock);
    if (state.screen == 'f' && frameSeen && millis() - lastFrame > 3500)
        dirty = true;
}
void draw() {
    if (dirty) {
        dirty = false;
        switch (state.screen) {
        case 's':
            settings();
            break;
        case 'c':
            chat();
            break;
        case 'm':
            music();
            break;
        case 'f':
            feed();
            break;
        case 'w':
            header("CYBERDECK");
            label(themeNames[theme], 160, 108, accents[theme], 2);
            star(51, 138, 19, pink);
            star(250, 317, 27, mint);
            star(215, 346, 10, pink);
            footer("+ / -: theme     ENTER: chat");
            break;
        }
    }
    if (state.screen == 'w' && millis() - lastDraw >= 50) {
        lastDraw = millis();
        marquee();
    }
}
void begin() {
    pinMode(bootPin, INPUT_PULLUP);
    pinMode(33, OUTPUT);
    digitalWrite(33, HIGH); // Keep the shared touch controller deselected.
    lcd.init();
    lcd.setRotation(rotation);
    header("STARTING...");
    keypad::begin();
    linkup::begin();
    mask.setColorDepth(1);
    maskOK = mask.createSprite(320, 100) != nullptr;
    mask.setFont(&fonts::FreeSansBold24pt7b);
    mask.setTextDatum(textdatum_t::middle_left);
    mask.setTextSize(1.8f);
    mask.setTextColor(1);
    screen('s');
    Serial.printf("Ready. Free heap: %u\n", ESP.getFreeHeap());
}
void tick() {
    button();
    if (state.screen == 's' && millis() - setupAt > 60000) {
        keypad::candidate = "";
        screen('c');
    }
    if (keypad::ready && !keypad::client->isConnected()) {
        keypad::ready = false;
        dirty = true;
    }
    if (keypad::known && !keypad::ready && int32_t(millis() - keypad::retryAt) >= 0) {
        keypad::connectPad();
        keypad::retryAt = millis() + 30000;
        dirty = true;
    }
    char k;
    while (xQueueReceive(keypad::presses, &k, 0))
        key(k);
    while (Serial.available())
        key(Serial.read());
    network();
    draw();
}
} // namespace bag
