# Sunny the Light Reader by YP Yuanpu Wang 

<img src="docs/sunny.jpg" width="30%" alt="Sunny the Light Reader">

Firmware for Sunny, a multi-light-sensor module built around the Seeed XIAO ESP32-C3. Sunny measures the colour spectrum, infrared and UV, shows the readings on a tiny screen and on a web dashboard, and can record them to a microSD card.

This repository holds firmware 2.0 for the V2 hardware (the "egg board").

## Hardware

| Part | Role |
|---|---|
| Seeed XIAO ESP32-C3 | microcontroller, WiFi |
| AS7341 | 10-channel colour spectrum |
| TSL2591 | brightness and infrared |
| VEML6075 | UVA / UVB / UV index |
| 0.49" 64x32 SSD1306 OLED | screen |
| microSD reader | recordings (FAT32, 32 GB or smaller) |
| LiPo battery | power |
| 2 buttons | left = record, right = next screen |

Schematics and board files go in [`hardware/`](hardware/).

### Pin map (XIAO ESP32-C3)

| Pin | GPIO | Use |
|---|---|---|
| D0 | 2 | power switch for sensors, screen and SD (LOW = on) |
| D1 | 3 | battery voltage (through a 100k/100k divider) |
| D2 | 4 | SD SCK |
| D3 | 5 | SD MISO |
| D4 | 6 | I2C SDA |
| D5 | 7 | I2C SCL |
| D7 | 20 | SD CS |
| D8 | 8 | right button (A) |
| D9 | 9 | left button (B, also BOOT) |
| D10 | 10 | SD MOSI |

## Repository layout

```
firmware/sunny_qr/    the Arduino sketch (open sunny_qr.ino)
hardware/             schematic, PCB files, parts list
docs/                 photos and wiring diagrams
```

All files in `firmware/sunny_qr/` must stay together in a folder named `sunny_qr`, because the Arduino IDE requires the folder name to match the `.ino` file.

## Uploading the firmware

1. Install the [Arduino IDE](https://www.arduino.cc/en/software) and add the ESP32 boards package.
2. Install these libraries from the Library Manager:
   - U8g2
   - Adafruit AS7341
   - Adafruit TSL2591
   - Adafruit VEML6075
3. Open `firmware/sunny_qr/sunny_qr.ino`.
4. Set the options in the **Tools** menu:
   - **Board:** XIAO_ESP32C3 (or ESP32C3 Dev Module)
   - **Partition Scheme:** Huge APP (3MB No OTA/1MB SPIFFS). This is required, because the sketch does not fit the default partition. If your board entry has no Partition Scheme menu, pick ESP32C3 Dev Module instead.
   - **USB CDC On Boot:** Enabled
5. Set `DEVICE_ID` and `AP_CHANNEL` near the top of the sketch for this unit (see the table in the sketch).
6. Click Upload.

Do not hold the left button while powering on: it is also the BOOT button.

## Using Sunny

1. Switch Sunny on. The first screen shows a QR code.
2. Scan the code with a phone camera to join Sunny's own WiFi. A welcome page pops up with a button to the dashboard.
3. If the code won't scan, press the right button for the network name and password as text, then open `http://192.168.4.1`.

The dashboard shows live readings, starts and stops recordings, and lets you download them as CSV files. The Settings page adds Sunny to a home or venue WiFi, and sets an optional owner PIN.

Buttons:

- **Right, short press:** next screen
- **Left, short press:** start or stop recording (Sunny asks first: left = no, right = yes)
- **Right, hold 3 seconds:** look for a known WiFi network now

Once Sunny has joined another WiFi it also answers at `http://<DEVICE_ID>.local` (for example `http://sunny-1.local`), and sends its readings as tab-separated UDP packets to the addresses in `UDP_TARGETS` on port 9000.

## WiFi passwords

- **Sunny's own WiFi:** the password is `AP_PASSWORD` in the sketch. Change it before building your own unit.
- **Home or venue WiFi:** add networks from the Settings page. They are saved on the device, not in the code.
- **Built-in list:** `WIFI_NETWORKS` in the sketch is empty on purpose. If you fill it in to flash several units, do not commit that change.

## Troubleshooting

Open the Serial Monitor at 115200 baud. Sunny prints what it does at boot and how long each step took. Type `sd` to test the microSD reader, or `sdpins` to check its wiring.

## Credits and license

Sunny's firmware is released under the [MIT License](LICENSE).

`qrcodegen.c` and `qrcodegen.h` are the [QR Code generator library](https://www.nayuki.io/page/qr-code-generator-library) by Project Nayuki, also MIT licensed. Their copyright notice is kept at the top of both files.
