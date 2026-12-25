# Transfer

OP-1 original · Hundekraft 3.4 beta 25 · NFP 4.9.0 · 1.0.3 · private test

Move all four OP-1 tape tracks to a TP-7 over USB audio and bring them back. The transfer runs in real time. The TP-7 transport stays manual.

<img src="images/Transfer-Motion.gif" alt="Animated preview of four tracks travelling from the OP-1 to the TP-7 and back" width="640">

## Export

Open Transfer and turn blue to point the arrow towards the TP-7. Connect the USB cable and wait for the blue arrow to stop blinking. Check that the TP-7 sees four inputs. Start recording on the TP-7 before pressing **PLAY** on the OP-1.

Allow the end metadata to finish before stopping the TP-7. Keep the original recording intact for the return trip.

## Import

**Back up the active tape and use an empty tape for testing.** Turn blue to point the arrow towards the OP-1. Check all four input levels, then cue the TP-7 before the start message. Press REC to arm and REC again to wait for sync. Start playback on the TP-7.

Press STOP to cancel. If the inputs stay silent after switching direction, disconnect, select the direction again and restart if necessary. Check clips, markers and the loop after restoration. Older exports may have no early clip map. Audio Only means the structure has not been confirmed.

The animation shows a simulated transfer at accelerated speed.

## How the handshake works

Start TP-7 playback **before the opening cue**. In WAIT SYNC, the OP-1 reads a pattern embedded in all four tracks. The timing header tells it exactly when to start recording and how many samples to keep.

![Four USB waveforms showing the sync pattern, timing header, checksum and first audio frame](images/handshake.svg)

This diagram reconstructs the timing signal for a five-minute tape from the NFP 4.9.0 encoder. The clip preview comes before this signal. The full edit map comes **after the audio**, during DATA. Keep recording until END to preserve cuts, markers and the loop.

## End of the recording

**Keep the TP-7 recording until the OP-1 shows END.** The quiet section after the music carries the edit map. Trimming it can leave you with audio only.

![STRESS512 waveform after the last audio frame, with the four-track data signature, byte count, tape duration and loop points enlarged](images/transfer-end.svg)

The overview shows the end of the STRESS512 WAV. The lower panel zooms in on the first 5.08 ms of DATA. The sync pattern has the opposite polarity to the opening handshake. The size of the block varies with the number of clips and markers.

## Stress test

[Download STRESS512 for TP-7 from Google Drive](https://drive.google.com/drive/folders/1OuINBvQy1z0lCZ76Yn2IJXAuwQEN4nVa)

Use **TRANSFER-STRESS512.wav** on its own. The ZIP contains the same WAV, instructions and a reference map. Play the original eight-channel file from the beginning without trimming, normalising or downmixing it.

Back up your work and follow the [import steps](#import) on **one empty, stopped tape**. After RESTORED, check for five minutes of audio, 128 clips on each of the four tracks (512 total), 32 markers and a loop from **01:36 to 01:52**.

The WAV and its edit map have been checked offline. A full import of this stress test on hardware is still unverified.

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
