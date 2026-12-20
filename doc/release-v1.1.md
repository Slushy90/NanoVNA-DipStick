**Unofficial fork by Slushy90.** Dude Tested's DipStick Lite (0.18 test 3) for the 2.8" NanoVNA-H, turned on its side to use the whole 320 x 240 screen, with a few extras. Tested on a 2.8" NanoVNA-H only: it is **not** for the 4" NanoVNA-H4. Calibrations carry over from official Lite. Please report problems with this fork here, not on HamRadioDude's repo.

**Download** `NanoVNA-H_DipStick-Lite-Landscape-v1.1.bin` below, under Assets.

## What's new in v1.1

- **About** now says "Landscape by Slushy90" and shows where to get updates: github.com/Slushy90/NanoVNA-DipStick/releases
- The **Custom range** "Too low" and "Too high" messages wrap neatly in the number pad.
- Otherwise the same as v1.0.

## Installing it (Windows)

**Step-by-step guide with pictures:** [INSTALL.md](https://github.com/Slushy90/NanoVNA-DipStick/blob/landscape/INSTALL.md). The short version:

**You need:** a PC, a USB-C cable that carries **data** (not a charge-only cable), and about 10 minutes. Your calibrations are kept.

**Get the programmer**
1. Go to st.com and search for **STM32CubeProgrammer**. Under **Get Software**, pick your OS (e.g. Windows 64) and click **Download**.
2. Choose **Download as guest**, enter your email if asked, then **Download now** from the email link.
3. Unzip the download and run the installer inside.

**Get the firmware**
4. Make a folder for your NanoVNA firmware (e.g. `VNA firmware`).
5. Download `NanoVNA-H_DipStick-Lite-Landscape-v1.1.bin` from **Assets** on this page into that folder.

**Connect the NanoVNA**
6. Open STM32CubeProgrammer. At the top right, change **UART** to **USB**.
7. Plug the NanoVNA into the PC. **Hold the jog switch in while switching it on.** The screen stays **white**: that's DFU (update) mode.
8. Click the **refresh** button (circular arrows) next to **Port**. It changes from "No DFU..." to **USB1**. Click **Connect**: it says **Connected**, and Target information shows an **STM32F07x, 128 KB**.

**Back up what's on it now** (firmware, calibrations and settings)
9. On the **Memory & File editing** page (the first icon on the left), set **Address** to `0x08000000` and **Size** to `0x20000`. The default 0x400 only saves 1 KB, which is no use as a backup.
10. Click **Read**. The log should say **Size: 131072 Bytes**. Then click the arrow beside Read, choose **Save As** and save it in your firmware folder (e.g. `NanoVNA-H backup.bin`).

**Flash the new firmware**
11. Click **Erasing & Programming** (the second icon on the left).
12. Click **Browse** and choose the v1.1 .bin. Check **Start address** is `0x08000000`.
13. Make sure **Full chip erase is NOT ticked**, then click **Start Programming**. **Never click "Full chip erase"**: it wipes your calibrations. The log shows "Erasing internal memory sectors [0 46]", which is only the firmware's part of the memory.
14. When it reaches 100% and says the download is complete, switch the NanoVNA **off**, unplug the cable, and switch it **on**. Done.

**To go back:** flash your backup .bin (or Dude Tested's official Lite .bin) the same way.

## What it does, in plain words

**Antennas**
- **Antenna Check:** tells you the best SWR on a band and whether to make the antenna **longer or shorter**, and by about how much. If the antenna doesn't match anywhere (SWR 10 or more everywhere) it says **NO DIP** instead of guessing.
- **Tune Mode:** live SWR at one frequency, fast, for adjusting an antenna or tuner while you watch.
- **SWR chart:** SWR across the band. The scale picks itself (1-2, 1-3, 1-4 or 1-10), or tap the scale to fix it.
- **Smith chart:** the antenna's impedance, for those who want it.
- **HF Overview:** SWR from 1.5 to 31 MHz in one sweep, so you can see every band an antenna works on. **CHECK** opens the band under the marker, or Tune Mode at that exact frequency if it's between bands.
- **Custom range:** type your own start and end frequency for anything not in the band list.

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
- The [capture page](https://slushy90.github.io/NanoVNA-DipStick/) takes a picture of the NanoVNA's screen over USB, in Chrome on an Android phone (with an OTG adapter) or a PC. Nothing extra is needed in the firmware.

## Notes

- Based on Dude Tested's DipStick Lite **0.18 test 3**, Smith chart build (`make TARGET=F072 SMITH=1 LANDSCAPE=1`).
- The through measurements (THRU calibration, Thru Check, Choke Check) are only in this landscape build.
- For the 2.8" NanoVNA-H only. Unofficial: please report problems here, not to Dude Tested.

SHA-256: `45caed52e7956bbd77f1df998f719913417c2f1d8625c2aeb4b069665f55c5aa`
