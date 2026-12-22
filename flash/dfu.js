// DfuSe client for the STM32 system bootloader (update mode), over WebUSB.
// Written from ST's AN3156 "USB DFU protocol used in the STM32 bootloader".
// For the 2.8" NanoVNA-H (STM32F072): backs up, installs and verifies DipStick Lite
// Landscape, erasing only the pages the firmware needs, so calibrations are kept.
// GPL-3.0-or-later, part of github.com/Slushy90/NanoVNA-DipStick

export const VID = 0x0483, PID = 0xdf11;
export const FLASH = 0x08000000;
export const PAGE = 2048;                  // STM32F072 flash page
export const FW_MAX = 0x18000;             // 96 KB: calibrations and settings start at 0x08018000
export const FULL = 0x20000;               // 128 KB: the whole chip, for the backup

const DNLOAD = 1, UPLOAD = 2, GETSTATUS = 3, CLRSTATUS = 4, ABORT = 6;
export const S = { IDLE: 2, DNBUSY: 4, DNLOAD_IDLE: 5, MANIFEST: 7, UPLOAD_IDLE: 9, ERROR: 10 };
const sleep = ms => new Promise(r => setTimeout(r, ms));

// A firmware image for the H starts with its stack top (in the F072's 16 KB of RAM)
// and its reset address (in flash, odd for Thumb code). An H4 file's stack is higher.
export function checkImage(buf) {
  const b = new Uint8Array(buf);
  if (b.length < 1024) return 'That file is too small to be NanoVNA firmware.';
  if (b.length > FW_MAX) return `That file is ${(b.length / 1024).toFixed(1)} KB: more than the 96 KB the H has for firmware. It would overwrite your calibrations, so it won't be installed.`;
  const dv = new DataView(b.buffer, b.byteOffset, b.byteLength);
  const sp = dv.getUint32(0, true), pc = dv.getUint32(4, true);
  if (sp < 0x20000000 || sp > 0x20004000)
    return sp > 0x20004000 && sp <= 0x20010000
      ? 'That file is for a NanoVNA with more memory (such as the 4" H4), not the 2.8" H.'
      : 'That file doesn\'t look like NanoVNA-H firmware (.bin).';
  if (pc < FLASH || pc >= FLASH + b.length || !(pc & 1)) return 'That file doesn\'t look like NanoVNA-H firmware (.bin).';
  return null;
}

// "@Internal Flash  /0x08000000/064*0002Kg": the bootloader's own idea of the flash size.
// Many H units say 32 pages (64 KB) but have the full 128 KB, as their own firmware shows.
export function flashLayout(name) {
  const m = /\/0x0*8000000\/0*(\d+)\*0*(\d+)([KM])/i.exec(name || '');
  if (!m) return null;
  return { pages: +m[1], pageSize: +m[2] * (m[3].toUpperCase() === 'K' ? 1024 : 1048576),
           kb: +m[1] * +m[2] * (m[3].toUpperCase() === 'K' ? 1 : 1024) };
}

export class DfuSe {
  constructor(device, log = () => {}) { this.dev = device; this.log = log; this.xfer = 2048; this.intf = 0; this.alt = 0; }

  async open() {
    const d = this.dev;
    await d.open();
    if (!d.configuration) await d.selectConfiguration(1);
    // the interface with the internal flash alternate
    let found = null;
    for (const i of d.configuration.interfaces)
      for (const a of i.alternates)
        if (a.interfaceClass === 0xfe && a.interfaceSubclass === 1 && (!found || /internal flash/i.test(a.interfaceName || '')))
          found = { i: i.interfaceNumber, a: a.alternateSetting, name: a.interfaceName || '' };
    if (!found) throw new Error('This device has no update (DFU) interface.');
    this.intf = found.i; this.alt = found.a; this.altName = found.name;
    await d.claimInterface(this.intf);
    if (this.alt) await d.selectAlternateInterface(this.intf, this.alt);
    // The configuration descriptor: wTransferSize from the DFU functional descriptor (type 0x21),
    // and the alternate's string index, for when the browser didn't give us its name (Windows)
    let strIdx = 0;
    try {
      const r = await d.controlTransferIn({ requestType: 'standard', recipient: 'device', request: 6, value: 0x0200, index: 0 }, 512);
      const v = new Uint8Array(r.data.buffer, r.data.byteOffset, r.data.byteLength);
      for (let p = 0; p + 1 < v.length && v[p]; p += v[p]) {
        if (v[p + 1] === 0x21 && v[p] >= 7) { const t = v[p + 5] | v[p + 6] << 8; if (t >= 64) this.xfer = Math.min(t, 2048); }
        if (v[p + 1] === 4 && v[p] >= 9 && v[p + 2] === this.intf && v[p + 3] === this.alt) strIdx = v[p + 8];
      }
    } catch (e) { /* keep 2048 */ }
    if (!this.altName && strIdx) {
      try {
        const r = await d.controlTransferIn({ requestType: 'standard', recipient: 'device', request: 6, value: 0x0300 | strIdx, index: 0x0409 }, 255);
        const v = new Uint8Array(r.data.buffer, r.data.byteOffset, r.data.byteLength);
        let t = ''; for (let k = 2; k + 1 < Math.min(v[0], v.length); k += 2) t += String.fromCharCode(v[k] | v[k + 1] << 8);
        this.altName = t;
      } catch (e) { /* no name: carry on without the size */ }
    }
    this.layout = flashLayout(this.altName);
    await this.idle();
  }

  async ctlOut(request, value, data) {
    const r = await this.dev.controlTransferOut({ requestType: 'class', recipient: 'interface', request, value, index: this.intf }, data || new ArrayBuffer(0));
    if (r.status !== 'ok') throw new Error(`USB request ${request} failed (${r.status})`);
  }
  async ctlIn(request, value, len) {
    const r = await this.dev.controlTransferIn({ requestType: 'class', recipient: 'interface', request, value, index: this.intf }, len);
    if (r.status !== 'ok') throw new Error(`USB request ${request} failed (${r.status})`);
    return new Uint8Array(r.data.buffer, r.data.byteOffset, r.data.byteLength);
  }
  async status() {
    const v = await this.ctlIn(GETSTATUS, 0, 6);
    return { status: v[0], poll: v[1] | v[2] << 8 | v[3] << 16, state: v[4] };
  }
  // Back to dfuIDLE from wherever the bootloader was left
  async idle() {
    for (let k = 0; k < 4; k++) {
      const s = await this.status();
      if (s.state === S.IDLE) return;
      if (s.state === S.ERROR) await this.ctlOut(CLRSTATUS, 0);
      else await this.ctlOut(ABORT, 0);
    }
    throw new Error('The NanoVNA\'s update mode didn\'t respond as expected. Switch it off, then start again.');
  }
  // A download, then GETSTATUS until it has finished (the bootloader works on the GETSTATUS)
  async command(value, data, what) {
    await this.ctlOut(DNLOAD, value, data);
    for (let k = 0; k < 200; k++) {
      const s = await this.status();
      if (s.status !== 0) { await this.ctlOut(CLRSTATUS, 0).catch(() => {}); throw new Error(`${what}: the NanoVNA reported error ${s.status}.`); }
      if (s.state === S.DNLOAD_IDLE || s.state === S.IDLE) return;
      if (s.state === S.ERROR) throw new Error(`${what}: the NanoVNA reported an error.`);
      await sleep(Math.max(s.poll, 1));
    }
    throw new Error(`${what}: no answer from the NanoVNA.`);
  }
  cmd(op, addr) { const b = new Uint8Array(5); b[0] = op; new DataView(b.buffer).setUint32(1, addr, true); return b; }
  setAddress(addr) { return this.command(0, this.cmd(0x21, addr), 'Setting the address'); }
  erasePage(addr) { return this.command(0, this.cmd(0x41, addr), 'Erasing'); }

  async read(addr, len, progress) {
    const out = new Uint8Array(len);
    for (let off = 0; off < len; off += this.xfer) {
      const n = Math.min(this.xfer, len - off);
      await this.setAddress(addr + off);
      await this.ctlOut(ABORT, 0);                         // DfuSe: upload starts from dfuIDLE
      const v = await this.ctlIn(UPLOAD, 2, n);
      await this.ctlOut(ABORT, 0);                         // back to dfuIDLE: a DNLOAD isn't allowed in dfuUPLOAD-IDLE
      if (v.length !== n) throw new Error(`Reading: got ${v.length} of ${n} bytes at 0x${(addr + off).toString(16)}.`);
      out.set(v, off);
      progress && progress(off + n, len);
    }
    await this.idle();
    return out;
  }

  async write(addr, data, progress) {
    const len = data.length;
    for (let off = 0; off < len; off += this.xfer) {
      const n = Math.min(this.xfer, len - off);
      await this.setAddress(addr + off);
      await this.command(2, data.slice(off, off + n), 'Writing');
      progress && progress(off + n, len);
    }
    await this.idle();
  }

  // Erase only the pages the firmware covers, never past FW_MAX (the calibrations)
  async erase(len, progress) {
    const pages = Math.ceil(len / PAGE);
    if (pages * PAGE > FW_MAX) throw new Error('Refusing to erase into the calibration area.');
    for (let p = 0; p < pages; p++) { await this.erasePage(FLASH + p * PAGE); progress && progress(p + 1, pages); }
    await this.idle();
  }

  // Leave update mode and start the new firmware (the USB connection drops)
  async leave() {
    try {
      await this.setAddress(FLASH);
      await this.ctlOut(DNLOAD, 0);
      for (let k = 0; k < 3; k++) { await this.status(); await sleep(50); }   // manifest, then it resets
    } catch (e) { /* the bootloader resets mid-request: that's the success case */ }
    try { await this.dev.close(); } catch (e) { }
  }
}

// The whole job. step(name, done, total) reports progress; returns the backup bytes.
export async function install(dfu, image, { step = () => {}, onBackup = () => {} } = {}) {
  const fw = new Uint8Array(image);
  const bad = checkImage(fw);
  if (bad) throw new Error(bad);
  if (dfu.layout && dfu.layout.kb > 128) throw new Error(`This NanoVNA reports ${dfu.layout.kb} KB of flash: it isn't a 2.8" NanoVNA-H (an H4?). Nothing was changed.`);
  // 1. Backup: the whole chip. Units that say 64 KB may refuse to read past it; keep what we got.
  let backup, partial = false;
  try { backup = await dfu.read(FLASH, FULL, (d, t) => step('backup', d, t)); }
  catch (e) {
    await dfu.idle().catch(() => {});
    backup = await dfu.read(FLASH, 0x10000, (d, t) => step('backup', d, t)); partial = true;
  }
  await onBackup(backup, partial);
  // 2. Erase, 3. write, 4. verify
  await dfu.erase(fw.length, (d, t) => step('erase', d, t));
  await dfu.write(FLASH, fw, (d, t) => step('write', d, t));
  // (a unit that won't read past 64 KB is checked as far as it will read)
  let back, checked = fw.length;
  try { back = await dfu.read(FLASH, fw.length, (d, t) => step('verify', d, t)); }
  catch (e) {
    if (!partial) throw e;
    await dfu.idle().catch(() => {});
    checked = Math.min(fw.length, backup.length);
    back = await dfu.read(FLASH, checked, (d, t) => step('verify', d, t));
  }
  for (let i = 0; i < checked; i++)
    if (back[i] !== fw[i]) throw new Error(`Verify failed at byte ${i}. Don't switch off: press INSTALL again.`);
  // 5. Start it
  step('start', 1, 1);
  await dfu.leave();
  return { backup, partial, checked };
}

// Put a backup made here (or with dfu-util / STM32CubeProgrammer, 64 or 128 KB) back,
// calibrations and settings included. The only job allowed past FW_MAX.
export async function restore(dfu, image, { step = () => {} } = {}) {
  const b = new Uint8Array(image);
  if (b.length !== FULL && b.length !== 0x10000) throw new Error(`A backup is 64 or 128 KB; that file is ${(b.length / 1024).toFixed(1)} KB. To install firmware, use INSTALL instead.`);
  const bad = checkImage(b.slice(0, Math.min(b.length, FW_MAX)));
  if (bad) throw new Error('That file doesn\'t look like a NanoVNA-H backup. ' + bad);
  if (dfu.layout && dfu.layout.kb > 128) throw new Error(`This NanoVNA reports ${dfu.layout.kb} KB of flash: it isn't a 2.8" NanoVNA-H. Nothing was changed.`);
  // a blank (erased) tail needn't be written
  let len = b.length; while (len > 0 && b[len - 1] === 0xff) len--;
  len = Math.ceil(len / PAGE) * PAGE;
  const pages = len / PAGE;
  for (let p = 0; p < pages; p++) { await dfu.erasePage(FLASH + p * PAGE); step('erase', p + 1, pages); }
  await dfu.idle();
  await dfu.write(FLASH, b.slice(0, len), (d, t) => step('write', d, t));
  let checked = len, back;
  try { back = await dfu.read(FLASH, len, (d, t) => step('verify', d, t)); }
  catch (e) { await dfu.idle().catch(() => {}); checked = Math.min(len, 0x10000); back = await dfu.read(FLASH, checked, (d, t) => step('verify', d, t)); }
  for (let i = 0; i < checked; i++)
    if (back[i] !== b[i]) throw new Error(`Verify failed at byte ${i}. Don't switch off: press RESTORE again.`);
  step('start', 1, 1);
  await dfu.leave();
  return { checked, len };
}
