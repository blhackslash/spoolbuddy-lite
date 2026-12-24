# Parts and wiring

## Electronics

- ESP32 dev board with 30 pins. The case fits boards of about 52 × 28 mm with mounting holes 47 × 23 mm apart.
- PN532 module, the red square one (about 42 × 40 mm)
- HX711 module (about 24 × 16 mm)
- Bar load cell for 5 kg, 75 × 13 × 13 mm, with M4 threads. A full 1 kg spool weighs about 1.25 kg, so a 1 kg cell is
  too small.
- Jumper wires

The [case](case.md#screws) also needs a few screws.

## Wiring

| From | Pin | ESP32 |
|---|---|---|
| PN532 | SDA | GPIO 18 |
| PN532 | SCL | GPIO 19 |
| PN532 | VCC, GND | 3V3, GND |
| HX711 | DT (DOUT) | GPIO 16 (`RX2`) |
| HX711 | SCK | GPIO 17 (`TX2`) |
| HX711 | VCC, GND | **3V3**, GND |

| Load cell | HX711 |
|---|---|
| Red | E+ |
| Black | E− |
| White | A− |
| Green | A+ |

!!! warning "Power the HX711 from 3V3, not 5V"
    Its data pin follows its supply voltage, and the ESP32 tolerates only 3.3 V.

- Set the PN532's switches to I2C: 1 on, 2 off.
- The load cell's colours are the usual ones, but they vary. If white and green are swapped, calibration corrects the
  sign.
- Keep the load cell's wires short and away from the PN532's antenna.

The pins can be changed in `config.h`.
