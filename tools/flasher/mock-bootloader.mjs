// A simulated STM32F072 system bootloader (DfuSe) behind a WebUSB-shaped device, for the tests
import { FLASH, FULL } from './dfu.js';
export class Bootloader {
  constructor({ pages = 64, readLimit = FULL, xfer = 2048, startState = 2, noName = false } = {}) {
    this.flash = new Uint8Array(FULL);
    for (let i = 0; i < FULL; i++) this.flash[i] = (i * 7 + 3) & 255;    // old firmware + calibrations
    new DataView(this.flash.buffer).setUint32(0, 0x20004000, true);        // with a real start: stack top,
    new DataView(this.flash.buffer).setUint32(4, 0x080000c1, true);        // reset address
    this.state = startState; this.status = 0; this.ptr = FLASH; this.pending = null;
    this.readLimit = readLimit; this.xfer = xfer; this.opened = false; this.left = false; this.log = [];
    this.erased = new Set();
    const name = `@Internal Flash  /0x08000000/${String(pages).padStart(3, '0')}*0002Kg`;
    this.configuration = { interfaces: [{ interfaceNumber: 0, alternates: [
      { alternateSetting: 0, interfaceClass: 0xfe, interfaceSubclass: 1, interfaceName: noName ? null : name, realName: name },
      { alternateSetting: 1, interfaceClass: 0xfe, interfaceSubclass: 1, interfaceName: '@Option Bytes  /0x1FFFF800/01*016 e' }] }] };
  }
  async open() { this.opened = true; }
  async close() { this.opened = false; }
  async selectConfiguration() {}
  async claimInterface() {}
  async selectAlternateInterface(i, a) { this.alt = a; }
  stall(why) { this.log.push('STALL ' + why); this.state = 10; return { status: 'stall' }; }
  async controlTransferIn(setup, len) {
    if (this.left) throw new Error('device gone');
    if (setup.requestType === 'standard' && (setup.value >> 8) === 3) {   // string descriptor
      const t = this.configuration.interfaces[0].alternates[0].realName || '';
      const d = new Uint8Array(2 + 2 * t.length); d[0] = d.length; d[1] = 3;
      for (let k = 0; k < t.length; k++) d[2 + 2 * k] = t.charCodeAt(k);
      return { status: 'ok', data: new DataView(d.buffer) };
    }
    if (setup.requestType === 'standard') {
      // config descriptor: config(9) + interface(9) + DFU functional(9)
      const d = new Uint8Array([9, 2, 27, 0, 1, 1, 0, 0x80, 50, 9, 4, 0, 0, 0, 0xfe, 1, 2, 4,
        9, 0x21, 0x0b, 255, 0, this.xfer & 255, this.xfer >> 8, 0x1a, 1]);
      return { status: 'ok', data: new DataView(d.buffer) };
    }
    if (setup.request === 3) {                              // GETSTATUS: does the pending work
      let poll = 0;
      if (this.state === 3 || this.state === 4) {
        if (this.state === 3 && this.pending) { this.state = 4; poll = 5; }
        else { this.run(); }
      }
      const d = new Uint8Array([this.status, poll, 0, 0, this.state, 0]);
      return { status: 'ok', data: new DataView(d.buffer) };
    }
    if (setup.request === 2) {                              // UPLOAD
      if (this.state !== 2 && this.state !== 9) return this.stall('upload in state ' + this.state);
      if (setup.value < 2) return this.stall('upload command block');
      const a = this.ptr + (setup.value - 2) * this.xfer - FLASH;
      if (a + len > this.readLimit) return this.stall('read past limit');
      this.state = 9;
      return { status: 'ok', data: new DataView(this.flash.slice(a, a + len).buffer) };
    }
    return this.stall('in ' + setup.request);
  }
  run() {
    const p = this.pending; this.pending = null;
    if (!p) { this.state = 5; return; }
    if (p.kind === 'ptr') this.ptr = p.addr;
    else if (p.kind === 'erase') {
      const a = p.addr - FLASH;
      if (a % 2048) { this.status = 0x0a; this.state = 10; return; }
      this.flash.fill(0xff, a, a + 2048); this.erased.add(a / 2048);
    } else if (p.kind === 'write') {
      const a = this.ptr + (p.block - 2) * this.xfer - FLASH;
      for (let i = 0; i < p.data.length; i++) {
        if (this.flash[a + i] !== 0xff && p.data[i] !== this.flash[a + i]) { this.status = 0x03; this.state = 10; return; } // not erased
        this.flash[a + i] = p.data[i];
      }
    } else if (p.kind === 'leave') { this.left = true; this.state = 8; return; }
    this.state = 5;
  }
  async controlTransferOut(setup, data) {
    if (this.left) throw new Error('device gone');
    const d = new Uint8Array(data.buffer ? data.buffer.slice(data.byteOffset || 0, (data.byteOffset || 0) + data.byteLength) : data);
    if (setup.request === 6) { if (this.state === 10) return this.stall('abort in error'); this.state = 2; this.pending = null; return { status: 'ok' }; }
    if (setup.request === 4) { this.status = 0; this.state = 2; return { status: 'ok' }; }
    if (setup.request === 1) {                              // DNLOAD
      if (this.state !== 2 && this.state !== 5) return this.stall('dnload in state ' + this.state);
      if (d.length === 0) { this.pending = { kind: 'leave' }; this.state = 3; return { status: 'ok' }; }
      if (setup.value === 0) {
        if (d[0] === 0x21 && d.length === 5) this.pending = { kind: 'ptr', addr: new DataView(d.buffer).getUint32(1, true) };
        else if (d[0] === 0x41 && d.length === 5) this.pending = { kind: 'erase', addr: new DataView(d.buffer).getUint32(1, true) };
        else if (d[0] === 0x41 && d.length === 1) { this.log.push('MASS ERASE'); this.pending = { kind: 'erase', addr: 0 }; }
        else return this.stall('bad command');
      } else if (setup.value >= 2) this.pending = { kind: 'write', block: setup.value, data: d };
      else return this.stall('block 1');
      this.state = 3; return { status: 'ok' };
    }
    return this.stall('out ' + setup.request);
  }
}

