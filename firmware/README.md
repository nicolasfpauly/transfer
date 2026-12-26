# Transfer 2.0.0 for Hundekraft 3.4 beta 27

This build uses the [HK beta 27 source snapshot](https://github.com/hundekraft/op1-workshop/blob/main/beta/source/hundekraft-3.4-beta-27-source.tar.gz) and an original OP-1 R246 image supplied locally. Keep all working files outside the repository. The patch is relative to `ext/kennel/synth_sdk`.

The firmware adds one KNL export, `op1_usb4_bind`. It provides a single owner with USB device state, detach, profile selection, attach and synchronous packet callbacks. The two additional R246 hooks handle the receive packet size and payload. Existing HK descriptor and transmit hooks handle the outgoing layout. Four stereo pairs carry four mono tracks at 44.1 kHz. When receiving, the return stream is silent. Transfer uses no Tape Insert slot. Strip stays in the default selection.

The plugin handles the Album key, display, USB profile transitions, buffering, cues, synchronisation, tape I/O and edit map. The SPL1 trailer uses previously reserved bytes 22 and 23 for tempo in tenths of a BPM. Older recordings can supply a whole BPM from the preview. A missing or invalid trailer cannot restore precise clip boundaries. Keep the original recording.

## Rebuild

Use Python 3, GNU Blackfin GCC 13.3.0, binutils 2.42 and the dependencies listed in the HK snapshot. Start in a clean working directory containing the unpacked snapshot as `hk/`, the stock file as `r246.op1`, and a checkout as `transfer/`. Use absolute paths for the two toolchain prefixes. For a combined toolchain set both to the same directory.

```sh
set -eu
export TC=/path/to/blackfin-gcc
export BU=/path/to/blackfin-binutils
export PATH="$TC/bin:$BU/bin:$PATH"
export KENNEL="$PWD/hk/ext/kennel"
python3 hk/build.py --verify
curl -fL https://hundekraft.github.io/op1-workshop/beta/variants/200000000000007ff/content_gin.knl -o content_gin.knl
patch -d "$KENNEL/synth_sdk" -p1 < transfer/firmware/usb4.patch
transfer/build.sh
python3 hk/build.py --firmware r246.op1 --toolchain "$TC/bin" --binutils "$BU/bin"
python3 transfer/firmware/assemble.py hk transfer/dist/transfer.knl Transfer-2.0.0-HK27.op1
```

The assembler pins Gin to the beta 27 workshop binary by SHA-256 because its local build differed. If the workshop has moved on, use the corresponding file from the beta 27 archive. The other 96 included HK plugins, including Strip, match the workshop manifest as built. The unmodified local build of the default configuration did not reproduce HK’s whole-package hash. Its core loader image matched the published manifest.

The intermediate HK build prepares the base. Only the final assembly adds the separately packed Transfer and omits Four Tapes and Windwood. Always rebuild the base in a clean snapshot after changing firmware code. The source archive SHA-256 is `ee13a0388e94a90948640c8c322c83fba59345b43d440fc00e465068fed5640d`.

## Rebuild the browser patcher

With a little-endian host, C++17, gzip and Node 24, continue in the same directory.

```sh
cp -R transfer/firmware/patcher .
(cd patcher && python3 generate.py)
```

The generator traces the local encoder, builds a delta, rejects a truncated and a modified input, then checks the resulting HTML against the complete local build. Keep the raw files, firmware and intermediate data private.

## Host tests

Copy the tests to a scratch directory. The second test reads the original STRESS512 WAV from the README, renamed locally to `stress.wav`. It checks its SHA-256 before extracting the map.

```sh
cp -R transfer/tests .
cp -R "$KENNEL/synth_sdk" tests/sdk
cp -R transfer/src/. tests/sdk/
cd tests
run_test() {
    gcc -Isdk -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections "$1.c" -o "$1"
    "./$1"
}
run_test test
python3 usb.py "$KENNEL/synth_sdk"
python3 stress_test.py
python3 drive_test.py
run_test old_import
```

These tests mock HK services and feed packet data in memory. They do not exercise USB enumeration, flash throughput, display timing or physical controls.
