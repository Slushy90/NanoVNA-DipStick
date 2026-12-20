**Unofficial fork by Slushy90.** Dude Tested's DipStick Lite (0.18 test 3) for the 2.8" NanoVNA-H, turned on its side to use the whole 320 x 240 screen, with a few extras. Tested on a 2.8" NanoVNA-H only: it is **not** for the 4" NanoVNA-H4. Calibrations carry over from official Lite. Please report problems with this fork here, not on HamRadioDude's repo.

**Download** `NanoVNA-H_DipStick-Lite-Landscape-v1.2.bin` below, under Assets. New to flashing? Follow the **[step-by-step install guide](https://github.com/Slushy90/NanoVNA-DipStick/blob/landscape/INSTALL.md)**, with pictures.

## What's new in v1.2

- **CHECK in Tune Mode.** A new button beside the frequency opens Antenna Check right where you're tuned, with the TARGET set to that frequency:
  - inside a listed band (e.g. 14.190 MHz): straight to that band
  - inside your Custom range: straight to Custom
  - anywhere else (e.g. 5.505 MHz): tap once and it asks, tap again and the Custom range moves to centre on it (2% either side, at least 50 kHz)
- **Custom range is quicker to change.** Choosing **Custom** on the Bands list, or tapping **Custom** in the title bar of Antenna Check or the SWR/Smith chart, goes straight to typing a new start and end. The pad shows the range you have now, and **KEEP** (where BACK was) keeps it. A new range opens on the screen you typed it from.
- **TARGET outside the Custom range** now offers to move the range there ("Move Custom here? Press again.") instead of only saying it's outside the sweep.
- **About** now shows the version: "Landscape v1.2", under the Lite version.
- **Fixed:** after a "press again" warning, typing a different number now needs its own confirmation.
- Moving the Custom range clears the **Custom** calibration only. Your other calibrations are untouched, and a wider one that covers the new range (e.g. HF ALL for 5.5 MHz) is used automatically.

## Installing it

Full guide with pictures: **[INSTALL.md](https://github.com/Slushy90/NanoVNA-DipStick/blob/landscape/INSTALL.md)**. In short: STM32CubeProgrammer, USB, hold the jog switch in while switching on (white screen), Connect, back up with Size `0x20000`, then Erasing & Programming → Browse → Start Programming. **Never use Full chip erase**, so your calibrations are kept.

## What it does, in plain words

**Antennas**
- **Antenna Check:** tells you the best SWR on a band and whether to make the antenna **longer or shorter**, and by about how much. If the antenna doesn't match anywhere (SWR 10 or more everywhere) it says **NO DIP** instead of guessing.
- **Tune Mode:** live SWR at one frequency, fast, for adjusting an antenna or tuner while you watch. Type any frequency, not just ham bands. **CHECK** opens Antenna Check right there: its band, or the Custom range moved to it.
- **SWR chart:** SWR across the band. The scale picks itself (1-2, 1-3, 1-4 or 1-10), or tap the scale to fix it.
- **Smith chart:** the antenna's impedance, for those who want it.
- **HF Overview:** SWR from 1.5 to 31 MHz in one sweep, so you can see every band an antenna works on. **CHECK** opens the band under the marker, or Tune Mode at that exact frequency if it's between bands.
- **Custom range:** type your own start and end frequency for anything not in the band list (marine VHF, PMR, AIS...). Choose **Custom** on the Bands list, or tap **Custom** in the title bar, to type a new range; **KEEP** keeps the one you have. Typing a TARGET outside it offers to move the range there.

**Coax and cables**
- **Cable Check:** how long a cable is, or how far down it a fault is.
- **Coax Test:** works out an unknown coax's impedance (50 or 75 ohms) and velocity factor.

**Through measurements (PORT 1 to PORT 2)** *(this fork only)*
- **THRU calibration:** an optional 4th step in Calibrate: join your two leads with a barrel. Skip it if you only check antennas.
- **Thru Check, FLEX:** for finding a bad joint. Connect the cable between the leads and flex it: the loss is shown live with a scrolling strip, and any drop is held on screen (**STEADY**, **WOBBLE**, **DROPOUT**, or **NO SIGNAL** for an open cable).
- **Thru Check, SWEEP:** loss across a range: for patch leads, attenuators and filters, including a filter's pass band.
- **Choke Check:** how well a common-mode choke blocks, in ohms, across HF. Wire the winding in series between the ports and move the marker to your band: **WEAK** under 1000 ohms, **OK** to 5000, **GOOD** above. Handy for end-fed antennas.

**Easier to use**
- Big keys along the bottom, lists that read DOWN, UP, OPEN, MENU, and arrows where there's more above or below.
- **Ports left or right:** Settings → Screen turns the display to suit how you hold it.
- The Calibrate list shows which ranges are **SAVED**, **SAVED+S21** (with a THRU) or have **NO CAL**.
- A bigger number pad for typing frequencies.

**Screenshots**
- The [capture page](https://slushy90.github.io/NanoVNA-DipStick/) takes a picture of the NanoVNA's screen over USB, in Chrome on an Android phone (with an OTG adapter) or a PC. Nothing extra is needed in the firmware. Share yours in [Show and tell](https://github.com/Slushy90/NanoVNA-DipStick/discussions/categories/show-and-tell).

## Notes

- Based on Dude Tested's DipStick Lite **0.18 test 3**, Smith chart build (`make TARGET=F072 SMITH=1 LANDSCAPE=1`).
- For the 2.8" NanoVNA-H only. Unofficial: questions in [Discussions](https://github.com/Slushy90/NanoVNA-DipStick/discussions), problems in [Issues](https://github.com/Slushy90/NanoVNA-DipStick/issues), not on Dude Tested's repo.

SHA-256: `c2a813eb8d93208f4804650e45b705984f9d8b0d6ea1a8dface0e319af01aac9`
