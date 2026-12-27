# Cyberdeck bag

For the **Freenove FNK0114N** (classic ESP32, 3.5-inch ST7796, 320 × 480). Check the model on the box before flashing. This is not a generic ESP32-S3 or 2.8-inch CYD sketch.

## Upload with Arduino IDE

1. Open `Cyberdeck/Cyberdeck.ino`. Keep all five header files alongside it.
2. Install **esp32 by Espressif Systems** in Boards Manager, plus **LovyanGFX 1.2.7** and **NimBLE-Arduino 2.3.6** in Library Manager. No edits to TFT_eSPI needed.
3. Select **ESP32 Dev Module**, **4 MB**, **Partition Scheme → Huge APP (3MB No OTA/1MB SPIFFS)**. Connect with a USB data cable and select its serial port.
4. Upload. This replaces the current program; back up anything you need first. When finished, power from USB on the bag. If upside down, change `rotation` from `0` to `2` in `Bag.h` and upload again.

Alternatively, run `pio run` with PlatformIO, then `pio run -t upload` when ready. PlatformIO pins Arduino ESP32 2.0.17.

## First test — no keypad needed

Join the Wi-Fi shown on **Bag link**, staying connected even though the network has no internet. Open **http://192.168.4.1** in a normal browser. The password changes at restart. Tap BOOT after startup to show or hide it. Don't film the password. The screen closes automatically after a minute.

Send `HI` in Bag chat, tap **Wear last text**, then **Theme**. Expect scrolling letters and a color change. This is a local group chat, not SMS. Anyone on this Wi-Fi can see recent messages, send replies and change the display. Use it with trusted people only. Four messages are held in memory and lost on reset. Text is limited to 60 printable ASCII characters.

## Pair the keypad

1. Put a free Bluetooth slot on the keypad in pairing mode and bring it near the bag. Don't hold BOOT while powering on.
2. With the board running, hold BOOT for two seconds and release. Wait for the scan. Verify the name and address suffix, then tap BOOT to confirm. If the wrong device appears, hold BOOT again to rescan or wait a minute to cancel.
3. Watch for **BT ON**. Tap BOOT to leave setup. The board remembers the keypad address and retries after disconnects. Re-scan if the keypad's address changes.

Direct pairing needs a BLE HID keypad with standard keyboard reports, no pairing PIN, and an advertised keyboard appearance or HID service. The exact keypad protocol is unverified. If it won't pair or keys don't register, **pair it to the phone instead** and enable **Forward keys** on the page. Keep Num Lock on and tap outside text fields. Leave the page open and the phone awake.

## Controls

| Where | Keys | Action |
| --- | --- | --- |
| Any app | Left / Right | Switch between Chat, Music, Feed |
| Chat | 2–9 | Tap repeatedly for letters. Pause 0.65 s before reusing the same key. |
| Chat | 0 / 1 / Delete | Space / punctuation / erase |
| Chat | Enter | Send to the local chat and show the banner |
| Chat | Up | Wear the latest message |
| Banner | + / − | Chrome, bubblegum, holographic |
| Banner | Enter | Return to chat |
| Music | Up / Down / Enter | Previous / next / play or pause |
| Feed | Up / Down | Previous / next clip |

For **HI**, type `44`, pause, `444`, Enter. The chat works as a standalone sign without Wi-Fi clients. Serial Monitor at 115200 baud, no line ending, also accepts digits, `E` for Enter, `L R U D` for arrows, `<` for erase, `+` for theme and `c m f` for app selection.

## Music and clips

Use one phone as the media source. Other phones can join for chat. Keep the media tab in front. Files stay on the phone; the bag receives the track name, progress, playback state and small JPEG previews. No SD card or API key is needed.

- **Music:** choose one or more browser-playable local audio files. Audio plays through the phone or its connected output, not the ESP32. The bag displays the filename with original star art, not embedded album art. If playback is blocked, tap Play on the phone.
- **Feed:** select several short videos. Portrait clips look best. The phone crops them to 160 × 192 and streams muted previews scaled to 320 × 384. Expect a few frames per second, not smooth full-rate playback. If a clip is blank, try an H.264 MP4 and tap Play.
- This doesn't mirror Spotify, Apple Music, Instagram, or messaging apps. The feed uses your files, not an online recommendation service. Input is via keypad, browser or serial, not touch.

## Checks

Run `c++ -std=c++11 tests/input.cpp -o /tmp/bag-input && /tmp/bag-input` to check multi-tap timing, length limits, delete and HID key events. `node tests/remote.mjs` checks the phone page against a simulated bag. On hardware, check portrait orientation, Bluetooth reconnect, phone chat, playback controls and switching between clips while the keyboard is paired.

Display pins: HSPI CLK 14, MOSI 13, MISO 12, CS 15, DC 2, no separate reset; touch CS 33 stays high. See [Freenove's board profile](https://github.com/Freenove/Freenove_ESP32_Display/tree/main/Libraries/FNK0114N_3.5inch_ST7796).
