# Test builds

Builds for testing before a release. **Not a release:** they may change or go. For everyday use,
take the latest from [Releases](https://github.com/Slushy90/NanoVNA-DipStick/releases/latest).

For the 2.8" NanoVNA-H only. Install it like a release: the easiest way is the
[browser installer](https://slushy90.github.io/NanoVNA-DipStick/flash/): choose
**"A .bin file on this computer"**, pick the file, CONNECT, INSTALL. It backs up first and keeps
your calibrations. Settings → About shows the version.

## v1.5-test1

**[Download NanoVNA-H_DipStick-Lite-Landscape-v1.5-test1.bin](https://github.com/Slushy90/NanoVNA-DipStick/raw/landscape/test-builds/NanoVNA-H_DipStick-Lite-Landscape-v1.5-test1.bin)**

SHA-256: `4beb11d2c69b84fcacd8be89268244e8886123f1f8272a97da68b49492791114`

New since v1.4:

- **Jog fix: no more "freezing" while holding the jog.** If the jog switch's contact opened for a
  moment while held (common on a worn or lightly pressed jog), the firmware stopped reading it until
  it was let go. Now it keeps going. Please test: hold the jog along the SWR Chart and in Antenna
  Check's TARGET, both ways, lightly too.
- **S11 log magnitude (dB) on the SWR Chart.** Tap the scale numbers or tag: after AUTO, 1-2, 1-3,
  1-4 and 1-10 comes **S11 dB**, 0 to -30 dB, with the marker in dB. Tap again for AUTO.

Report how it goes in [Discussions](https://github.com/Slushy90/NanoVNA-DipStick/discussions)
or [Issues](https://github.com/Slushy90/NanoVNA-DipStick/issues), with the version from About.
