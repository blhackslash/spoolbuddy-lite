# Development

| Folder | |
|:--|:--|
| `firmware/spoolbuddy-lite` | The sketch: `spoolbuddy-lite.ino` (Wi-Fi, Bambuddy, one action per placement), `bambu_tag` (tag data), `scale.h` (averaging and calibration), `watchdog.h` (restart after a hang), `config.h` |
| `case` | The case as one build123d script |
| `docs`, `zensical.toml` | This site |

## Checks

Every pull request compiles the firmware with ESP32 core 3.x and 4.x and exports the case, whose files are attached to
the run of the *Build* workflow. Further workflows check the AI declarations and the licence information, and build
this site.

```bash
uv run --no-dev case/spoolbuddy-lite-case.py   # export the case
uvx zensical serve                             # preview this site at http://localhost:8000
uvx reuse lint                                 # licence information
```

There are no automated tests of the firmware's behaviour, so say in a pull request whether you tried it on hardware.

## Releases

Publish a [GitHub release](https://github.com/blhackslash/spoolbuddy-lite/releases/new) with a tag such as `v1.0.0`.
The *Release* workflow then exports the case from that tag and attaches the files to the release.

## AI declarations

This project was largely written by AI. Every pull request declares how it was made and how a person checked it, with
the boxes of its template. [aisignoff](https://www.industrial-mathematics.org/aisignoff/) checks the declaration
before the merge and records it for each line. The models that may be used are listed in `.github/aisignoff-gate.toml`,
and the [report](https://blhackslash.github.io/spoolbuddy-lite/signoff/) shows the levels of every file.
