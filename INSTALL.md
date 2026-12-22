# Installing DipStick Lite Landscape on a NanoVNA-H

A step-by-step guide for the **2.8" NanoVNA-H**. No experience needed: if you can
download a file and click buttons, you can do this. It takes about **10 minutes**,
and **your calibrations are kept**.

> **Not for the 4" NanoVNA-H4.** This firmware is for the 2.8" NanoVNA-H only.

There are two ways to install it. Both keep your calibrations:

- **[Way 1: the browser installer](#way-1-the-browser-installer-quickest)** (quickest): a web page
  in Chrome or Edge on a computer, or Chrome on an Android phone. A few clicks, and it makes the backup for you.
- **[Way 2: STM32CubeProgrammer](#way-2-stm32cubeprogrammer)**: ST's free programming tool, if
  you'd rather use it or the browser way doesn't work for you.

## Way 1: the browser installer (quickest)

**What you need:** a computer (Windows, Mac or Linux) with **Chrome** or **Edge**, the
NanoVNA, and a USB-C **data** cable. An **Android phone** with **Chrome** works too, through a
USB **OTG adapter** (USB-C plug to USB-A socket, then the NanoVNA's normal lead). iPhones can't.

### Step 1: Open the installer

Go to **[slushy90.github.io/NanoVNA-DipStick/flash](https://slushy90.github.io/NanoVNA-DipStick/flash/)**.
Under **Choose the firmware**, **Latest release** is already ticked, with a green tick under it
once it has loaded and checked the file. To install a different version, tick the second option and choose
the .bin.

![Latest release, ticked](doc/install/web-1-choose.png)

### Step 2: Put the NanoVNA in update mode

1. Switch the NanoVNA **off** and plug it into the computer.
2. **Hold the jog switch pressed in**, and switch it **on**. Let go. The screen stays
   **white** (or dark): that's update mode.

Already running DipStick Lite? **Settings → Firmware**, pressed twice, does the same.

### Step 3: Connect

Press **CONNECT**. A small window lists USB devices: pick **STM32 BOOTLOADER**, then
**Connect**. The page says **Connected in update mode, 128 KB**. Many units say **64 KB**
instead: that's fine here.

**Windows: nothing in the list?** Windows needs a driver for update mode. If STM32CubeProgrammer
has ever been installed on the PC, it's already there and it just works. If not, either:

- **Install [STM32CubeProgrammer](https://www.st.com/en/development-tools/stm32cubeprog.html)**
  (Part 2 below): its driver comes with it. Then press CONNECT again.
- **Or use [Zadig](https://zadig.akeo.ie/)** (no install needed), with the NanoVNA in update mode:
  **Options → List All Devices**, pick **STM32 BOOTLOADER**, check the box right of the green
  arrow says **WinUSB**, then **Replace Driver**. After that, STM32CubeProgrammer won't see the
  NanoVNA in update mode until you reinstall it.

On a **Mac** nothing is needed. On **Linux**, if the list is empty, the page has a one-line fix
under "Linux".

### Step 4: Install

Press **INSTALL**, and leave it alone for about a minute. Don't unplug or switch off.

1. **Backup:** it reads the whole chip, and the backup file **downloads by itself**
   (`NanoVNA-H-backup-....bin`, 128 KB). Keep it: it has the old firmware, your
   calibrations and your settings.
2. **Erase** and **Write:** only the firmware area. Your calibrations are never touched.
3. **Verify:** it reads everything back and checks it matches, byte for byte.
4. **Start:** the NanoVNA restarts by itself into the new firmware.

![The backup saves itself first](doc/install/web-2-backup.png)

![Backup and Erase done: writing](doc/install/web-3-writing.png)

![Installed and checked](doc/install/web-4-done.png)

### Step 5: Check

On the NanoVNA, open **Settings → About**: it shows **Landscape** and the version.
**Calibrate** still shows your **SAVED** ranges. If the screen stays white, switch it off and on.

![About: Landscape by Slushy90](doc/install/08-about.png)

That's it. The rest of this guide is Way 2.

### Putting a backup back

Under **Restore a backup** on the same page: connect in update mode (CONNECT only), choose
the backup file, then **RESTORE**. It puts everything back as it was, firmware, calibrations and
settings.

### If the browser installer doesn't work

- **Nothing in the CONNECT list:** not in update mode (white screen), a charge-only cable, or
  on Windows no driver yet (Step 3). Try another USB port, not a hub.
- **"Access denied" or "Unable to claim interface":** close STM32CubeProgrammer and anything
  else using the NanoVNA, then CONNECT again.
- **It stopped part-way:** nothing is lost. Update mode is built into the chip and can't be
  erased. Switch off, back into update mode, CONNECT, INSTALL again.
- **Still stuck:** use Way 2, or [open an issue](https://github.com/Slushy90/NanoVNA-DipStick/issues)
  with what the page said.

## Way 2: STM32CubeProgrammer

### What you need

- A **Windows PC or laptop**. STM32CubeProgrammer also runs on Mac and Linux, and the
  steps are the same once it's installed.
- A **USB-C cable that carries data**. Many cheap cables only charge: if the PC never
  sees the NanoVNA, try a different cable first.
- Your NanoVNA-H, charged.

### The two golden rules

1. **Never use "Full chip erase".** It wipes your calibrations and settings.
2. **Make the backup in Part 4.** If anything goes wrong, it puts everything back as it was.

---

## Part 1: Download the firmware

1. Go to the **[Releases page](https://github.com/Slushy90/NanoVNA-DipStick/releases/latest)**.
2. Under **Assets**, click the **.bin** file
   (named like `NanoVNA-H_DipStick-Lite-Landscape-v1.2.bin`, with the newest version number)
   to download it.
   You don't need the "Source code" files.
3. Make a folder for your NanoVNA files, for example `Documents\VNA firmware`, and
   move the .bin into it. You'll save your backup there too.

![Download the .bin from Assets](doc/install/00-github-asset.png)

## Part 2: Install STM32CubeProgrammer (one time only)

STM32CubeProgrammer is ST's free tool for programming the chip inside the NanoVNA.

1. Go to **[st.com/en/development-tools/stm32cubeprog.html](https://www.st.com/en/development-tools/stm32cubeprog.html)**
   and scroll down to **Get Software**.
2. Pick your system (**Windows 64** for most PCs) and click **Download**.
3. Choose **Download as guest**. Enter your email if it asks, then click
   **Download now** in the email ST sends you.
4. **Unzip** the download, run the **installer** inside, and click through it with the
   default options. It also installs the USB driver the NanoVNA needs.

![Pick your system, then Download](doc/install/01-st-download.png)

## Part 3: Connect the NanoVNA in update mode

1. Open **STM32CubeProgrammer**. At the top right, change **UART** to **USB**.

![Change UART to USB](doc/install/02-uart-to-usb.png)

2. Plug the NanoVNA into the PC with the USB-C data cable.
3. **Hold the jog switch in** (push it like a button) **while switching the NanoVNA on**,
   then let go. The screen stays **plain white**: that's update mode (also called DFU).
   If you see the normal DipStick screen, switch off and try again, holding the jog
   switch in a little longer.

![A white screen means update mode](doc/install/03-dfu-white.png)

4. Click the **refresh** button (circular arrows) beside **Port**. "No DFU..." changes
   to **USB1**.
5. Click **Connect**.

![Refresh, then Connect](doc/install/04-refresh-connect.png)

The top right now says **Connected**, and Target information shows **STM32F07x** and
**128 KB**.

> **Does it say 64 KB instead?** Stop here and follow
> [If STM32CubeProgrammer shows 64 KB](#if-stm32cubeprogrammer-shows-64-kb) below.
> Many NanoVNA-H units report 64 KB even though they have the full 128 KB, and
> STM32CubeProgrammer won't write a file bigger than the size it reads.

## Part 4: Back up what's on it now

This saves everything on the NanoVNA: the firmware, **your calibrations and your settings**.

1. You're on the **Memory & File editing** page (the pencil icon at the top left).
2. Check **Address** is `0x08000000`.
3. Change **Size** to **`0x20000`**. This is important: the default, 0x400, only
   saves 1 KB, which is useless as a backup.
4. Click **Read**. The log at the bottom should say **Size: 131072 Bytes**.
5. Click the small arrow beside **Read**, choose **Save As**, and save it in your
   VNA folder with a name like `NanoVNA-H backup 2026-12-20.bin`.

![Backup: Address, Size 0x20000, then Read](doc/install/05-backup-read.png)

## Part 5: Install the new firmware

1. Click the **Erasing & Programming** icon on the left (the second one down).
2. Click **Browse** and choose the **.bin from Part 1** (not your backup).
3. Check **Start address** is `0x08000000`.
4. Make sure **Full chip erase is NOT ticked**, and don't click the **Full chip erase**
   button on the right either.
5. Click **Start Programming**.

![Browse, check the address, Start Programming. Never Full chip erase.](doc/install/06-program.png)

It takes a few seconds. The log shows "Erasing internal memory sectors [0 46]": only
the part of the memory where the firmware lives is erased, so your calibrations stay
put. Wait for **100%** and a message that the download is complete.

![Programming: only the firmware area is erased](doc/install/07-programming.png)

## Part 6: Restart and check

1. Switch the NanoVNA **off**.
2. **Unplug** the USB cable.
3. Switch it back **on**. DipStick Lite starts in landscape.
4. To check the version: **MENU → Settings → About**. Under the Lite version it says
   **"Landscape v1.2"** (or whichever version you installed), and lower down
   **"Landscape by Slushy90"** with the address of the releases page.

![About: Landscape by Slushy90](doc/install/08-about.png)

That's it. Your old calibrations still work: the Calibrate list shows which ranges
are **SAVED**.

**Tip: screenshots of your NanoVNA.** The
**[NanoVNA screen capture](https://slushy90.github.io/NanoVNA-DipStick/)** page takes
a picture of the NanoVNA's screen over USB. It works in Chrome on a PC, or on an
Android phone with a USB OTG adapter, and needs nothing installed. Switch the NanoVNA
on normally (not in update mode), open the page, then press CONNECT and CAPTURE.
The About picture above was taken with it. Share your captures (an antenna's SWR, a
choke, a filter) in **[Show and tell](https://github.com/Slushy90/NanoVNA-DipStick/discussions/categories/show-and-tell)**.

---

## If something goes wrong

### If STM32CubeProgrammer shows 64 KB

**Easiest fix: use [Way 1, the browser installer](#way-1-the-browser-installer-quickest).** It
doesn't go by the size the chip reports. Or use dfu-util, as below.

Your NanoVNA almost certainly has the full 128 KB: its original firmware is bigger
than 64 KB, so the memory is there. Only the size the chip reports is wrong.
STM32CubeProgrammer believes it and refuses the file; a free tool called
**dfu-util** doesn't check, and installs it normally, keeping your calibrations.

**On Windows**

1. Close STM32CubeProgrammer.
2. Download the [dfu-util binaries](https://dfu-util.sourceforge.net/releases/dfu-util-0.11-binaries.tar.xz),
   unpack them with [7-Zip](https://www.7-zip.org/) (the file ends in `.tar.xz`, so you
   unpack it twice) and open the **win64** folder inside.
3. Copy the DipStick **.bin** from Part 1 into that **win64** folder.
4. Put the NanoVNA in update mode (Part 3 step 3: white screen).
5. In the **win64** folder, click the address bar, type `cmd` and press Enter.
   A command window opens in that folder.
6. Check dfu-util can see the NanoVNA:
   ```
   dfu-util -l
   ```
   It should list a device with `[0483:df11]`. If it lists nothing, Windows needs a
   different driver for it: run [Zadig](https://zadig.akeo.ie/), click **Options → List All
   Devices**, pick **STM32 BOOTLOADER**, check the box on the right says **WinUSB**, click
   **Replace Driver**, then try `dfu-util -l` again.
7. Back up what's on it now (firmware, calibrations and settings):
   ```
   dfu-util -d 0483:df11 -a 0 -s 0x08000000:131072 -U NanoVNA-H-backup.bin
   ```
8. Install the new firmware (type the .bin's name exactly as it is in the folder):
   ```
   dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D NanoVNA-H_DipStick-Lite-Landscape-v1.4.bin
   ```
   When it says **Download done**, it's finished. Carry on from Part 6.

If you used Zadig, STM32CubeProgrammer won't see the NanoVNA in update mode any more.
That's fine, because you use dfu-util from now on. To undo it, reinstall
STM32CubeProgrammer, which puts its own driver back.

**On a Mac or Linux**

Install dfu-util (`brew install dfu-util` on a Mac, `sudo apt install dfu-util` on
Debian, Ubuntu or Raspberry Pi OS), put the NanoVNA in update mode, and run the same
three commands from step 7 in the folder with the .bin. On Linux, put `sudo` in
front if it says it can't open the device.

### The Port stays on "No DFU..." after refresh

- Check the screen is **white**. If not, repeat Part 3 step 3.
- Try a **different USB cable** (charge-only cables are the most common cause) and
  a different USB port on the PC.
- If the cable and port are fine, reinstall STM32CubeProgrammer: it installs the DFU
  driver.

### An error while programming

- Click **Disconnect**, switch the NanoVNA off and on in update mode again (white
  screen), then **Connect** and **Start Programming** again. You can't damage it by
  retrying: the chip's update mode is built in and can't be overwritten.

### The screen stays white or blank after restarting

- Switch it off and on once more. If it's still blank, flash the .bin again from
  Part 3.

### Calibrations are missing

- Flash your **backup** from Part 4 the same way as in Part 5, choosing the backup
  .bin instead. Everything goes back exactly as it was.

### Going back to official DipStick Lite

- Download Dude Tested's Lite .bin from
  [HamRadioDude/NanoVNA-DipStick](https://github.com/HamRadioDude/NanoVNA-DipStick/releases),
  then repeat Parts 3 and 5 with it (or step 8 of the 64 KB section, with its file
  name). Your calibrations carry over.

**Still stuck?** Ask in [Discussions Q&A](https://github.com/Slushy90/NanoVNA-DipStick/discussions), or open an issue on
[this fork](https://github.com/Slushy90/NanoVNA-DipStick/issues), not on Dude Tested's,
with a photo of the screen and the log from STM32CubeProgrammer.
