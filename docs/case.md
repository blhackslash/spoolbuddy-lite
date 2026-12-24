# Case

The spool lies flat on a platform that rests only on the load cell. The PN532 sits right below it, under the deck.

![The finished station](images/photo-finished.jpg){ width="480" }

/// caption
The first build. Its symbol differs from the one in the published files.
///

## Get the files

Each [release](https://github.com/blhackslash/spoolbuddy-lite/releases) has the parts as 3MF, ready to print, and all
formats (3MF, STL, STEP) in `SpoolBuddy_Lite_Case.zip`.

To change something, edit the [build123d](https://github.com/gumyr/build123d) script. Board sizes, clearances and screw
holes are parameters at its top. With [uv](https://docs.astral.sh/uv/), from the repository's folder:

```bash
uv run --no-dev case/spoolbuddy-lite-case.py
```

This writes each part to `models/`. Without `--no-dev`, uv also installs the viewer that shows the model in VS Code
(OCP CAD Viewer).

## Print

| Part | Material | |
|---|---|---|
| Base, Deck, Platform, Hub | PETG | The parts are designed for its stiffness |
| Feet | TPU | All six in one file |

All parts print without supports in the orientation they are exported in, and fit a 180 mm bed.

The platform comes in two versions. Print only one:

| File | NFC symbol |
|---|---|
| `SpoolBuddy_Lite_Platform` | Opposite the USB socket, where the reader normally sits |
| `SpoolBuddy_Lite_Platform_Reader_Above_ESP32` | On the side of the USB socket, for [short wires](#short-wires) |

The NFC symbol is engraved in the platform. To print it in a second colour, use
the file of the same name that ends in `_2_Colours.step` instead and give the part "NFC symbol" its own filament. It fills the
engraving flush. If the slicer asks, load the file as a single object with multiple parts.

## Screws

| Screws | For |
|---|---|
| 4 × M4×12 with washers | Load cell |
| 4 × M3×10 or M3×12 countersunk | Deck |
| 4 × M2×8 with small washers (up to 5 mm), best of plastic: metal ones can short the header pins | ESP32 |
| 1 × M3×12 | Overload stop |

The deck's screws cut their own thread in the plastic. The first build has M3 heat-set inserts there instead, 5 mm
long, with M3×8 screws. To make room for inserts, set `lid_hole` in the script, for example to 4 mm.

## Assemble

![The base from above, with the load cell mount, four ESP32 posts and the HX711 holder](images/base-inside.png){ width="480" }

1. Screw the load cell's **wire end** to the pedestal, from below. The slots fit holes 3.5 to 17.5 mm from the cell's
   ends. Keep the cell centred and straight.
2. Screw the ESP32 to its four posts, with the pins up and the USB socket at the opening. Set the HX711 into its
   holder with the pins up. A drop of hot glue at the corners keeps it there; nothing else needs glue.
3. Slide the PN532 into the rails under the deck, **antenna side towards the deck**, until it snaps behind the ridge.
   The pin header can point towards the centre or, as here, to the side.

    ![The PN532 in its rails under the deck, with four wires plugged in](images/photo-reader.jpg){ width="360" }

4. Plug in the wires. Tape them down so that none touches the load cell or can reach the slot in the deck. Screw on
   the deck, with the reader on the side opposite the USB socket. If the wires are too short for that, see
   [Short wires](#short-wires).

    ![The open base with the load cell, ESP32 and HX711 wired up, and the deck beside it](images/photo-inside.jpg){ width="600" }

5. Screw the platform to the free end of the load cell, through the deck's slot. Trim loose strands in the screw slot
   first, so that the washers sit flat. The platform must not touch the deck anywhere. Press in the hub.

    ![Two screws in the platform's slot, next to the recess for the hub](images/photo-platform-screws.jpg){ width="300" }

6. Set the overload stop: put a full spool on, turn the M3×12 screw in from below until the reading just starts to
   drop, then back it off by a quarter turn.
7. Press the feet into the pockets under the base. They hold by friction. If they are too tight or too loose, change `foot_press` in the
   script.

    ![The base from below, with six feet, the overload stop's hole and the load cell's slot](images/photo-feet.jpg){ width="420" }

!!! warning "Don't drop a spool on it"
    The overload stop protects the load cell from too much weight, but not from an impact.

Then [calibrate the scale](use.md#calibrate-the-scale).

## Short wires

The deck also fits turned by 180 degrees. The PN532 then sits right above the ESP32, and short jumper wires reach it.
The first build is made this way.

- Print the platform `SpoolBuddy_Lite_Platform_Reader_Above_ESP32`, so that the symbol is above the reader.
- With straight plugs, about 4 mm are left between those on the ESP32 and the reader's rails. Plugs that hang down from
  the PN532 must not meet those on the ESP32, so bend the PN532's wires to the side and don't force the deck closed.
