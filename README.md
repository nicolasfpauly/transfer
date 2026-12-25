# Transfer

OP-1 original · Hundekraft 3.4 beta 25 · NFP 4.9.0 · 1.0.3 · private test

Move all four OP-1 tape tracks to a TP-7 over USB audio and bring them back. The transfer runs in real time. The TP-7 transport stays manual.

## Export

Open Transfer and turn blue to point the arrow towards the TP-7. Connect the USB cable and wait for the blue arrow to stop blinking. Check that the TP-7 sees four inputs. Start recording on the TP-7 before pressing **PLAY** on the OP-1.

<br>

<img src="images/export.png" alt="OP-1 sending four tracks to a TP-7 over USB" width="640">

<br>

Allow the end metadata to finish before stopping the TP-7. Keep the original recording intact for the return trip.

## Import

**Back up the active tape and use an empty tape for testing.** Turn blue to point the arrow towards the OP-1. Check all four input levels, then cue the TP-7 before the start message. Press REC to arm and REC again to wait for sync. Start playback on the TP-7.

<br>

<img src="images/import.png" alt="TP-7 sending the four tracks back to the OP-1" width="640">

<br>

Press STOP to cancel. If the inputs stay silent after switching direction, disconnect, select the direction again and restart if necessary. Check clips, markers and the loop after restoration. Older exports may have no early clip map. Audio Only means the structure has not been confirmed.

Host previews use simulated track data with OG UI Rounded V5 on a 320 × 160 grid.

## Install

[transfer.knl](dist/transfer.knl)

Requires the NFP 4.9.0 Transfer API. This KNL draws the panel and maps the controls. USB audio, track access, synchronisation and metadata live in the matching firmware. Installing the KNL alone cannot add these services to stock HK.

These are experimental builds for the original OP-1. Keep a copy of your previous plugin before replacing it. In [Qennel](https://github.com/nicolasfpauly/Qennel), apply the selected file or files, restart and check that each one is loaded. Compatibility with unmodified Hundekraft is unverified.

## Build

Use the matching SDK and Blackfin toolchain. The source in `src/` is an overlay. The script works on a temporary copy and writes the binaries to `dist/`.

```sh
export KENNEL=/path/to/ext/kennel
export TC=/path/to/blackfin-toolchain
export PYTHON=python3.14
./build.sh
shasum -a 256 -c SHA256SUMS
```

## Credits

Nicolas Franck Pauly · NFP. Based on Hundekraft and pcppcp’s op1r work. Independent project for the Teenage Engineering OP-1. See [LICENSE](LICENSE) and [NOTICE](NOTICE).
