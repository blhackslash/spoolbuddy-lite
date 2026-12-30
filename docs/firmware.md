# Firmware

Needs Bambuddy 1.4.0 or newer to add new spools by itself. From 1.3.0, everything else works, and new spools are added
with a tap on the page.

## Install

1. In the Arduino IDE, install the board package **esp32** by Espressif (3.x or 4.x) and these libraries:
    - **ArduinoJson** 7 (Library Manager)
    - **HX711 Arduino Library** by Bogdan Necula (Library Manager)
    - `PN532` and `PN532_I2C` from [elechouse/PN532](https://github.com/elechouse/PN532), both folders copied into the
      `libraries` folder
2. In `firmware/spoolbuddy-lite`, copy `secrets.example.h` to `secrets.h` and fill in the Wi-Fi, Bambuddy's address
   and an API key that allows "Manage Inventory". Git ignores `secrets.h`; never commit it.
3. Open `spoolbuddy-lite.ino`, choose the board **ESP32 Dev Module** and upload. If the upload doesn't start, hold
   BOOT until it does.

## Check the connection

Open the serial monitor at 115200 baud and press EN on the board.

| Log | Meaning |
|---|---|
| `PN532 ready` | The reader is wired correctly |
| `PN532 not found` | Check its wiring and its I2C switches |
| `Wi-Fi not connected`, `… is not among the … networks in range` | Check the name. The ESP32 only joins 2.4 GHz networks |
| `Wi-Fi not connected`, but the network is in range | Most likely the password |
| `No answer from Bambuddy` | Check `BAMBUDDY_URL`: `http://`, the port, no slash at the end, not `localhost`. If the address opens on the server itself but not on a phone, a firewall is blocking the port |
| `POST …: 401` or `403` | The API key is wrong or lacks "Manage Inventory" |
| `Wi-Fi lost: …` | The connection ended, with the reason. It joins again by itself |
| `Registered with Bambuddy as sb-…` | Connected |

It tries Wi-Fi again every 15 seconds and Bambuddy every 5 seconds. If Bambuddy doesn't answer for a minute, it joins
Wi-Fi again, and after 10 minutes it restarts, so it comes back on its own once the network and Bambuddy do.

If the program itself hangs, a watchdog restarts it after 2 minutes. To see whether that happened, and what it was doing,
run the NFC diagnostic on Bambuddy's page under Settings > Device: it lists the restarts since the station was plugged in.

## Settings

In `config.h`:

| Setting | Default | |
|---|---|---|
| `AUTO_CREATE_SPOOLS` | `true` | Add unknown Bambu Lab spools to the inventory. Set it to `false` if Bambuddy uses Spoolman |
| `AUTO_SAVE_WEIGHT` | `true` | Save the weight once per placement |
| `AUTO_ASSIGN` | `false` | Assign the spool to the printer slot set below it |

The pins are in the same file. Updating the firmware from Bambuddy's page doesn't work, so upload it over USB.
