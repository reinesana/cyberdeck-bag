#pragma once
#include <stdint.h>
#include <string.h>

namespace bag {
constexpr int maxText = 60;
constexpr uint32_t tapMs = 650;
constexpr const char *groups[] = {" 0",   ".,!?1", "ABC2",  "DEF3", "GHI4",
                                  "JKL5", "MNO6",  "PQRS7", "TUV8", "WXYZ9"};

struct Editor {
    char text[maxText + 1] = {};
    int digit = -1;
    unsigned cycle = 0;
    uint32_t last = 0;

    bool pending(uint32_t now) const { return digit >= 0 && now - last < tapMs; }
    void clear() {
        digit = -1;
        text[0] = 0;
    }
    void key(char ch, uint32_t now) {
        size_t n = strlen(text);
        if (ch >= '0' && ch <= '9') {
            int next = ch - '0';
            if (pending(now) && next == digit) {
                --n;
                cycle = (cycle + 1) % strlen(groups[next]);
            } else {
                if (n == maxText)
                    return;
                cycle = 0;
            }
            digit = next;
            last = now;
            text[n] = groups[next][cycle];
            text[n + 1] = 0;
        } else {
            digit = -1;
            if (ch == '<' && n)
                text[n - 1] = 0;
            if (ch == '.' && n < maxText) {
                text[n] = '.';
                text[n + 1] = 0;
            }
        }
    }
};

inline char usage(uint8_t code) {
    if (code >= 0x59 && code <= 0x61)
        return '1' + code - 0x59;
    if (code >= 0x1e && code <= 0x26)
        return '1' + code - 0x1e;
    switch (code) {
    case 0x27:
    case 0x62:
        return '0';
    case 0x28:
    case 0x58:
        return 'E';
    case 0x2a:
    case 0x4c:
        return '<';
    case 0x2b:
    case 0x4a:
        return 'R';
    case 0x29:
        return 'X';
    case 0x4e:
    case 0x51:
        return 'D';
    case 0x4b:
    case 0x52:
        return 'U';
    case 0x50:
        return 'L';
    case 0x4f:
        return 'R';
    case 0x57:
    case 0x55:
        return '+';
    case 0x56:
        return '-';
    case 0x63:
        return '.';
    default:
        return 0;
    }
}

struct HidKeys {
    uint8_t held[6] = {};
    template <typename Send> void receive(const uint8_t *data, size_t len, Send send) {
        if (len < 6 || len > 9)
            return;
        const auto *keys = data + len - 6;
        for (int i = 0; i < 6; i++) {
            char ch = usage(keys[i]);
            if (ch && !memchr(held, keys[i], 6))
                send(ch);
        }
        memcpy(held, keys, 6);
    }
};
} // namespace bag
