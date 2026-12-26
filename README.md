# Transfer

OP-1 original · Hundekraft 3.4 beta 27 · [Transfer 2.0.0 · experimental](#install)

Move all four OP-1 tape tracks to a TP-7 over USB audio and bring them back. The transfer runs in real time. The TP-7 transport stays manual.

[Open the firmware patcher](https://nicolasfpauly.github.io/transfer.knl/) · [Installation guide](#install)

## Export

**OP-1 → TP-7**

<img src="images/Transfer-Export.gif" alt="The OP-1 sends all four tape tracks to the TP-7, followed by the edit map and END cue" width="640">

With the tape stopped, press **Album (COM)** to open Transfer. Turn blue to point the arrow towards the TP-7. Connect the USB cable and wait for the blue arrow to stop blinking. Check that the TP-7 sees four inputs. Start recording on the TP-7 before pressing **PLAY** on the OP-1.

Allow the end metadata to finish before stopping the TP-7. Keep the original recording intact for the return trip.

## Import

**TP-7 → OP-1**

<img src="images/Transfer-Import.gif" alt="Four USB input meters responding to TP-7 playback before the OP-1 syncs and restores the tape" width="640">

**Back up the active tape and use an empty tape for testing.** Turn blue to point the arrow towards the OP-1. Play a section with audio on all four tracks. Check that all four blue USB input meters respond, then rewind the TP-7 to before the opening cue. Press REC to arm and REC again to wait for sync. Start playback on the TP-7.

Press STOP to cancel. If the inputs stay silent after switching direction, disconnect, select the direction again and restart if necessary. Check clips, markers and the loop after restoration. Older exports may have no early clip map. Audio Only means the structure has not been confirmed.

Both animations show simulated transfers at accelerated speed.

## How the handshake works

Start TP-7 playback **before the opening cue**. In WAIT SYNC, the OP-1 reads a pattern embedded in all four tracks. The timing header tells it exactly when to start recording and how many samples to keep.

![Classic 01 opening beep, spoken OP-1 START, signature and preview before tape audio at about 3.665 s, with four-track sync enlarged](images/handshake.svg)

[Listen to OP-1 START](audio/Classic-START.wav?raw=true) · Listening preview · Mono WAV · 3.985 s

**Tape audio begins about 3.665 s after the opening beep.** The START preview above includes a 500 ms ending for listening. Transfer replaces that ending with 179.95 ms of clip preview and sync. The enlarged view shows the final 5.08 ms that align the four tracks. USB scheduling can add a short pause before the preview.

## End of the recording

**Keep the TP-7 recording until the OP-1 shows END.** The quiet section after the music carries the edit map. Trimming it can leave you with audio only.

![Classic 01 with 512 clips and 32 markers. DATA starts at 92.88 ms and the closing cue with OP-1 END runs from 868.57 ms to 3.701 s](images/transfer-end.svg)

[Listen to OP-1 END](audio/Classic-END.wav?raw=true) · Listening preview · Mono WAV · 3.701 s

**With 512 clips and 32 markers, the closing sequence lasts 3.701 s.** After a 92.88 ms gap, DATA takes 775.69 ms. The closing cue starts at 868.57 ms and includes the spoken “OP-1 END”. The zoom shows the first 5.08 ms of DATA, with sync polarity reversed. Fewer clips or markers shorten DATA and bring the voice forward.

## How the OP-1 rebuilds the tape

During a synced import, the OP-1 writes four continuous audio tracks as the TP-7 plays. The opening header tells it when to stop writing audio. It then listens for DATA to find out where the edits belong.

1. **Decode the edit map.** Each track carries one bit in the sign of the signal. Together the four tracks carry four bits at a time. Two groups make one byte.
2. **Check the map.** The OP-1 finishes writing buffered audio, then checks the byte count, CRC-32, tape length, clip boundaries and marker order before applying any cuts.
3. **Rebuild the clips.** Each clip has a start and end position in samples. The OP-1 applies those positions to the audio already on tape. Gaps stay empty, and silence inside a clip stays part of that clip.
4. **Restore the loop, tempo and markers.** Transfer applies the loop points and on/off state, restores the tempo to 0.1 BPM for new recordings, saves the markers and returns the playhead to the start. Classic 01 recordings can recover whole BPM from a valid preview.

For example, on track 1 of STRESS512, the first clip ends at sample 112,953 and the next starts at 123,127. The map preserves that 231 ms gap without guessing from the waveform.

| Display | What to expect |
| --- | --- |
| **RESTORED** | The clips, loop and markers are back. |
| **CHECK MAP** | Check loop and tempo. One of these settings could not be applied. |
| **CHECK MARKERS** | Check that the Markers feature is active. Marker access or saving failed. |
| **AUDIO ONLY** | The OP-1 detected DATA but could not apply the map. It saved one continuous clip per track. |
| **SAVED** | The OP-1 saved the audio without detecting the final sync pattern. Expect one clip per track. |

The eight-channel STRESS512 test recording now includes the Classic 01 START and END cues shown above. Use the full recording for import tests.

## Stress test

[Download STRESS512 for TP-7 from Google Drive](https://drive.google.com/drive/folders/1OuINBvQy1z0lCZ76Yn2IJXAuwQEN4nVa)

Use **TRANSFER-STRESS512.wav** on its own. The file runs for **5:07.366**, including five minutes of tape audio from **0:03.665** to **5:03.665**. The ZIP contains the same WAV, instructions and a reference map. Play the original eight-channel file from the beginning without trimming, normalising or downmixing it.

Back up your work and follow the [import steps](#import) on **one empty, stopped tape**. After RESTORED, check for five minutes of audio, 128 clips on each of the four tracks (512 total), 32 markers and a loop from **01:36 to 01:52**.

The WAV and its edit map have been checked offline. A full import of this stress test on hardware is still unverified.

## Install

**Original OP-1 only.** Transfer 2.0.0 uses the default Hundekraft 3.4 beta 27 selection with a single tape, without Windwood, plus the Transfer plugin and a USB audio bridge. This replaces your firmware configuration. The Classic START and END cues are included. **This build has been tested offline only.**

The firmware patch handles USB device profiles and packets. The plugin now runs the entire transfer, including sync and four-track writes through HK’s tape API. Strip is unchanged and retains its insert slots. The plugin cannot load on unmodified beta 27 or Classic 01.

1. Get the original **op1_246.op1** from [Teenage Engineering](https://teenage.engineering/downloads/op-1/original).
2. [Open the patcher in your browser](https://nicolasfpauly.github.io/transfer.knl/) and drop the unmodified R246 file into the panel. The firmware stays on your computer. For offline use, [download the HTML](https://github.com/nicolasfpauly/transfer.knl/raw/refs/heads/main/patcher/Transfer-2.0.0.html) and open it locally.
3. Select **Save verified firmware** to download **Transfer-2.0.0-HK27.op1**. The patcher checks both files with SHA-256 and never flashes the device.
4. Back up your tapes, presets and plugins. Remove any older user-installed copy of `transfer.knl` that could override the bundled one. Make sure the battery is charged. Disconnect USB and wait three seconds. Hold **COM** while switching on the OP-1. Press **1** for the firmware update, connect USB and copy only the verified `.op1` file to the update drive. Eject the drive and follow the on-screen prompts. Do not switch off during the update. See the [TE-Boot guide](https://teenage.engineering/guides/op-1/original/te-boot).

The [bundled plugin](dist/transfer.knl) is also available separately for updates on this USB-enabled build. Start with a short export. Import requires a stopped tape with no clips. Keep the Markers feature enabled.

[Build instructions and USB patch](firmware/) · [Checksums](patcher/SHA256SUMS) · [STRESS512 test tape](#stress-test) · [Legacy Classic 01](https://github.com/nicolasfpauly/transfer.knl/tree/9da3a15e61de6f08b871327425bb90206891dadd)

## Build

See [the build guide](firmware/README.md) for the SDK, firmware assembly, offline patcher and tests. To rebuild only the plugin, use the beta 27 SDK and Blackfin GCC 13.3.0 with binutils in your PATH.

```sh
export KENNEL=/path/to/ext/kennel
export TC=/path/to/blackfin-toolchain
./build.sh
shasum -a 256 -c SHA256SUMS
```

## Credits

Nicolas Franck Pauly · NFP. Based on Hundekraft and pcppcp’s op1r work. Independent project for the Teenage Engineering OP-1. See [LICENSE](LICENSE) and [NOTICE](NOTICE).

Classic voice edits use Speak & Spell recordings assembled by Maxim Porges via [speakandspell](https://github.com/briansm-github/speakandspell). Third-party recordings retain their respective rights.
