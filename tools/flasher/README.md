# Browser installer for the 2.8" NanoVNA-H

Live at https://slushy90.github.io/NanoVNA-DipStick/flash/ (the `gh-pages` branch, folder `flash/`).

- `dfu.js`: a DfuSe client for the STM32 system bootloader over WebUSB, written from ST's AN3156.
  Backs up the whole chip, erases only the pages the firmware needs (never past 0x08018000,
  where calibrations start), writes, reads back to verify, and starts the new firmware.
  Ignores the bootloader's flash size string, so "64 KB" units work. Refuses H4 files and units.
- `index.html`: the page. Loads `firmware/latest.json` and the file it names, and checks its SHA-256.
- `test-dfu.mjs` + `mock-bootloader.mjs`: tests against a simulated bootloader that is strict
  about DFU states and only programs erased flash:
  `node test-dfu.mjs ../../build/H.bin`

## Publishing a new release on the page

Copy the release .bin into `gh-pages:flash/firmware/`, and update `latest.json`:

    {"version":"v1.5","file":"NanoVNA-H_DipStick-Lite-Landscape-v1.5.bin","sha256":"<sha256sum of it>"}
