// Tests dfu.js against a simulated STM32F072 system bootloader (DfuSe, AN3156), strict about states:
// it stalls requests a real one refuses, only programs erased flash, and works on GETSTATUS.
import { DfuSe, install, restore, checkImage, flashLayout, FLASH, FW_MAX, FULL } from './dfu.js';
import { readFileSync } from 'node:fs';

let fails = 0;
const ok = (c, m) => { console.log(`  ${c ? 'ok  ' : 'FAIL'} ${m}`); if (!c) fails++; };

import { Bootloader } from './mock-bootloader.mjs';

const fw = new Uint8Array(readFileSync(process.argv[2]));
console.log(`firmware ${fw.length} bytes`);

console.log('1. Image checks');
ok(checkImage(fw) === null, 'the landscape release passes');
const h4 = fw.slice(); new DataView(h4.buffer).setUint32(0, 0x2000a000, true);
ok(/4" H4/.test(checkImage(h4) || ''), 'an H4-sized stack is refused as an H4 file');
ok(/96 KB/.test(checkImage(new Uint8Array(FW_MAX + 4).fill(0).map((_, i) => i < 8 ? fw[i] : 0)) || ''), 'a file over 96 KB is refused');
ok(checkImage(new Uint8Array(4000).fill(0x41)) !== null, 'a random file is refused');
ok(flashLayout('@Internal Flash  /0x08000000/064*0002Kg').kb === 128 && flashLayout('@Internal Flash  /0x08000000/032*0002Kg').kb === 64, 'the flash size string is read (128 and 64 KB)');

async function run(name, opts) {
  const bl = new Bootloader(opts);
  const before = bl.flash.slice();
  const dfu = new DfuSe(bl);
  const steps = new Set(); let bk = null, partial = null;
  let err = null;
  try {
    await dfu.open();
    await install(dfu, fw, { step: s => steps.add(s), onBackup: (b, p) => { bk = b; partial = p; } });
  } catch (e) { err = e; }
  return { bl, before, dfu, steps, bk, partial, err };
}

console.log('2. Install on a unit that says 128 KB');
{
  const r = await run('128', {});
  ok(!r.err, 'no error' + (r.err ? ': ' + r.err.message : ''));
  ok(r.dfu.xfer === 2048 && r.dfu.alt === 0, 'transfer size from the descriptor, the internal flash alternate');
  ok(r.bk && r.bk.length === FULL && !r.partial && r.bk.every((v, i) => v === r.before[i]), 'backup: all 128 KB, matching what was there');
  ok(r.bl.flash.slice(0, fw.length).every((v, i) => v === fw[i]), 'the firmware is written');
  const pages = Math.ceil(fw.length / 2048);
  ok(r.bl.erased.size === pages && Math.max(...r.bl.erased) === pages - 1, `only the ${pages} pages it needs are erased`);
  ok(r.bl.flash.slice(pages * 2048).every((v, i) => v === r.before[pages * 2048 + i]), 'everything after the firmware (calibrations at 96 KB on) is untouched');
  ok(r.bl.flash.slice(fw.length, pages * 2048).every(v => v === 0xff), 'the rest of the last page is blank');
  ok(r.bl.left, 'it leaves update mode to start the new firmware');
  ok(!r.bl.log.some(l => /STALL|MASS/.test(l)), 'no refused requests, no mass erase' + (r.bl.log.length ? ' (' + r.bl.log.join(', ') + ')' : ''));
  ok(['backup', 'erase', 'write', 'verify', 'start'].every(s => r.steps.has(s)), 'progress for backup, erase, write, verify, start');
}

console.log('3. A unit that says 64 KB (and refuses to read past it)');
{
  const r = await run('64', { pages: 32, readLimit: 0x10000 });
  ok(!r.err, 'installs anyway' + (r.err ? ': ' + r.err.message : ''));
  ok(r.partial && r.bk.length === 0x10000, 'backup falls back to the 64 KB it will read, and says so');
  ok(r.bl.flash.slice(0, fw.length).every((v, i) => v === fw[i]) && r.bl.flash.slice(FW_MAX).every((v, i) => v === r.before[FW_MAX + i]), 'firmware written, calibrations untouched');
}
{
  const r = await run('64b', { pages: 32 });
  ok(!r.err && !r.partial && r.bk.length === FULL, 'a 64 KB unit that reads all 128 KB gets a full backup');
}

console.log('4. Left in an odd state by an earlier attempt');
{
  const r = await run('err', { startState: 10 });
  ok(!r.err && r.bl.flash.slice(0, fw.length).every((v, i) => v === fw[i]), 'starting in dfuERROR: cleared, installs');
  const r2 = await run('dn', { startState: 5 });
  ok(!r2.err && r2.bl.flash.slice(0, fw.length).every((v, i) => v === fw[i]), 'starting in dfuDNLOAD-IDLE: aborted, installs');
}

console.log('5. Refusals change nothing');
{
  const bl = new Bootloader({ pages: 128 }); const before = bl.flash.slice();
  const dfu = new DfuSe(bl); await dfu.open();
  let e = null; try { await install(dfu, fw); } catch (x) { e = x; }
  ok(e && /isn't a 2.8"/.test(e.message) && bl.flash.every((v, i) => v === before[i]), 'a 256 KB unit (an H4) is refused before anything is written');
  const bl2 = new Bootloader(); const b2 = bl2.flash.slice(); const d2 = new DfuSe(bl2); await d2.open();
  e = null; try { await install(d2, h4); } catch (x) { e = x; }
  ok(e && bl2.flash.every((v, i) => v === b2[i]), 'an H4 file is refused before anything is written');
}

console.log('6. A write that fails verification is reported');
{
  const bl = new Bootloader(); const dfu = new DfuSe(bl); await dfu.open();
  const orig = bl.run.bind(bl);
  bl.run = function () { const p = this.pending; orig(); if (p && p.kind === 'write' && p.block === 2 && this.ptr === FLASH + 0x4000) this.flash[0x4000 + 10] ^= 1; };
  let e = null; try { await install(dfu, fw); } catch (x) { e = x; }
  ok(e && /Verify failed at byte 16394/.test(e.message) && !bl.left, 'a bad byte is caught, and it stays in update mode to try again');
}


console.log('7. Restore a backup');
{
  const bl = new Bootloader(); const orig = bl.flash.slice();
  const dfu = new DfuSe(bl); await dfu.open();
  let bk = null; await install(dfu, fw, { onBackup: b => { bk = b; } });
  ok(bl.flash.slice(0, fw.length).every((v, i) => v === fw[i]), 'installed first');
  const bl2 = bl; bl2.left = false; bl2.state = 2;
  const d2 = new DfuSe(bl2); await d2.open();
  let e = null; try { await restore(d2, bk); } catch (x) { e = x; }
  ok(!e && bl2.flash.every((v, i) => v === orig[i]), 'the backup puts back all 128 KB, calibrations included' + (e ? ': ' + e.message : ''));
  e = null; try { await restore(d2, fw); } catch (x) { e = x; }
  ok(e && /64 or 128 KB/.test(e.message), 'a firmware file is refused as a backup');
}

console.log('8. Windows: the browser gives no name for the flash');
{
  const bl = new Bootloader({ noName: true }); const dfu = new DfuSe(bl); await dfu.open();
  ok(dfu.layout && dfu.layout.kb === 128, 'the size is read from the string descriptor instead: 128 KB');
  const bl2 = new Bootloader({ noName: true, pages: 128 }); const d2 = new DfuSe(bl2); await d2.open();
  let e = null; try { await install(d2, fw); } catch (x) { e = x; }
  ok(e && /isn't a 2.8"/.test(e.message), '...so an H4 is still refused there');
}

console.log(`\n${fails ? 'FAILED' : 'ALL PASSED'}: ${fails} failure(s)`);
process.exit(fails ? 1 : 0);
