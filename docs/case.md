# Case

The spool lies flat on a platform that rests only on the load cell. The PN532 sits right below it, under the deck.

## Get the files

The case is a [build123d](https://github.com/gumyr/build123d) script. With [uv](https://docs.astral.sh/uv/), from the
repository's folder:

```bash
uv run --no-dev case/spoolbuddy-lite-case.py
```

This writes each part to `models/` as 3MF, STL and STEP. Board sizes, clearances and screw holes are parameters at the
top of the script. Without `--no-dev`, uv also installs the viewer that shows the model in VS Code (OCP CAD Viewer).

## Print

| Part | Material | |
|---|---|---|
| Base, Deck, Platform, Hub | PETG | The parts are designed for its stiffness |
| Feet | TPU | All six in one file |

All parts print without supports in the orientation they are exported in, and fit a 180 mm bed.

The NFC symbol is engraved in the platform. To print it in a second colour, use
`SpoolBuddy_Lite_Platform_2_Colours.step` instead and give the part "NFC symbol" its own filament. It fills the
engraving flush. If the slicer asks, load the file as a single object with multiple parts.

## Screws

| Screws | For |
|---|---|
| 4 × M4×12 with washers | Load cell |
| 4 × M3×10 or M3×12 countersunk | Deck |
| 4 × M2×8 with small washers (up to 5 mm), best of plastic: metal ones can short the header pins | ESP32 |
| 1 × M3×12 | Overload stop |

## Assemble

![The base from above, with the load cell mount, four ESP32 posts and the HX711 holder](images/base-inside.png){ width="480" }

1. Screw the load cell's **wire end** to the pedestal, from below. The slots fit holes 3.5 to 17.5 mm from the cell's
   ends. Keep the cell centred and straight.
2. Screw the ESP32 to its four posts, with the pins up and the USB socket at the opening. Set the HX711 into its
   holder with the pins up. A drop of hot glue at the corners keeps it there.
3. Slide the PN532 into the rails under the deck, **antenna side towards the deck** and pin header towards the centre,
   until it snaps behind the ridge.

    ![The deck from below, with the PN532 in its rails](images/deck-below.png){ width="420" }

4. Plug in the wires. Tape them down so that none touches the load cell or can reach the slot in the deck. Screw on
   the deck.
5. Screw the platform to the free end of the load cell, through the deck's slot. Trim loose strands in the screw slot
   first, so that the washers sit flat. The platform must not touch the deck anywhere. Press in the hub.
6. Set the overload stop: put a full spool on, turn the M3×12 screw in from below until the reading just starts to
   drop, then back it off by a quarter turn.
7. Press the feet into the pockets under the base. If they are too tight or too loose, change `foot_press` in the
   script.

!!! warning "Don't drop a spool on it"
    The overload stop protects the load cell from too much weight, but not from an impact.

Then [calibrate the scale](use.md#calibrate-the-scale).
