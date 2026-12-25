# Transfer

OP-1 original · Hundekraft 3.4 beta 25 · NFP 4.9.0 · 1.0.3 · [Classic 01 · experimental](#install)

Move all four OP-1 tape tracks to a TP-7 over USB audio and bring them back. The transfer runs in real time. The TP-7 transport stays manual.

[Open the firmware patcher](https://nicolasfpauly.github.io/transfer/) · [Installation guide](#install)

## Export

**OP-1 → TP-7**

<img src="images/Transfer-Export.gif" alt="The OP-1 sends all four tape tracks to the TP-7, followed by the edit map and END cue" width="640">

Open Transfer and turn blue to point the arrow towards the TP-7. Connect the USB cable and wait for the blue arrow to stop blinking. Check that the TP-7 sees four inputs. Start recording on the TP-7 before pressing **PLAY** on the OP-1.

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

**Tape audio begins about 3.665 s after the opening beep.** The START preview above includes a 500 ms ending for listening. Classic 01 replaces that ending with 179.95 ms of clip preview and sync. The enlarged view shows the final 5.08 ms that align the four tracks. USB scheduling can add a short pause before the preview.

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
4. **Restore the loop and markers.** The OP-1 applies the loop points and on/off state, saves the markers and returns the playhead to the start.

For example, on track 1 of STRESS512, the first clip ends at sample 112,953 and the next starts at 123,127. The map preserves that 231 ms gap without guessing from the waveform.

| Display | What to expect |
| --- | --- |
| **RESTORED** | The clips, loop and markers are back. |
| **CHECK MARKERS** | The clips and loop are back, but saving the markers failed. |
| **AUDIO ONLY** | The OP-1 detected DATA but could not apply the map. It saved one continuous clip per track. |
| **SAVED** | The OP-1 saved the audio without detecting the final sync pattern. Expect one clip per track. |

The eight-channel STRESS512 test recording now includes the Classic 01 START and END cues shown above. Use the full recording for import tests.

## Stress test

[Download STRESS512 for TP-7 from Google Drive](https://drive.google.com/drive/folders/1OuINBvQy1z0lCZ76Yn2IJXAuwQEN4nVa)

Use **TRANSFER-STRESS512.wav** on its own. The file runs for **5:07.366**, including five minutes of tape audio from **0:03.665** to **5:03.665**. The ZIP contains the same WAV, instructions and a reference map. Play the original eight-channel file from the beginning without trimming, normalising or downmixing it.

Back up your work and follow the [import steps](#import) on **one empty, stopped tape**. After RESTORED, check for five minutes of audio, 128 clips on each of the four tracks (512 total), 32 markers and a loop from **01:36 to 01:52**.

The WAV and its edit map have been checked offline. A full import of this stress test on hardware is still unverified.

## Install

**Original OP-1 only.** Classic 01 builds NFP 4.9.0 from Hundekraft 3.4 beta 25 with a single tape, Transfer 1.0.3 and the Classic START and END announcements. It replaces the firmware configuration, including any other custom mods. The output has been checked byte for byte offline. Testing on the OP-1 is still pending.

1. Get the original **op1_246.op1** from [Teenage Engineering](https://teenage.engineering/downloads/op-1/original).
2. [Open the patcher in your browser](https://nicolasfpauly.github.io/transfer/) and drop the unmodified R246 file into the panel. The firmware stays on your computer. For offline use, [download the HTML](https://github.com/nicolasfpauly/transfer/raw/refs/heads/main/patcher/Transfer-Classic01.html) and open it locally.
3. Select **Save verified firmware** to download **NFP490-Classic01.op1**. The patcher checks both files with SHA-256 and never flashes the device.
4. Back up your tapes and presets and make sure the battery is charged. Disconnect USB and wait three seconds. Hold **COM** while switching on the OP-1. Press **1** for the firmware update, connect USB and copy only the verified `.op1` file to the update drive. Eject the drive and follow the on-screen prompts. Do not switch off during the update. See the [TE-Boot guide](https://teenage.engineering/guides/op-1/original/te-boot).

Transfer is included. If you already have the matching NFP 4.9.0 Transfer API and only need the panel, use [transfer.knl](dist/transfer.knl) with [Qennel](https://github.com/nicolasfpauly/Qennel). The standalone plugin requires firmware support for USB audio, tape access, sync and metadata.

[Classic 01 changes and build instructions](patcher/Classic01-source.zip) · [Required HK beta 25 source](patcher/hundekraft-3.4-beta-25-source.tar.gz) · [Checksums](patcher/SHA256SUMS) · [STRESS512 test tape](#stress-test)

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
