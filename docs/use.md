# Use

Open `http://<bambuddy>/spoolbuddy` and put a spool on the station. A tag is read only above the NFC symbol on the
platform, so turn the spool slowly until it is recognised.

## Calibrate the scale

Until this is done, weights are shown as raw counts and never saved.

1. Mount everything that stays on the load cell, and leave the scale empty.
2. Open `/spoolbuddy/settings` in Bambuddy, go to the scale tab and start the calibration. Set zero, then wait about
   10 seconds.
3. Put a known weight on it, ideally 500 g to 2 kg, enter its weight, wait for "Stable" and calibrate.

The factor is shown as "0.00" there because it is small. That is only rounding.

To zero the empty scale later, use Tare on the page or press BOOT on the board.

## LED

| Blue LED | Meaning |
|---|---|
| Blinking | No Wi-Fi, or Bambuddy can't be reached |
| On | Spool recognised and weight saved |
| Off | Ready, or the spool isn't known or its weight hasn't settled |

## Good to know

- A saved weight counts as measured: the AMS estimate no longer changes it. Set `AUTO_SAVE_WEIGHT` to `false` to keep
  the estimate.
- Bambuddy subtracts the empty spool's weight. If a remaining weight is off, check the spool's core weight in the
  inventory.
- If a spool was added to Bambuddy by its UID alone, it gets the shared ID when that same side is scanned. If the
  other side is scanned first, a second entry appears; delete one.
