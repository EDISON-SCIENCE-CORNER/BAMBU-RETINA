# Bambu Retina

**An animated robotic eye for the Bambu Lab A1** — a round AMOLED display that sits on the extruder and shows everything the printer is doing. It works over Wi-Fi, directly with the printer, no cloud needed.

[![Watch the build video](https://img.youtube.com/vi/Y44_rXHREiM/maxresdefault.jpg)](https://youtu.be/Y44_rXHREiM)

▶️ **Watch the full build video:** https://youtu.be/Y44_rXHREiM

[![Buy Me a Coffee](https://img.shields.io/badge/Buy%20Me%20a%20Coffee-support%20this%20project-FFDD00?logo=buymeacoffee&logoColor=black)](https://buymeacoffee.com/esclabs)
[![YouTube](https://img.shields.io/badge/YouTube-Edison%20Science%20Corner-FF0000?logo=youtube&logoColor=white)](https://www.youtube.com/@EDISON_SCIENCE_CORNER)

![Bambu Retina on the A1](photos/cover.jpg)

---

## Features

- **Idle:** blinking animated eyes with nozzle and bed temperature
- **Printer steps:** heating, bed levelling, homing, nozzle cleaning, calibration — each with its own screen
- **Printing:** eyes → liquid globe that fills with the print % (red → orange → green → blue) → big digits for time left, layer, nozzle and bed temperature. Tap the screen for the next page
- **Filament load / unload:** spool animation in the real colour of your filament (from the AMS / external spool)
- **Finished / failed:** happy eyes or error eyes
- **Web app** (`http://bamburetina.local`): live printer status, Wi-Fi and printer settings, 6 face styles, eye colour, brightness, animated emojis and your own Telegram stickers (`.tgs`)
- Read-only connection to the printer's local MQTT server — it never sends commands, so it can't affect your prints

## Hardware

| Part | Qty |
| --- | --- |
| [Waveshare ESP32-S3 1.43" Round AMOLED Touch Display (metal case)](https://www.waveshare.com/esp32-s3-touch-amoled-1.43.htm?sku=30203) | 1 |
| LM2596 DC-DC buck converter (24 V → 5 V) | 1 |
| Female jumper wires | 2 |
| Wire with 2-pin header (5 V to the display) | 1 |
| Bambu Lab A1 | 1 |

![Components](photos/components.jpg)

## Repository contents

| Folder | What's inside |
| --- | --- |
| `arduino code/` | `BambuRetina.ino`, `config.h`, `webpage.h`, `lottie_js.h` |
| `stl/` | Extruder shell for the metal-case display (`AMOLED143_METALCASE_FLAT_v3.3mf`), LM2596 case top and bottom |
| `photos/` | Build photos |

## 3D printing

- **Extruder shell:** print face-down, **no supports needed** (the front is flat). PETG or ABS recommended because it sits close to the hotend.
- **LM2596 case:** top and bottom pieces.
- Tip: print a small test ring first to check the display fits the pocket (49.8 mm).

## Wiring

```
A1 4-pin AMS port (24 V, GND) ──► LM2596 IN+ / IN−
LM2596 OUT+ / OUT− (set to 5.0 V) ──► Display 5V / GND
```

> ⚠️ **Set the LM2596 output to 5 V with a multimeter BEFORE connecting the display**, otherwise you will damage it. Check the polarity of the AMS port first, add a drop of glue on the potentiometer, and tie the wires down — the extruder moves all the time.

![Assembly](photos/assembly.jpg)

## Flashing the firmware

1. Install the **ESP32 board package** in the Arduino IDE.
2. Install these libraries from the Library Manager:
   - GFX Library for Arduino (moononournation)
   - PubSubClient (Nick O'Leary)
   - ArduinoJson (Benoit Blanchon, v7)
3. Put the 4 files from `arduino code/` in a folder named **`BambuRetina`** and open `BambuRetina.ino`.
4. Board settings:

| Setting | Value |
| --- | --- |
| Board | ESP32S3 Dev Module |
| PSRAM | **OPI PSRAM** |
| Flash size | 16MB (128Mb) |
| Partition scheme | **16M Flash (3MB APP/9.9MB FATFS)** |
| USB CDC On Boot | Enabled |

5. Upload.

> If the board keeps restarting, PSRAM is not set to **OPI PSRAM**.

## Setup

1. On first start, the display creates a Wi-Fi hotspot called **`BambuRetina-XXXX`**. Connect to it with your phone — the setup page opens (or go to `192.168.4.1`).
2. Enter your Wi-Fi details and the printer details:
   - **IP address and access code:** on the A1, *Settings → 3rd page → LAN Only Mode* (you don't need to switch it on)
   - **Serial number:** *Settings → Device*, or in Bambu Studio
3. Press **Save & restart**. The display joins your Wi-Fi and connects to the printer.
4. After that, open **`http://bamburetina.local`** any time to change faces, colours, brightness or play emojis and stickers.

Hold the screen for 3 seconds to open the setup hotspot again. You can also fill in `config.h` before uploading — values in `config.h` win whenever you change them.

## How it works

Every Bambu Lab printer runs an MQTT server on your local network. Bambu Retina connects to it (port 8883, TLS, user `bblp`, password = access code), subscribes to `device/<serial>/report` and reads the print state, progress, time left, layers, temperatures, current step and filament colour. The connection runs in its own task on the ESP32's second core, so the animations stay smooth.

## Troubleshooting

| Problem | Fix |
| --- | --- |
| Board keeps restarting | Set PSRAM to **OPI PSRAM** |
| Stuck on the "Printer" spinner, serial shows `rc=-2` | Wrong printer IP, or printer on a different network. Check the IP and reserve it in your router |
| `rc=4` or `rc=5` | Wrong access code, or try enabling LAN Only + Developer Mode on newer firmware |
| Stickers can't be uploaded | Use the partition scheme **16M Flash (3MB APP/9.9MB FATFS)** |

## Credits and license

- The extruder shell is a remix of **BIGTREETECH's open-source A1 Shell Classic** ([bigtreetech on GitHub](https://github.com/bigtreetech)), licensed **CC BY-NC-SA 4.0**. The remix is shared under the same licence: credit required, **non-commercial use only**, share-alike.
- Display: Waveshare ESP32-S3-Touch-AMOLED-1.43.

## Support

If you like this project, you can support my work here:

[![Buy Me a Coffee](https://img.shields.io/badge/Buy%20Me%20a%20Coffee-esclabs-FFDD00?logo=buymeacoffee&logoColor=black)](https://buymeacoffee.com/esclabs)

- 🎥 YouTube: [Edison Science Corner](https://www.youtube.com/@EDISON_SCIENCE_CORNER)
- 🌐 Website: [esclabs.in](https://www.esclabs.in)

Questions? Comment on the video or ask in my Telegram group.
