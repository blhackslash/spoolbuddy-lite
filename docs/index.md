# SpoolBuddy lite

A small spool station for [Bambuddy](https://github.com/maziggy/bambuddy): a PN532 reads the spool's NFC tag, and a
load cell weighs it. The ESP32 registers with Bambuddy as a SpoolBuddy device, so Bambuddy's own page at
`http://<bambuddy>/spoolbuddy` is the display, on a phone or PC.

![The station: a round case with the NFC symbol on its platform](images/station.png){ width="540" }

Each time a spool is put on the station, it does the following once:

1. Finds the spool by the ID that both of its tags share, so either side works.
2. Adds it to the inventory if it is new, with the details from the tag.
3. Saves the weight as soon as it has settled.
4. Optionally assigns it to a fixed printer slot (off by default).

Other tags, such as NTAG stickers, are reported by their UID and can be linked to a spool on the page. Writing tags
is not supported.

## Build one

1. Get the [parts and wire them](hardware.md).
2. [Upload the firmware](firmware.md), and check on the bench that it connects and reads a tag.
3. [Print the case and assemble it](case.md).
4. [Calibrate the scale](use.md#calibrate-the-scale).

!!! note
    This is an independent project, not affiliated with Bambuddy or Bambu Lab.
