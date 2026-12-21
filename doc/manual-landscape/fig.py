#!/usr/bin/env python3
"""Figures for the landscape manual: plain screens at 3x, and annotated screens with callouts."""
import os
from PIL import Image, ImageDraw, ImageFont

SH = '/home/claude/manual/shots/'
OUT = '/home/claude/manual/img/'
os.makedirs(OUT, exist_ok=True)
F = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
FB = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
S = 3                      # screen scale
YEL = (255, 196, 0)


def screen(name, scale=S):
    im = Image.open(SH + name + '.png').convert('RGB')
    return im.resize((im.width * scale, im.height * scale), Image.NEAREST)


def plain(name, out=None):
    im = screen(name)
    b = Image.new('RGB', (im.width + 4, im.height + 4), (40, 40, 40))
    b.paste(im, (2, 2))
    b.save(OUT + (out or name) + '.png')


def callouts(name, out, items, margin=560):
    """items: (x, y, text, side) in 320x240 screen pixels; side 'l' or 'r'."""
    im = screen(name)
    W = im.width + 2 * margin
    H = im.height + 40
    c = Image.new('RGB', (W, H), 'white')
    c.paste(im, (margin, 20))
    d = ImageDraw.Draw(c)
    d.rectangle((margin - 2, 18, margin + im.width + 1, 20 + im.height + 1), outline=(40, 40, 40), width=2)
    f = ImageFont.truetype(F, 30)
    fb = ImageFont.truetype(FB, 30)
    # spread labels on each side so they don't overlap
    for side in 'lr':
        its = sorted([i for i in items if i[3] == side], key=lambda i: i[1])
        ys = []
        for x, y, t, s in its:
            ty = 20 + y * S
            if ys and ty < ys[-1] + 74:
                ty = ys[-1] + 74
            ys.append(ty)
        # keep the block on the canvas: cap the last label, then push earlier ones up
        if ys:
            ys[-1] = min(ys[-1], H - 40)
            for k in range(len(ys) - 2, -1, -1):
                ys[k] = min(ys[k], ys[k + 1] - 74)
            ys = [max(30, v) for v in ys]
        for (x, y, t, s), ty in zip(its, ys):
            px, py = margin + x * S, 20 + y * S
            lines = t.split('\n')
            tw = max(d.textlength(l, font=fb if k == 0 else f) for k, l in enumerate(lines))
            if side == 'l':
                ex = margin - 24
                tx = ex - 14 - tw
            else:
                ex = margin + im.width + 24
                tx = ex + 14
            d.line((px, py, ex, ty), fill=YEL, width=5)
            d.line((px, py, ex, ty), fill=(30, 30, 30), width=2)
            d.ellipse((px - 9, py - 9, px + 9, py + 9), fill=YEL, outline=(30, 30, 30), width=3)
            for k, l in enumerate(lines):
                fl = fb if k == 0 else f
                lx = tx if side == 'r' else ex - 14 - d.textlength(l, font=fl)
                d.text((lx, ty - 18 + k * 36), l, font=fl, fill=(20, 20, 20))
    c.save(OUT + out + '.png')


def row(names, out, gap=30, scale=S):
    ims = [screen(n, scale) for n in names]
    W = sum(i.width + 4 for i in ims) + gap * (len(ims) - 1)
    H = max(i.height for i in ims) + 4
    c = Image.new('RGB', (W, H), 'white')
    x = 0
    for i in ims:
        ImageDraw.Draw(c).rectangle((x, 0, x + i.width + 3, i.height + 3), fill=(40, 40, 40))
        c.paste(i, (x + 2, 2))
        x += i.width + 4 + gap
    c.save(OUT + out + '.png')


if __name__ == '__main__':
    callouts('check_20m', 'fig-check', [
        (60, 44, 'SWR at your target\nbig, in colour', 'l'),
        (40, 150, 'Trim hint\nSHORTEN, LENGTHEN, ON TARGET', 'l'),
        (40, 220, 'BAND− / BAND+\nnext band down or up', 'l'),
        (275, 9, 'Band, battery', 'r'),
        (290, 30, 'Verdict and squares', 'r'),
        (300, 87, 'Best SWR and where', 'r'),
        (300, 101, 'Impedance at the target', 'r'),
        (300, 115, 'TARGET: tap to type', 'r'),
        (300, 129, 'MODE: tap or push', 'r'),
        (255, 158, 'SWR across the band\nwhite line = target', 'r'),
        (200, 220, 'BANDS: the band list', 'r'),
        (280, 222, 'MENU: main menu', 'r'),
    ])
    callouts('tune', 'fig-tune', [
        (60, 38, 'SWR right now', 'l'),
        (60, 110, 'Frequency\ntap to type', 'l'),
        (30, 139, 'STEP: tap to change', 'l'),
        (80, 172, 'Meter, 1 to 3+\nwhite tick = best', 'l'),
        (40, 220, 'STEP key', 'l'),
        (290, 24, 'Best since you\nchanged frequency', 'r'),
        (285, 100, 'CHECK: Antenna Check\nat this frequency', 'r'),
        (300, 152, 'Impedance', 'r'),
        (160, 222, '− and +: one step', 'r'),
        (280, 222, 'MENU', 'r'),
    ])
    callouts('cal_open', 'fig-cal', [
        (60, 32, 'Step number', 'l'),
        (40, 68, 'The part to fit now', 'l'),
        (60, 118, 'Where and how', 'l'),
        (225, 38, 'Parts list\nnow, done', 'r'),
        (225, 118, 'THRU: optional\n4th step', 'r'),
        (200, 222, 'MEASURE\n(or push the jog)', 'r'),
        (280, 222, 'BACK', 'r'),
    ])
    callouts('thru_flex_dropout', 'fig-flex', [
        (60, 38, 'Loss now, in dB', 'l'),
        (60, 90, 'Frequency: tap or jog', 'l'),
        (60, 104, 'Worst drop since RESET', 'l'),
        (60, 118, 'Loss range so far', 'l'),
        (100, 150, 'Strip: newest on the right', 'l'),
        (290, 38, 'Verdict', 'r'),
        (290, 62, 'What it means', 'r'),
        (40, 222, 'RESET', 'l'),
        (120, 222, 'FREQ: type it', 'r'),
        (200, 222, 'SWEEP: loss across a range', 'r'),
        (280, 222, 'MENU', 'r'),
    ])
    for n in ['menu', 'menu_thru', 'bands', 'custom_bands_set', 'keypad_tune', 'custom_keep_pad', 'custom_replace',
              'keypad_move_custom', 'cal_setup_s21', 'cal_thru', 'cal_done_thru', 'cal_wrong_part', 'check_mode_cw',
              'check_on_target', 'check_high_no_dip', 'check_no_load', 'uncal_check', 'uncal_tune', 'uncal_chart',
              'tune_check_armed', 'chart', 'smith', 'hf_overview', 'hf_marker_15m', 'hf_no_cal', 'cable_start', 'cable_2ft',
              'cable_short', 'coax_length', 'coax_open', 'coax_result', 'thru_flex_steady', 'thru_flex_nosignal',
              'thru_sweep_filter', 'thru_nocal', 'choke', 'choke_open', 'menu_scrolled', 'menu_link', 'about',
              'custom_check', 'check_20m', 'tune', 'keypad_target']:
        plain(n)
    row(['check_20m', 'check_mode_cw', 'check_on_target'], 'row-trim', scale=2)
    row(['thru_flex_steady', 'thru_flex_dropout', 'thru_flex_nosignal'], 'row-flex', scale=2)
    row(['uncal_check', 'uncal_chart'], 'row-uncal', scale=2)
    import segno
    segno.make('https://github.com/Slushy90/NanoVNA-DipStick/releases', error='m').save(OUT + 'qr-releases.png', scale=10, border=2)
    segno.make('https://github.com/HamRadioDude/NanoVNA-DipStick', error='m').save(OUT + 'qr-dude.png', scale=10, border=2)
    segno.make('https://slushy90.github.io/NanoVNA-DipStick/', error='m').save(OUT + 'qr-capture.png', scale=10, border=2)
    print('ok')
