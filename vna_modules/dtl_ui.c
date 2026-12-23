/*
 * DipStick Lite: the 2.8" NanoVNA-H (STM32F072, 16 KB RAM, 320x240).
 *
 * Portrait (ports on top, like the H4), drawn straight to the screen with the
 * stock LCD code and fonts:
 * the H has no RAM to spare for the H4's display list. Antenna Check, Tune
 * Mode, SWR chart, Cable Check and the calibration wizard, using the same
 * analyzer (dt_analyzer.c) as the H4 build.
 *
 * Included from ui.c, so it uses ui.c's button and touch helpers.
 * GPL v3 or later, like the rest of the firmware.
 */

// Settings kept in the config's spare bytes (same places as the H4 build)
#define L_CFG_FLAGS  config._reserved[1]
#define L_CFG_BAND   config._reserved[2]   // last band used + 1 (0 = none); bit5 power-on menu; bit7 ITU with FLAGS 0x04
#define L_CFG_COAX   config._reserved[0]   // Cable Check coax type (the H4 keeps its theme here; Lite has none)
#define L_FLAG_ROT_ALT 0x01                // the other portrait orientation
#define L_FLAG_JOG_REV 0x02                // jog direction reversed
#define L_FLAG_ITU0    0x04                // ITU region bit 0 (shared with H4)
#define L_FLAG_METRES  0x20
#define L_BAND_ITU1    0x80
#define L_BAND_PWR_MENU 0x20               // power on to the menu, not the last band (free on Lite: the H4 keeps custom VF bits here)

// Portrait: the panel is turned a quarter turn (MADCTL), so the screen is
// LCD_HEIGHT wide and LCD_WIDTH tall. Same rotation values as the H4 build.
void lcd_set_rotation(uint8_t r);
#ifdef DT_LITE_LANDSCAPE
// Landscape build (make TARGET=F072 LANDSCAPE=1): the panel's own way round,
// LCD_WIDTH wide and LCD_HEIGHT tall. The ALT flag turns it upside down.
#define L_ROT_PORTRAIT      0
#define L_ROT_PORTRAIT_ALT  2
#else
#define L_ROT_PORTRAIT      3
#define L_ROT_PORTRAIT_ALT  1
#endif
#ifdef DT_LITE_LANDSCAPE
#define L_W        LCD_WIDTH               // 320
#define L_H        LCD_HEIGHT              // 240
#else
#define L_W        LCD_HEIGHT              // 240
#define L_H        LCD_WIDTH               // 320
#endif
#define L_BAR_H    18                      // title bar
#define L_KEYS_Y   (L_H - 40)              // soft keys (280 portrait, 200 landscape)
#define L_KEYS_H   (L_H - L_KEYS_Y)
#ifdef DT_LITE_LANDSCAPE
#define L_ROW_H    28                      // list rows: 6 fit, with a strip for MORE BELOW
#else
#define L_ROW_H    30                      // list rows
#endif
#define L_ROWS     ((L_KEYS_Y - L_BAR_H) / L_ROW_H)

// Colours (RGB565)
#define C_BG     RGB565(0, 0, 0)
#define C_TEXT   RGB565(255, 255, 255)
#define C_MUTED  RGB565(205, 205, 205)
#define C_LINE   RGB565(70, 70, 70)
#define C_ACCENT RGB565(255, 200, 0)
#define C_GOOD   RGB565(40, 220, 90)
#define C_WARN   RGB565(255, 140, 0)
#define C_BAD    RGB565(255, 60, 60)
#define C_KEY    RGB565(40, 40, 40)

enum { LV_MENU, LV_CHECK, LV_BANDS, LV_TUNE, LV_CHART, LV_CABLE, LV_COAX, LV_CAL_SETUP, LV_CAL_STEP, LV_CAL_DONE, LV_ABOUT, LV_HF, LV_SMITH, LV_KEYPAD, LV_SETTINGS, LV_THRU };
// PC link: USB or the board's serial pins, the stock CONNECTION setting. A unit
// that had it on SERIAL before DipStick went in answers nothing over USB, and
// the stock menu that changes it is gone (issue #20), so the menu lists it.
#ifdef DT_LITE_SMITH   // experimental: a Smith chart, in the flash freed by leaving SD card support out
#define LM_SMITH_E LM_SMITH,
#define LM_SMITH_S "Smith Chart",
#else
#define LM_SMITH (-1)
#define LM_SMITH_E
#define LM_SMITH_S
#endif
// One table for both lists: the main menu is the entries up to Settings, and
// the Settings list is the ones after it (LM_GEN on), as on the H4 (issue #97)
#ifdef DT_LITE_LANDSCAPE
// S21 (landscape build): an optional THRU step in Calibrate, and Thru Check
#define L_THRU      1
#define LM_THRU_E   LM_THRU,
#define LM_THRU_S   "Thru Check",
#define L_CAL_STEPS 4
#else
#define LM_THRU_E
#define LM_THRU_S
#define L_CAL_STEPS 3
#endif
enum { LM_CHECK, LM_TUNE, LM_CHART, LM_SMITH_E LM_HF, LM_CABLE, LM_COAX, LM_THRU_E LM_CAL, LM_SET, LM_GEN, LM_ROT, LM_JOG, LM_PWR, LM_ITU, LM_LINK, LM_TOUCH, LM_DFU, LM_ABOUT, LM_COUNT };
#define LM_MAIN_N  LM_GEN                  // entries on the main menu
#define LM_SET_N   (LM_COUNT - LM_GEN)     // entries under Settings
static const char *const l_menu[LM_COUNT] = {
  "Antenna Check", "Tune Mode", "SWR Chart", LM_SMITH_S "HF Overview", "Cable Check", "Coax Test", LM_THRU_S "Calibrate", "Settings", "Generator", "Screen", "Jog", "Power on", "ITU region", "PC link", "Touch cal", "Firmware", "About"
};

// ITU region, coded as on the H4: 0 or 1 = Region 2, 2 = Region 1, 3 = Region 3
static int l_itu_load(void) {
  int c = ((L_CFG_FLAGS & L_FLAG_ITU0) ? 1 : 0) | ((L_CFG_BAND & L_BAND_ITU1) ? 2 : 0);
  return c == 2 ? DT_ITU_R1 : c == 3 ? DT_ITU_R3 : DT_ITU_R2;
}
static void l_itu_store(int r) {
  L_CFG_FLAGS &= (uint8_t)~L_FLAG_ITU0;
  L_CFG_BAND &= (uint8_t)~L_BAND_ITU1;
  if (r == DT_ITU_R1) L_CFG_BAND |= L_BAND_ITU1;
  else if (r == DT_ITU_R3) { L_CFG_BAND |= L_BAND_ITU1; L_CFG_FLAGS |= L_FLAG_ITU0; }
}

typedef struct { const char *name; freq_t lo, hi; uint8_t slot; } l_calrange_t;
static const l_calrange_t l_cal_ranges[] = {
  {"HF ALL",       1500000,   31000000, 0},
  {"VHF/UHF",     45000000,  475000000, 1},
  {"LoRa/33cm",  800000000, 1000000000, 2},
  {"ADS-B/23cm", 940000000, 1300000000, 3},   // 978 and 1090 (chevybowtie, pull request #104), and 23cm (issue #281)
};
#define L_CAL_PRESETS 4
// Custom range: one more Calibrate row and one more band, kept in the last calibration slot with
// DT_CAL_CUSTOM in _reserved. The slot holds its edges even before it is calibrated (no APPLY then).
#define L_CAL_ROWS    (L_CAL_PRESETS + 1)
#define L_CUSTOM_SLOT (SAVEAREA_MAX - 1)
static freq_t l_cal_lo(int r) { return r < L_CAL_PRESETS ? l_cal_ranges[r].lo : dt_custom_lo; }
static freq_t l_cal_hi(int r) { return r < L_CAL_PRESETS ? l_cal_ranges[r].hi : dt_custom_hi; }
static const uint8_t l_cal_type[L_CAL_STEPS] = {CAL_OPEN, CAL_SHORT, CAL_LOAD
#ifdef L_THRU
  , CAL_THRU
#endif
};
static const char *const l_cal_part[L_CAL_STEPS] = {"OPEN", "SHORT", "LOAD"
#ifdef L_THRU
  , "THRU"
#endif
};

static const struct { const char *name; float vf; } l_coax[] = {
  {"RG-58", 0.66f}, {"RG-8X", 0.78f}, {"RG-213", 0.66f}, {"LMR-240", 0.84f}, {"LMR-400", 0.85f},
  {"RG-174", 0.66f}, {"RG-316", 0.69f}, {"RG-6", 0.85f}, {"RG-59", 0.66f},
};
#define L_COAX_COUNT ((int)(sizeof l_coax / sizeof l_coax[0]))

#define L_TH_N     136                     // Thru Check FLEX: readings on the strip, 2 pixels each
#define L_KP_THRU  4                       // number pad opened from Thru Check
#define L_KP_LEN   9                       // digits and one point in the number pad
static const freq_t l_tune_steps[] = {1000, 10000, 100000, 1000000};
#define L_TUNE_STEPS 4

static struct {
  bool active, dirty, have, live;       // dirty: draw it all; live: only what a sweep changed
  uint8_t mode, dfu_armed;
  uint8_t view, sel, top;
  uint8_t cal_range, cal_step, cal_warn, cal_bad;
  uint8_t tune_step, cab_done, saved_coax, about_taps, hf_ok;
#ifdef DT_LITE_LANDSCAPE
  uint8_t tune_chk;                      // Tune Mode CHECK tapped once: a second tap moves the Custom range
#endif
  // Coax Test: step 0 length, 1 open, 2 short, 3 results
  uint8_t cx_step, cx_lstep, cx_err;
  int16_t cx_len10;                      // real length in tenths of a foot or metre, 0 = not given
  float cx_z0;
  dt_cable_t cx;
  int16_t marker;                        // SWR chart marker point
  freq_t tune_f;
  float tune_swr, tune_r, tune_x, tune_best;
  dt_result_t res;
  dt_cable_t cab;
  // Number pad (issue #68): the TARGET in Antenna Check, or the frequency in Tune Mode
  char kp[L_KP_LEN + 1];
  uint8_t kp_target;                     // 1: opened from Antenna Check, to type the TARGET; 2, 3: the custom range's start, end
  uint8_t kp_armed;                      // custom range: the last slot holds another calibration, press again to replace it
  freq_t kp_lo;                          // custom range: the start typed
#ifdef DT_LITE_LANDSCAPE
  uint8_t kp_ret;                        // custom range: the screen to show it on (Antenna Check, SWR or Smith chart)
#endif
  const char *kp_err;
#ifdef L_THRU
  // Thru Check: FLEX (one frequency, fast, held best and worst) or SWEEP (loss across a range)
  uint8_t th_sweep, th_n, th_head, th_sc, th_full;   // th_sweep: 0 FLEX, 1 SWEEP, 2 CHOKE
  int8_t th_slot;                        // SWEEP: the calibration slot (with a THRU) swept
  freq_t th_f;                           // FLEX: the frequency
  float th_loss, th_min, th_max, th_base;
  uint8_t th_hist[L_TH_N];               // FLEX: worst loss of each reading, in eighths of a dB
#endif
} L;

bool dt_ui_active(void) { return L.active; }
// Wait until nothing touches the screen
static void l_touch_wait_up(void) { while (touch_check() != EVT_TOUCH_NONE) chThdSleepMilliseconds(10); }
// After a tap has been handled. A console command waiting for this thread ends the wait: with a
// touch sent over USB, the `release` that lifts it may be queued behind that command (issue #93).
// It also gives up after 2 seconds, so a panel that reads pressed for good cannot freeze the
// screen (suggested by Specter242, pull request #37). A touch that is still down does nothing.
static void l_touch_wait_up_or_cmd(void) {
  for (int t = 0; t < 200 && touch_check() != EVT_TOUCH_NONE && !dt_console_waiting(); t++) chThdSleepMilliseconds(10);
}

static void l_rotate(void) { lcd_set_rotation((L_CFG_FLAGS & L_FLAG_ROT_ALT) ? L_ROT_PORTRAIT_ALT : L_ROT_PORTRAIT); }

#include "dtl_fonts.h"   // Lite's subset of the H4 fonts (tools/dtlfont.py)

//------------------------------------------------------------------------------
// Drawing helpers. Text uses the H4's smooth fonts (Atkinson Hyperlegible, see
// dt_fonts.h): small for size 1, big for 2 to 4, huge digits for size 5.
// There's no screen buffer on the H, so each string is drawn on its own
// background into the stock spi_buffer a few rows at a time and sent to the
// screen: no extra RAM, and it paints its own background (no flicker).
//------------------------------------------------------------------------------
static void l_fill(int x, int y, int w, int h, pixel_t c) { background_color = c; lcd_fill(x, y, w, h); }

static const dt_glyph_t *l_glyph(const dt_font_t *f, uint8_t ch) {
  if (ch < f->first || ch > f->last) return NULL;
  return &f->g[ch - f->first];
}
// The rows a font's printable characters use: y in l_text is the top of these,
// so a size keeps about the height the stock font had (12, 20, 50 px)
typedef struct { int8_t top, h; } l_box_t;
static l_box_t l_font_box(const dt_font_t *f) {
  static const dt_font_t *cf[3];                 // worked out once per font
  static l_box_t cb[3];
  for (int i = 0; i < 3; i++) if (cf[i] == f) return cb[i];
  int top = 127, bot = -127;
  for (int ch = 0x21; ch <= 0x7e && ch <= f->last; ch++) {
    const dt_glyph_t *g = l_glyph(f, ch);
    if (!g || !g->w) continue;
    if (g->yo < top) top = g->yo;
    if (g->yo + g->h > bot) bot = g->yo + g->h;
  }
  l_box_t r = {(int8_t)top, (int8_t)(bot - top)};
  for (int i = 0; i < 3; i++) if (!cf[i]) { cf[i] = f; cb[i] = r; break; }
  return r;
}
// A string ends at '\0' or '\n' (l_lines draws one line per '\n')
#define L_END(c) ((c) == 0 || (c) == '\n')
static const dt_font_t *l_font(int size, const char *s) {
  if (size < 2) return &dt_font_smallb;        // bold: thin 11px text is hard to read on the 2.8" screen
  if (size < 5) return &dt_font_big;
  for (const char *p = s; !L_END(*p); p++) {     // huge has digits, '.', '-', H, I only
    const dt_glyph_t *g = l_glyph(&dt_font_huge, (uint8_t)*p);
    if (*p != ' ' && (!g || !g->w)) return &dt_font_big;
  }
  return &dt_font_huge;
}
static int l_font_h(int size) {
  static int8_t h[3];
  int i = size < 2 ? 0 : size < 5 ? 1 : 2;
  if (!h[i]) h[i] = l_font_box(i == 0 ? &dt_font_smallb : i == 1 ? &dt_font_big : &dt_font_huge).h;
  return h[i];
}
#ifndef L_MISSING
#define L_MISSING(f, c) do {} while (0)     // the simulator records characters a font lacks
#endif
static int l_width_f(const dt_font_t *f, const char *s) {
  int w = 0;
  // A string of nothing but missing characters is 0 wide and l_text returns
  // before drawing, so the check has to be here too
  for (; !L_END(*s); s++) { const dt_glyph_t *g = l_glyph(f, (uint8_t)*s); if (g) w += g->adv; if (!g || !g->adv) L_MISSING(f, *s); }
  return w;
}
#ifndef L_COUNT
#define L_COUNT(n) do {} while (0)          // the simulator counts decoded pixels here
#endif
#define L_SWAP(v) ((uint16_t)(((v) >> 8) | ((v) << 8)))
#define L_RLE_KEEP 16                         // run-length decoders kept between strips
// Text at x (align: 0 left, 1 centre, 2 right), y = top of the letters
DT_HOT static int l_text(int x, int y, int align, int size, pixel_t fg, pixel_t bg, const char *s) {
  const dt_font_t *f = l_font(size, s);
  l_box_t bx = l_font_box(f);
  int w = l_width_f(f, s);
  if (align == 1) x -= w / 2; else if (align == 2) x -= w;
  if (w <= 0) return 0;
  if (x < 0) x = 0;
  if (x >= L_W) return 0;
  if (x + w > L_W) w = L_W - x;
  if (w <= 0 || w > SPI_BUFFER_SIZE) return 0;
  // 16 shades from the background to the text colour (kept for the last pair:
  // most text on a screen shares its colours)
  static pixel_t ramp[16], r_fg = 1, r_bg = 1;
  if (fg != r_fg || bg != r_bg) {
    uint16_t F = L_SWAP(fg), B = L_SWAP(bg);
    for (int a = 0; a < 16; a++) {
      int r = ((F >> 11) * a + (B >> 11) * (15 - a) + 7) / 15;
      int g = (((F >> 5) & 63) * a + ((B >> 5) & 63) * (15 - a) + 7) / 15;
      int b = ((F & 31) * a + (B & 31) * (15 - a) + 7) / 15;
      ramp[a] = L_SWAP((uint16_t)(r << 11 | g << 5 | b));
    }
    r_fg = fg; r_bg = bg;
  }
  // Run-length fonts can't jump to a row: each character's decoder (byte,
  // pixel) carries on from where the last strip stopped
  uint16_t rle_i[L_RLE_KEEP], rle_pos[L_RLE_KEEP];
  if (f->rle) for (int k = 0; k < L_RLE_KEEP; k++) rle_i[k] = rle_pos[k] = 0;
  int rows = SPI_BUFFER_SIZE / w;
  for (int r0 = 0; r0 < bx.h; r0 += rows) {
    int rh = bx.h - r0 < rows ? bx.h - r0 : rows;
    pixel_t *buf = spi_buffer;
    for (int i = 0; i < w * rh; i++) buf[i] = bg;
    int gx = 0, k = 0;
    for (const char *p = s; !L_END(*p); p++, k++) {
      const dt_glyph_t *g = l_glyph(f, (uint8_t)*p);
      if (!g || !g->adv) { L_MISSING(f, *p); if (!g) continue; }
      // glyph rows that fall in this strip: strip row r is glyph row (bx.top + r0 + r - yo)
      int gr0 = bx.top + r0 - g->yo, gr1 = gr0 + rh;
      if (gr0 < 0) gr0 = 0;
      if (gr1 > g->h) gr1 = g->h;
      if (g->w && gr0 < gr1) {
        const uint8_t *d = f->bits + g->off;
        int ox = gx + g->xo, oy = g->yo - bx.top - r0, gw = g->w;
        if (!f->rle) {
          // 2 pixels a byte: start straight at the first row in the strip
          for (int row = gr0; row < gr1; row++) {
            if ((unsigned)(oy + row) >= (unsigned)rh) continue;
            pixel_t *line = buf + (oy + row) * w + ox;
            int pos = row * gw;
            L_COUNT(gw);
            for (int col = 0; col < gw; col++, pos++) {
              int a = (pos & 1) ? (d[pos >> 1] & 15) : (d[pos >> 1] >> 4);
              if (a && (unsigned)(ox + col) < (unsigned)w) line[col] = ramp[a];
            }
          }
        } else {
          // Runs: byte = shade << 4 | (length - 1). Walk them in order, keeping
          // row and column as we go (the H's chip has no divide instruction)
          bool keep = k < L_RLE_KEEP;
          int i = keep ? rle_i[k] : 0, pos = keep ? rle_pos[k] : 0, end = gr1 * gw;
          int row = pos / gw, col = pos - row * gw, si = -1, sp = 0;
          pixel_t *line = buf + (oy + row) * w + ox;
          while (pos < end) {
            uint8_t v = d[i];
            int a = v >> 4, n = (v & 15) + 1;
            if (pos + n > end) { si = i; sp = pos; }   // runs on into the next strip: start there again
            i++; pos += n;
            L_COUNT(n);
            while (n--) {
              if (a && row >= gr0 && (unsigned)(ox + col) < (unsigned)w && (unsigned)(oy + row) < (unsigned)rh)
                line[col] = ramp[a];
              if (++col == gw) { col = 0; row++; line += w; }
            }
          }
          if (keep) { rle_i[k] = si >= 0 ? si : i; rle_pos[k] = si >= 0 ? sp : pos; }
        }
      }
      gx += g->adv;
    }
    lcd_bulk(x, y + r0, w, rh);
  }
  return w;
}
// Lines of text, one per '\n', each step pixels below the last
static void l_lines(int x, int y, int size, pixel_t fg, int step, const char *s) {
  for (;;) {
    l_text(x, y, 0, size, fg, C_BG, s);
    while (!L_END(*s)) s++;
    if (!*s++) return;
    y += step;
  }
}
static void l_hline(int y, pixel_t c) { l_fill(0, y, L_W, 1, c); }
// True while redrawing after a sweep: the screen is not cleared first, values are
// redrawn in place (text paints its own background), so nothing blinks
static bool l_live;
// Text in a fixed-width field: the text, then the rest of the field cleared,
// so a shorter new value leaves nothing of the old one behind
static void l_textf(int x, int y, int align, int size, pixel_t fg, pixel_t bg, int fw, const char *s) {
  int w = l_text(x, y, align, size, fg, bg, s), h = l_font_h(size);
  int x0 = align == 1 ? x - fw / 2 : align == 2 ? x - fw : x;
  int tx = align == 1 ? x - w / 2 : align == 2 ? x - w : x;
  // "HIGH" has no huge letters and is drawn in the big font, which is shorter: clear what a huge
  // number left under it (the lower half of the old digits stayed on screen, issue #210)
  int th = l_font_box(l_font(size, s)).h;
  if (th < h && w > 0) l_fill(tx, y + th, w < fw ? w : fw, h - th, bg);
  if (w >= fw) return;
  if (tx > x0) l_fill(x0, y, tx - x0, h, bg);
  if (tx + w < x0 + fw) l_fill(tx + w, y, x0 + fw - tx - w, h, bg);
}

#ifndef ARG_F
#define ARG_F(x) (x)
#endif

static void l_fmt_mhz(char *b, int n, freq_t f) { plot_printf(b, n, "%.3f MHz", ARG_F((float)f / 1e6f)); }

// Battery, at the right end of the title bar: percent from the cell voltage, on the
// same scale as the H4 build (3.2 V = 0 %, 4.1 V = 100 %), white on red at 10 % or
// less. Nothing is drawn on boards that cannot measure it (older NanoVNA-H boards
// without diode D2: adc_vbat_read() gives -1). The reading is cached for 5 s.
static int16_t l_bat_pct = -1;               // percent in the title bar now (-1: none)
static int     l_bat_w;                      // width kept for it (0: none)
static void l_battery(void) {
  int v = adc_vbat_read(), p = -1;
  if (v > 0) { p = (v - 3200) * 100 / 900; if (p < 0) p = 0; if (p > 100) p = 100; }
  if (l_live && p == l_bat_pct) return;      // after a sweep: redraw only when it changed
  l_bat_pct = p;
  l_bat_w = p < 0 ? 0 : l_width_f(&dt_font_smallb, "100%");
  if (p < 0) return;
  char b[6];
  plot_printf(b, sizeof b, "%d%c", p, '%');
  l_textf(L_W - 4, 4, 2, 1, p <= 10 ? C_TEXT : C_BG, p <= 10 ? C_BAD : C_ACCENT, l_bat_w, b);
}

static void l_title(const char *t, const char *right) {
  if (!l_live) {
    l_fill(0, 0, L_W, L_BAR_H, C_ACCENT);
    l_text(4, 4, 0, 1, C_BG, C_ACCENT, "DT");
    l_text(24, 4, 0, 1, C_BG, C_ACCENT, t);
  }
  l_battery();
  if (!l_live && right) l_text(L_W - 4 - (l_bat_w ? l_bat_w + 6 : 0), 4, 2, 1, C_BG, C_ACCENT, right);
}

#ifndef L_KEYS_HOOK
#define L_KEYS_HOOK(k) do {} while (0)      // the simulator notes the key labels here
#endif
// The four soft keys. The first is the way out (MENU to the main menu, BACK one step back); the
// last is the screen's main action and is drawn in the accent colour, unless main is false.
// Landscape: on lists the DOWN key sits left of UP. Only where the keys read UP and DOWN,
// so BAND- / BAND+ and - / + keep their order. Drawing and touch both go through l_key_slot.
static bool l_ud_swap;
static int l_key_slot(int pos) {
  int i = (pos + 1) & 3;
  if (l_ud_swap && (i == 1 || i == 2)) i = 3 - i;
  return i;
}
static void l_keys5(const char *a, const char *b, const char *c, const char *d, bool main) {
  const char *k[4] = {a, b, c, d};
#ifdef DT_LITE_LANDSCAPE
  l_ud_swap = b && c && !strcmp(b, "UP") && (!strcmp(c, "DOWN") || !strcmp(c, "CHANGE"));   // CHANGE takes DOWN's place
#endif
  L_KEYS_HOOK(k);
  if (l_live) return;
  int w = L_W / 4;
  l_fill(0, L_KEYS_Y, L_W, L_KEYS_H, C_BG);
  // The way out (a) is drawn last, at the bottom right, as on the H4 from DT-1.16; the main
  // action (d) sits just left of it. Callers still list the way out first and the main action last.
  for (int pos = 0; pos < 4; pos++) {
    int i = l_key_slot(pos);
    if (!k[i]) continue;
    bool acc = main && i == 3;
    l_fill(pos * w + 2, L_KEYS_Y + 3, w - 4, L_KEYS_H - 5, acc ? C_ACCENT : C_KEY);
    l_text(pos * w + w / 2, L_KEYS_Y + (L_KEYS_H - 10) / 2, 1, 1, acc ? C_BG : C_TEXT, acc ? C_ACCENT : C_KEY, k[i]);
  }
}
#define l_keys(a, b, c, d)       l_keys5(a, b, c, d, true)
#define l_keys_plain(a, b, c, d) l_keys5(a, b, c, d, false)

// "Measuring..." where the soft keys are, while a blocking sweep runs
static void l_busy(void) {
  l_fill(0, L_KEYS_Y, L_W, L_KEYS_H, C_BG);
  l_text(L_W / 2, L_KEYS_Y + 12, 1, 1, C_ACCENT, C_BG, "Measuring...");
}

static bool l_cal_ok(void) { return (cal_status & CALSTAT_APPLY) != 0; }

static int l_stars(float swr) {
  return swr < 1.205f ? 5 : swr < 1.505f ? 4 : swr < 2.005f ? 3 : swr < 2.505f ? 2 : 1;
}
static void l_draw_stars(int x, int y, int n) {
  for (int i = 0; i < 5; i++) l_fill(x + i * 14, y, 10, 10, i < n ? C_ACCENT : C_LINE);
}

//------------------------------------------------------------------------------
// Bands and sweeps
//------------------------------------------------------------------------------
static void l_go(uint8_t v, uint8_t sel) {
  // A list opens on the page UP/DOWN would show
  L.view = v; L.sel = sel; L.top = sel - sel % L_ROWS; L.dirty = true; L.about_taps = 0; L.dfu_armed = 0;
}

static void l_open_band(int b) {
  dt_enter();
  dt_select_band(b);
  if ((L_CFG_BAND & 0x1F) != b + 1) {
    L_CFG_BAND = (uint8_t)((L_CFG_BAND & ~0x1F) | ((b + 1) & 0x1F));
    config_save();
  }
  L.have = false;
  L.marker = sweep_points / 2;
}

static void l_band_step(int dir) {
  int n = dt_custom_hi ? DT_BANDS_ALL : DT_BAND_COUNT, b = dt_band + dir;
  if (b < 0) b = n - 1;
  if (b >= n) b = 0;
  l_open_band(b);
  L.dirty = true;
}

static void l_tune_apply(void) {
  bool was = l_cal_ok();
  dt_tune_set(L.tune_f);
  L.tune_best = 0;
  if (l_cal_ok() != was) L.dirty = true;             // the title gains or loses NO CAL
  else L.live = true;
}

static void l_tune_open(void) {
  freq_t f = dt_band >= 0 ? (dt_target_freq ? dt_target_freq : dt_band_center(dt_band)) : 14200000;
  if (L.have && (L.res.flags & 0x80) && !(L.res.flags & 0x40) && L.res.f_dip >= frequency0 && L.res.f_dip <= frequency1) f = L.res.f_dip;
  L.tune_step = f >= 100000000 ? 2 : 1;
  freq_t st = l_tune_steps[L.tune_step];
  L.tune_f = (f + st / 2) / st * st;
  dt_enter();
  dt_tune_reset();
  l_tune_apply();
  l_go(LV_TUNE, 0);
}

static void l_tune_leave(void) {
  set_sweep_points(SWEEP_POINTS_MAX);
  if (dt_band >= 0) dt_select_band(dt_band);
}

//------------------------------------------------------------------------------
// Number pad (issue #68): type the TARGET in Antenna Check, or the frequency in
// Tune Mode, then kHz or MHz. As on the H4.
//------------------------------------------------------------------------------
#ifdef DT_LITE_LANDSCAPE
// Landscape: the number on the left, the 3 x 4 pad on the right, full height,
// so its keys are about twice as tall as they would be under the number
#define L_KP_X     136                           // left edge of the pad
#define L_KP_Y     (L_BAR_H + 2)
#define L_NL       "\n"                          // messages wrap in the narrow left column
#else
#define L_KP_X     0
#define L_KP_Y     92                            // top of the 3 x 4 pad
#define L_NL       " "
#endif
#define L_KP_COL_W ((L_W - L_KP_X) / 3)
#define L_KP_ROW_H ((L_KEYS_Y - L_KP_Y) / 4)
static const char l_kp_keys[12] = {'1', '2', '3', '4', '5', '6', '7', '8', '9', '.', '0', '<'};

static void l_kp_open(uint8_t target) {
  L.kp[0] = 0; L.kp_err = NULL; L.kp_target = target; L.kp_armed = 0;
#ifdef DT_LITE_LANDSCAPE
  if (target == 2) L.kp_ret = (L.view == LV_CHART || L.view == LV_SMITH) ? L.view : LV_CHECK;
#endif
  l_go(LV_KEYPAD, 0);
}
// Custom range: keep its edges in the last slot (calibrated already if they are the same)
static void l_custom_store(freq_t lo, freq_t hi) {
  const properties_t *p = get_properties(L_CUSTOM_SLOT);
  dt_custom_lo = lo; dt_custom_hi = hi;
  if (p && p->_reserved == DT_CAL_CUSTOM && p->_frequency0 == lo && p->_frequency1 == hi) return;
  frequency0 = lo; frequency1 = hi;                // (dt_select_band() sets the sweep again after this)
  cal_status = 0; current_props._reserved = DT_CAL_CUSTOM;
  caldata_save(L_CUSTOM_SLOT);
}
static void l_custom_load(void) {
  const properties_t *p = get_properties(L_CUSTOM_SLOT);
  if (p && p->_reserved == DT_CAL_CUSTOM && p->_frequency1 > p->_frequency0) { dt_custom_lo = p->_frequency0; dt_custom_hi = p->_frequency1; }
}
#ifdef DT_LITE_LANDSCAPE
// The Custom range centred on f: 2% either side (at least 50 kHz), in 10 kHz steps, kept
// within what the unit can sweep. Saving a new range clears the Custom calibration, so callers
// ask first; the band's sweep (and any wider calibration covering it) carries on as before.
static void l_custom_around(freq_t f) {
  freq_t h = f / 50;
  if (h < 50000) h = 50000;
  h = (h + 5000) / 10000 * 10000;
  freq_t lo = f > h + 10000 ? f - h : 10000, hi = f + h > FREQUENCY_MAX ? FREQUENCY_MAX : f + h;
  l_custom_store(lo, hi);
}
#endif
static void l_kp_press(char c) {
  int n = strlen(L.kp);
  L.kp_err = NULL;
  L.kp_armed = 0;                                // a changed number needs its own "press again"
  if (c == '<') { if (n) L.kp[n - 1] = 0; }
  else if (n < L_KP_LEN && (c != '.' || !strchr(L.kp, '.'))) { L.kp[n] = c; L.kp[n + 1] = 0; }
  L.live = true;
}
// The typed text times unit (1000 or 1000000) in Hz; all ones when it is too big for a frequency
static freq_t l_kp_value(uint32_t unit) {
  uint32_t whole = 0, frac = 0, scale = unit, top = 0xFFFFFFFFu / unit;
  bool point = false;
  for (const char *p = L.kp; *p; p++) {
    if (*p == '.') { point = true; continue; }
    uint32_t d = (uint32_t)(*p - '0');
    if (point) { scale /= 10; frac += d * scale; }
    else if ((whole = whole * 10 + d) >= top) return 0xFFFFFFFFu;
  }
  return whole * unit + frac;
}
#ifdef L_THRU
//------------------------------------------------------------------------------
// Thru Check (S21). PORT 1 to PORT 2 through a cable, attenuator or filter, using a
// calibration that has a THRU (Calibrate's optional 4th step, the leads joined with the
// barrel). FLEX sweeps one frequency as fast as Tune Mode: the loss now, the best and
// worst since RESET and a strip of every reading, so a joint that opens as the cable
// is flexed shows as a drop. SWEEP shows the loss across the calibration's range.
//------------------------------------------------------------------------------
static bool l_thru_ok(int id) {
  const properties_t *p = id >= 0 ? get_properties(id) : NULL;
  // cal_done() turns a measured THRU into the Et term: CALSTAT_THRU is cleared and CALSTAT_ET set
  return p && (p->_cal_status & (CALSTAT_APPLY | CALSTAT_ET)) == (CALSTAT_APPLY | CALSTAT_ET);
}
// The calibration with a THRU that covers f, the narrowest; -1 if none does
static int l_thru_slot(freq_t f) {
  int best = -1; freq_t bs = 0;
  for (int id = 0; id < SAVEAREA_MAX; id++) {
    if (!l_thru_ok(id)) continue;
    const properties_t *p = get_properties(id);
    if (p->_cal_frequency0 > f || p->_cal_frequency1 < f) continue;
    freq_t sp = p->_cal_frequency1 - p->_cal_frequency0;
    if (best < 0 || sp < bs) { best = id; bs = sp; }
  }
  return best;
}
// The next calibration with a THRU after cur (round), -1 if there are none
static int l_thru_next(int cur) {
  for (int k = 1; k <= SAVEAREA_MAX; k++) {
    int id = (cur + k + SAVEAREA_MAX) % SAVEAREA_MAX;
    if (l_thru_ok(id)) return id;
  }
  return -1;
}
// Loss from PORT 1 to PORT 2 for a squared size |S21|^2, in dB (more is worse)
static float l_th_db(float m2) { return -vna_log10f_x_10(m2 > 1e-12f ? m2 : 1e-12f); }
static float l_th_loss(int i) { return l_th_db(measured[1][i][0] * measured[1][i][0] + measured[1][i][1] * measured[1][i][1]); }
static void l_th_reset(void) {
  L.th_n = L.th_head = L.th_sc = 0;
  L.th_min = L.th_base = 1e9f; L.th_max = -1e9f;
  L.have = false; L.dirty = true;
}
// Sweep what the view shows: FLEX the one frequency, SWEEP the calibration's own range
static void l_th_apply(void) {
  if (L.th_sweep) {
    if (!l_thru_ok(L.th_slot)) L.th_slot = l_thru_next(-1);
    if (L.th_slot >= 0) load_properties(L.th_slot);   // its range and points, with the THRU
  } else {
    int sl = l_thru_slot(L.th_f);
    if (sl >= 0) {
      load_properties(sl);
      set_sweep_points(SWEEP_POINTS_MIN);
      set_sweep_frequency(ST_CW, L.th_f);
    }
  }
  dt_tune_reset();                                   // Tune Mode loads its own again
  L.marker = sweep_points / 2;
  l_th_reset();
}
static void l_th_open(void) {
  dt_enter();
  if (!L.th_f || l_thru_slot(L.th_f) < 0) {          // 10 MHz, 145 MHz, else the middle of a THRU range
    int sl = l_thru_slot(10000000) >= 0 ? -2 : l_thru_slot(145000000) >= 0 ? -3 : l_thru_next(-1);
    L.th_f = sl == -2 ? 10000000 : sl == -3 ? 145000000 : 0;
    if (sl >= 0) { const properties_t *p = get_properties(sl); L.th_f = (p->_cal_frequency0 / 2 + p->_cal_frequency1 / 2) / 1000000 * 1000000; }
  }
  l_th_apply();
  l_go(LV_THRU, 0);
}
static void l_th_leave(void) {
  set_sweep_points(SWEEP_POINTS_MAX);
  if (dt_band >= 0) dt_select_band(dt_band);
}
// After each sweep (FLEX): the average for the big number, the worst point for the strip
static void l_th_read(void) {
  if (L.th_sweep) {                    // SWEEP, CHOKE: the first sweep replaces "Measuring...": draw it all
    if (!L.have) L.dirty = true;
    L.have = true;
    return;
  }
  L.have = true;
  int n = sweep_points;
  float g0 = 0, g1 = 0, worst = -1e9f;
  for (int i = 0; i < n; i++) {
    g0 += measured[1][i][0]; g1 += measured[1][i][1];
    float l = l_th_loss(i);
    if (l > worst) worst = l;
  }
  g0 /= n; g1 /= n;
  L.th_loss = l_th_db(g0 * g0 + g1 * g1);
  if (L.th_loss < L.th_min) L.th_min = L.th_loss;
  if (worst > L.th_max) L.th_max = worst;
  if (L.th_loss < L.th_base - 0.05f) { L.th_base = L.th_loss; L.th_full = 1; }   // the strip's 0 dB moved: redraw it
  int v = (int)(worst * 8.0f + 0.5f);
  L.th_hist[L.th_head] = v < 0 ? 0 : v > 255 ? 255 : v;
  L.th_head = (L.th_head + 1) % L_TH_N;
  if (L.th_n < L_TH_N) L.th_n++;
}
#endif

static void l_open_band(int b);
static void l_kp_enter(uint32_t unit) {
#ifdef L_THRU
  if (L.kp_target == L_KP_THRU) {                // Thru Check FLEX: any frequency a THRU covers
    if (L.kp[0]) {
      freq_t f = l_kp_value(unit);
      if (l_thru_slot(f) < 0) { L.kp_err = "No THRU cal" L_NL "covers it."; L.live = true; return; }
      L.th_f = f; L.th_sweep = 0; l_th_apply();
    }
    l_go(LV_THRU, 0);
    return;
  }
#endif
  uint8_t back = L.kp_target >= 2 ? LV_BANDS : L.kp_target ? LV_CHECK : LV_TUNE;
#ifdef DT_LITE_LANDSCAPE
  // Custom, nothing typed: keep the range there is and open it
  if (!L.kp[0] && (L.kp_target == 2 || L.kp_target == 3) && dt_custom_hi) { l_open_band(DT_BAND_CUSTOM); l_go(L.kp_ret, 0); return; }
#endif
  if (!L.kp[0]) { l_go(back, back == LV_BANDS ? DT_BAND_CUSTOM : 0); return; }   // nothing typed: back unchanged
  freq_t f = l_kp_value(unit);
  if (L.kp_target >= 2) {                        // the custom range: its start, then its end
    if (f < 10000 || f > FREQUENCY_MAX) { L.kp_err = f < 10000 ? "Too low:" L_NL "10 kHz or more" : "Too high for" L_NL "this unit"; L.live = true; return; }
    if (L.kp_target == 2) { freq_t lo = f; l_kp_open(3); L.kp_lo = lo; return; }
    if (f < L.kp_lo + 10000) { L.kp_err = "The end must be" L_NL "above the start"; L.live = true; return; }
    const properties_t *p = get_properties(L_CUSTOM_SLOT);
    if (p && p->_reserved != DT_CAL_CUSTOM && !L.kp_armed) {
      L.kp_armed = 1; L.kp_err = "Replaces a" L_NL "calibration." L_NL "Press again."; L.live = true; return;
    }
    l_custom_store(L.kp_lo, f);
    l_open_band(DT_BAND_CUSTOM);
#ifdef DT_LITE_LANDSCAPE
    l_go(L.kp_ret, 0);                           // back where it was typed from
#else
    l_go(LV_CHECK, 0);
#endif
    return;
  }
  if (L.kp_target) {                             // the TARGET: anywhere in the sweep on screen
    if (f < frequency0 || f > frequency1) {
#ifdef DT_LITE_LANDSCAPE
      // On the Custom band: move the range here, on a second press (it clears the Custom calibration)
      if (dt_band == DT_BAND_CUSTOM && f >= 10000 && f <= FREQUENCY_MAX) {
        if (!L.kp_armed) { L.kp_armed = 1; L.kp_err = "Move Custom here?" L_NL "Replaces its cal." L_NL "Press again."; L.live = true; return; }
        l_custom_around(f);
        l_open_band(DT_BAND_CUSTOM);
        dt_target_freq = f;
        l_go(LV_CHECK, 0);
        return;
      }
#endif
      L.kp_err = "Outside this" L_NL "band's sweep"; L.live = true; return;
    }
    dt_target_freq = f;
    l_go(back, 0);
    return;
  }
  if (f < 10000 || f > FREQUENCY_MAX) { L.kp_err = f < 10000 ? "Too low:" L_NL "10 kHz or more" : "Too high for" L_NL "this unit"; L.live = true; return; }
  L.tune_f = f;
  while (L.tune_step > 0 && l_tune_steps[L.tune_step] > f / 10) L.tune_step--;   // a step that fits
  l_go(back, 0);
  l_tune_apply();
}

//------------------------------------------------------------------------------
// HF Overview: one sweep over the HF ALL calibration range, with the best SWR in
// each HF band. For multiband antennas (EFHW, fan dipole, random wire): see every
// band at once, then CHECK opens one in Antenna Check to trim it. The HF bands are dt_bands[0..9].
//------------------------------------------------------------------------------
#define L_HF_LO    1500000
#define L_HF_HI   31000000
#define L_HF_BANDS 10
static void l_hf_open(void) {
  int s = dt_cal_slot_for(L_HF_LO, L_HF_HI);
  L.hf_ok = s >= 0;
  L.have = false;
  if (L.hf_ok) {
    load_properties(s);
    set_sweep_points(SWEEP_POINTS_MAX);
    set_sweep_frequency(ST_START, L_HF_LO);
    set_sweep_frequency(ST_STOP, L_HF_HI);
    dt_enter();
  }
  L.marker = sweep_points / 2;
  l_go(LV_HF, 0);
}
// Lowest SWR inside band b. The 60, 30, 17 and 12 m bands are narrower than one
// sweep step (about 295 kHz): for those, the curve between the two points around
// the band centre.
static float l_hf_best(int b) {
  freq_t lo = dt_band_lo(b), hi = dt_band_hi(b);
  int n = sweep_points;
  float best = INFINITY;
  bool in = false;
  for (int i = 0; i < n; i++) {
    freq_t f = getFrequency(i);
    if (f >= lo && f <= hi) { float v = dt_swr_point(i); in = true; if (v < best) best = v; }
  }
  if (in || n < 2 || frequency1 <= frequency0) return best;
  float pos = (float)(lo / 2 + hi / 2 - frequency0) * (n - 1) / (float)(frequency1 - frequency0);
  int i = (int)pos;
  float a = dt_swr_point(i), c = dt_swr_point(i + 1);
  if (!(a < 1e6f && c < 1e6f)) return INFINITY;            // either side off the scale: HIGH
  return a + (c - a) * (pos - i);
}
// The HF band at f, or the nearest one
static int l_hf_band_at(freq_t f) {
  int best = 0; freq_t bd = 0xFFFFFFFFU;
  for (int b = 0; b < L_HF_BANDS; b++) {
    freq_t lo = dt_band_lo(b), hi = dt_band_hi(b);
    if (f >= lo && f <= hi) return b;
    freq_t d = f < lo ? lo - f : f - hi;
    if (d < bd) { bd = d; best = b; }
  }
  return best;
}
static void l_hf_zoom(void) {
  if (!L.hf_ok) { l_go(LV_CAL_SETUP, 0); return; }
  freq_t f = getFrequency(L.marker);
  l_open_band(l_hf_band_at(f));
#ifdef DT_LITE_LANDSCAPE
  // The marker's frequency becomes the TARGET, as if typed on the number pad, when it is
  // inside the band's sweep. Between bands (outside every band's sweep): Tune Mode at exactly
  // the marker's frequency, live SWR and impedance there, as l_tune_open() sets it up
  if (f >= frequency0 && f <= frequency1) dt_target_freq = f;
  else {
    L.tune_step = f >= 100000000 ? 2 : 1;
    L.tune_f = f;
    dt_enter();
    dt_tune_reset();
    l_tune_apply();
    l_go(LV_TUNE, 0);
    return;
  }
#endif
  l_go(LV_CHECK, 0);
}

//------------------------------------------------------------------------------
// Calibration wizard (same part checks as the H4)
//------------------------------------------------------------------------------
// Did the right part go on? Judged by shape, not size, so it holds on every band and on units with a
// weak signal (issue #45): a real OPEN and SHORT read close to equal and opposite, so |o + s| is
// small next to |o - s| (0.05 to 0.14 measured on a 2.8" H from 1.5 MHz to 1 GHz; 0.7 or more with a
// LOAD in either place), and a real LOAD sits well away from both. The OPEN step cannot be judged
// alone: a wrong part there shows up at the SHORT step.
// Between a clear pair (0.4 or less) and a clear wrong part (over 0.9) the SHORT step says nothing:
// a weak unit near 1 GHz reads a correct pair as high as 0.58, because its own leakage is no longer
// small next to the signal (issue #72, measured), while another unit reads a LOAD at the OPEN step
// as low as 0.59. No one limit separates the two. The LOAD step settles it: a LOAD that reads the
// same as the OPEN step did means one of the two was the wrong part.
// Every warning can be ignored, so no unit is ever locked out of a range.
static uint8_t l_cal_check(uint8_t step) {
  int n = sweep_points, v_load = 0, v_open = 0, v_short = 0, v_openload = 0, v_es = 0;
  if (step == 0) return 0;
#ifdef L_THRU
  if (step == 3) return 0;                       // THRU: Thru Check shows a bad one plainly
#endif
  for (int i = 0; i < n; i++) {
    const float *o = cal_data[CAL_OPEN][i], *s = cal_data[CAL_SHORT][i], *l = cal_data[CAL_LOAD][i];
    float span2 = (o[0] - s[0]) * (o[0] - s[0]) + (o[1] - s[1]) * (o[1] - s[1]);
    if (step == 1) {
      float sum2 = (o[0] + s[0]) * (o[0] + s[0]) + (o[1] + s[1]) * (o[1] + s[1]);
      if (sum2 <= 0.81f * span2) continue;                             // |o + s| <= 0.9 |o - s|: not clearly wrong
      float mo2 = o[0] * o[0] + o[1] * o[1], ms2 = s[0] * s[0] + s[1] * s[1];
      if (s[0] * o[0] + s[1] * o[1] > 0 && mo2 < 4 * ms2 && ms2 < 4 * mo2) v_open++;   // the same part twice
      else if (ms2 < mo2) v_load++;                                    // this step read far smaller: a load
      else v_openload++;                                               // the OPEN step read far smaller
    } else {
      float dopen = (l[0] - o[0]) * (l[0] - o[0]) + (l[1] - o[1]) * (l[1] - o[1]);
      float dshort = (l[0] - s[0]) * (l[0] - s[0]) + (l[1] - s[1]) * (l[1] - s[1]);
      if (dopen < dshort) {                                            // within a quarter of the way: that part again
        if (dopen < 0.0625f * span2) {
          float sum2 = (o[0] + s[0]) * (o[0] + s[0]) + (o[1] + s[1]) * (o[1] + s[1]);
          if (sum2 <= 0.16f * span2) v_open++;                         // OPEN and SHORT were a clear pair: this is the OPEN again
          else v_openload++;                                           // not clear which of the two was wrong
        }
      }
      else if (dshort < 0.0625f * span2) v_short++;
      // |ES| = |o' + s'| / |o' - s'| with the LOAD taken off: under 1 on any real bridge, huge
      // when the same part was on PORT 1 at the OPEN and SHORT steps (see dt_ui.c)
      float op0 = o[0] - l[0], op1 = o[1] - l[1], sp0 = s[0] - l[0], sp1 = s[1] - l[1];
      if ((op0 + sp0) * (op0 + sp0) + (op1 + sp1) * (op1 + sp1) >
          (op0 - sp0) * (op0 - sp0) + (op1 - sp1) * (op1 - sp1)) v_es++;
    }
  }
  int half = n / 2;
  if (step == 2 && v_open + v_openload > half) return v_openload > v_open ? 4 : 1;
  if (v_openload > half) return 4;
  if (v_load > half) return 3;
  if (v_open > half) return 1;
  if (v_short > half) return 2;
  if (step == 2 && v_es > half) return 5;            // OPEN and SHORT read alike: no IGNORE
  return 0;
}

static void l_render(void);

static void l_cal_begin(uint8_t r) {
  L.cal_range = r;
  set_sweep_points(SWEEP_POINTS_MAX);
  set_sweep_frequency(ST_START, l_cal_lo(r));
  set_sweep_frequency(ST_STOP, l_cal_hi(r));
  cal_status = 0;
  L.cal_step = L.cal_warn = 0;
  l_go(LV_CAL_STEP, 0);
}

static void l_cal_advance(void) {
  L.cal_warn = 0;
  if (L.cal_step < L_CAL_STEPS - 1) { L.cal_step++; L.dirty = true; return; }
  cal_done();
  dt_cal_repair();
  uint8_t slot = L.cal_range < L_CAL_PRESETS ? l_cal_ranges[L.cal_range].slot : L_CUSTOM_SLOT;
  current_props._reserved = L.cal_range < L_CAL_PRESETS ? 0 : DT_CAL_CUSTOM;
  L.cal_bad = caldata_save(slot) != 0 || !caldata_verify(slot);
  l_go(LV_CAL_DONE, 0);
}

static void l_cal_measure(void) {
  l_busy();
  cal_collect(l_cal_type[L.cal_step]);
  L.cal_warn = l_cal_check(L.cal_step);
  if (!L.cal_warn) l_cal_advance();
  L.dirty = true;
}

//------------------------------------------------------------------------------
// Cable Check: length and far end, from the HF (or VHF) calibration sweep
//------------------------------------------------------------------------------
// Keep jog and touch steps in RAM until measurement or exit.
static void l_save_coax(void) {
  if (L_CFG_COAX != L.saved_coax) {
    config_save();
    L.saved_coax = L_CFG_COAX;
  }
}

static void l_cable_measure(void) {
  l_save_coax();
  l_busy();
  int s = dt_cal_slot_for(3000000, 28000000), sb = dt_cal_slot_for(50000000, 200000000);
  if (s < 0) { s = sb; sb = -1; }
  L.cab.flags = 0;
  if (s >= 0) {
    load_properties(s);
    dt_sweep_now(cal_frequency0, cal_frequency1, SWEEP_POINTS_MAX);
    dt_cable_analyze(&L.cab, cal_frequency0, cal_frequency1);
    // Short cables (issue #113): the HF sweep turns the phase too little to read a
    // few feet, so measure again on the VHF/UHF sweep and keep that if it is clean
    if (sb >= 0 && (L.cab.flags & (DT_CABLE_VALID | DT_CABLE_ALIAS | DT_CABLE_LOADED)) == DT_CABLE_VALID &&
        299792458.0f * 0.66f * L.cab.delay / 2 < 5.0f) {
      dt_cable_t hf = L.cab;
      load_properties(sb);
      dt_sweep_now(cal_frequency0, cal_frequency1, SWEEP_POINTS_MAX);
      dt_cable_analyze(&L.cab, cal_frequency0, cal_frequency1);
      if ((L.cab.flags & (DT_CABLE_VALID | DT_CABLE_ALIAS)) != DT_CABLE_VALID) L.cab = hf;
    }
  }
  L.cab_done = 1;
  if (dt_band >= 0) dt_select_band(dt_band);
  L.dirty = true;
}

//------------------------------------------------------------------------------
// Coax Test: velocity factor from a known length, impedance from open and short
//------------------------------------------------------------------------------
#define L_CX_NOCAL   1
#define L_CX_LOADED  2
#define L_CX_LONG    3
#define L_CX_NOSHORT 4
#define L_CX_SHORTED 5
static const int16_t l_cx_steps[3] = {1, 10, 100};   // 0.1, 1, 10 ft or m

static void l_cx_restore(void) {
  if (dt_band >= 0) dt_select_band(dt_band);
  else { int sl = dt_any_cal_slot(); if (sl >= 0) load_properties(sl); }
}
static void l_cx_open(void) {
  l_busy();
  L.cx_err = 0;
  if (dt_coaxtest_open(&L.cx) < 0) L.cx_err = L_CX_NOCAL;
  else if (!(L.cx.flags & DT_CABLE_VALID)) L.cx_err = L_CX_NOCAL;
  else if (L.cx.flags & DT_CABLE_LOADED) L.cx_err = L_CX_LOADED;
  else if (L.cx.flags & DT_CABLE_ALIAS) L.cx_err = L_CX_LONG;
  else if (L.cx.flags & DT_CABLE_SHORT) L.cx_err = L_CX_SHORTED;
  else L.cx_step = 2;
  l_cx_restore();
  L.dirty = true;
}
static void l_cx_short(void) {
  l_busy();
  dt_cable_t c;
  float z = dt_coaxtest_z0(&c);
  L.cx_err = 0;
  if (z < 0) L.cx_err = L_CX_NOSHORT;
  else { L.cx_z0 = z; L.cx_step = 3; }
  l_cx_restore();
  L.dirty = true;
}
// Real length in metres, 0 if not given
static float l_cx_len_m(void) {
  float v = L.cx_len10 / 10.0f;
  return (L_CFG_FLAGS & L_FLAG_METRES) ? v : v / 3.28084f;
}

//------------------------------------------------------------------------------
// Screens
//------------------------------------------------------------------------------
// A list may colour its values row by row (the Calibrate list: SAVED in green); NULL: all grey
static pixel_t (*l_vcol)(int);
static void l_list(const char *title, int n, const char *(*label)(int), const char *(*value)(int)) {
  if (L.sel < L.top) L.top = L.sel;
  if (L.sel >= L.top + L_ROWS) L.top = L.sel - L_ROWS + 1;
  l_title(title, NULL);
  for (int r = 0; r < L_ROWS; r++) {
    int i = L.top + r, y = L_BAR_H + r * L_ROW_H;
    bool on = i == L.sel;
    pixel_t bg = on ? C_KEY : C_BG;
    l_fill(0, y, L_W, L_ROW_H, bg);
    if (i >= n) continue;
    if (on) l_fill(0, y, 4, L_ROW_H, C_ACCENT);
    l_text(12, y + 6, 0, 2, on ? C_ACCENT : C_TEXT, bg, label(i));
    if (value) { const char *v = value(i); if (v) l_text(L_W - 8, y + 10, 2, 1, l_vcol ? l_vcol(i) : C_MUTED, bg, v); }
  }
  // the strip between the last row and the keys: clear what the last screen left there
  int sy = L_BAR_H + L_ROWS * L_ROW_H;
  l_fill(0, sy, L_W, L_KEYS_Y - sy, C_BG);
  // ...and say so when the list goes on past the screen (issue #118: on the Smith build
  // Settings is the ninth row, and nothing showed there was one)
  int hy = sy + (L_KEYS_Y - sy - 10) / 2;   // centred in the strip: 6 below the rows in portrait
#ifdef DT_LITE_LANDSCAPE
  // Landscape: arrows in place of MORE ABOVE / MORE BELOW, each centred over the key that
  // scrolls that way (lists read DOWN, UP: DOWN is the first key, UP the second), both yellow
  if (L.top > 0) for (int r = 0; r < 7; r++) l_fill(L_W / 4 + L_W / 8 - r, hy + 1 + r, 1 + 2 * r, 1, C_ACCENT);
#else
  if (L.top > 0)          l_text(12, hy, 0, 1, C_MUTED, C_BG, "MORE ABOVE");
#endif
#ifdef DT_LITE_LANDSCAPE
  // (rows of a filled triangle, 13 wide and 7 tall: the fonts have no arrow)
  if (L.top + L_ROWS < n) for (int r = 0; r < 7; r++) l_fill(L_W / 8 - 6 + r, hy + 1 + r, 13 - 2 * r, 1, C_ACCENT);
#else
  if (L.top + L_ROWS < n) l_text(L_W - 8, hy, 2, 1, C_ACCENT, C_BG, "MORE BELOW");
#endif
}

static const char *l_menu_label(int i) { return l_menu[i]; }
static const char *l_menu_value(int i) {
  static const char *const gen[3] = {"Si5351", "MS5351", "SWC5351"};
  if (i == LM_CHECK && dt_band >= 0) return dt_bands[dt_band].name;
  if (i == LM_CABLE) return l_coax[L_CFG_COAX % L_COAX_COUNT].name;
  if (i == LM_GEN) return gen[config._band_mode % 3];
#ifdef DT_LITE_LANDSCAPE
  // rotation 0 puts the H's ports on the left of the screen, rotation 2 on the right
  if (i == LM_ROT) return (L_CFG_FLAGS & L_FLAG_ROT_ALT) ? "ports right" : "ports left";
#else
  if (i == LM_ROT) return (L_CFG_FLAGS & L_FLAG_ROT_ALT) ? "turned" : "ports up";
#endif
  if (i == LM_JOG) return (L_CFG_FLAGS & L_FLAG_JOG_REV) ? "reversed" : "normal";
  if (i == LM_PWR) return (L_CFG_BAND & L_BAND_PWR_MENU) ? "menu" : "last band";
  if (i == LM_ITU) return dt_itu_name(dt_itu);
  if (i == LM_LINK) return VNA_MODE(VNA_MODE_CONNECTION) ? "serial port" : "USB";
  if (i == LM_DFU) return L.dfu_armed ? "press again" : "DFU mode";
  return NULL;
}
static const char *l_set_label(int i) { return l_menu[LM_GEN + i]; }
static const char *l_set_value(int i) { return l_menu_value(LM_GEN + i); }
// A custom range in MHz, "70.000-70.500"
static const char *l_custom_text(void) {
  static char b[24];
  plot_printf(b, sizeof b, "%u.%03u-%u.%03u", (unsigned)(dt_custom_lo / 1000000), (unsigned)(dt_custom_lo / 1000 % 1000),
              (unsigned)(dt_custom_hi / 1000000), (unsigned)(dt_custom_hi / 1000 % 1000));
  return b;
}
static const char *l_cal_value(int i) {
  static const char *const span[L_CAL_PRESETS] = {"1.5-31 MHz", "45-475 MHz", "800-1000", "940-1300"};
  const char *t = i < L_CAL_PRESETS ? span[i] : dt_custom_hi ? l_custom_text() : "set in BANDS";
#ifdef DT_LITE_LANDSCAPE
  // Landscape: say whether a saved calibration covers the range (the same lookup
  // Antenna Check uses to load one), after the range
  if (i >= L_CAL_PRESETS && !dt_custom_hi) return t;
  static char b[32];
  int sl = dt_cal_slot_for(l_cal_lo(i), l_cal_hi(i));
  const properties_t *p = sl >= 0 ? get_properties(sl) : NULL;
  // "+S21": that calibration has a THRU, so Thru Check can use it
  plot_printf(b, sizeof b, "%s   %s", t, !p ? "NO CAL" : (p->_cal_status & CALSTAT_ET) ? "SAVED+S21" : "SAVED");
  return b;
#else
  return t;
#endif
}
#ifdef DT_LITE_LANDSCAPE
static pixel_t l_cal_vcol(int i) { return (i < L_CAL_PRESETS || dt_custom_hi) && dt_cal_slot_for(l_cal_lo(i), l_cal_hi(i)) >= 0 ? C_GOOD : C_MUTED; }
#endif
static const char *l_band_label(int i) { return dt_bands[i].name; }
static const char *l_band_value(int i) {
  if (i == DT_BAND_CUSTOM && !dt_custom_hi) return "TYPE A RANGE";
  if (dt_band_cal_slot(i) < 0) return "NO CAL";
  return i == DT_BAND_CUSTOM ? l_custom_text() : NULL;
}
static const char *l_cal_label(int i) { return i < L_CAL_PRESETS ? l_cal_ranges[i].name : "Custom"; }

// SWR value colour: green to 1.5, yellow to 2, red above
#ifdef DT_LITE_LANDSCAPE
// Uncalibrated, an SWR is only a rough guide: grey, never a reassuring green (every SWR number,
// the Tune meter and the charts' values take their colour from here)
static pixel_t l_swr_color(float swr) { return !l_cal_ok() ? C_MUTED : swr <= 1.5f ? C_GOOD : swr <= 2.0f ? C_ACCENT : C_BAD; }
// A chart's title: the band, and NO CAL when no calibration covers it
static const char *l_band_title(void) {
  static char t[24];
  const char *n = dt_band >= 0 ? dt_bands[dt_band].name : "";
  if (l_cal_ok()) return dt_band >= 0 ? n : NULL;
  plot_printf(t, sizeof t, "%s%sNO CAL", n, *n ? "  " : "");
  return t;
}
#define L_TRACE_COL (l_cal_ok() ? C_ACCENT : C_MUTED)
#else
static pixel_t l_swr_color(float swr) { return swr <= 1.5f ? C_GOOD : swr <= 2.0f ? C_ACCENT : C_BAD; }
#define L_TRACE_COL C_ACCENT
#endif
// A label on the left and a value on the right, small font
static void l_row(int y, const char *label, const char *value, pixel_t vc) {
  int lw = l_text(8, y, 0, 1, C_MUTED, C_BG, label);
  l_textf(L_W - 8, y, 2, 1, vc, C_BG, L_W - 24 - lw, value);   // the value's field ends where the label does
}
// SWR curve across the sweep, 1:1 at the bottom to top:1 at the top, drawn as
// vertical spans. Each point's strip is cleared and its grid lines and marker
// redrawn just before its span goes in, so a new sweep replaces the old curve
// strip by strip instead of the whole graph blinking
#ifdef DT_LITE_LANDSCAPE
// SWR scales for the charts (SWR chart: AUTO or fixed; Antenna Check graph: AUTO). SWR chart scale: AUTO (the smallest that fits the sweep) or fixed 1-2, 1-3, 1-4, 1-10.
// Tap the scale numbers or the tag to change it. Not saved: AUTO again after power-off
// The 5th (only by tapping, never AUTO) is S11 log magnitude: 0 dB at the top to -30 dB
static const float l_cs_top[5] = {2.0f, 3.0f, 4.0f, 10.0f, 0.0f};
static const char *const l_cs_lbl[5][4] = {{"1", "1.5", "2", NULL}, {"1", "2", "3", NULL}, {"1", "2", "3", "4"}, {"1", "4", "7", "10"}, {"-30", "-20", "-10", "0"}};
static const char *const l_cs_tag[5] = {"1-2", "1-3", "1-4", "1-10", "S11 dB"};
#define L_CS_LOGMAG 4
#define L_LOGMAG_BOT (-30.0f)
static uint8_t l_cs_choice;          // 0 AUTO, 1..5 a fixed scale (5: log magnitude)
// S11 in dB from the SWR: |G| = (SWR - 1) / (SWR + 1), 20 log10 |G|; a perfect match is -inf, kept at -99
static float l_s11_db(int i) {
  float s = dt_swr_point(i);
  if (!(s < 1e6f)) return 0.0f;                                  // reflects everything
  float g = (s - 1.0f) / (s + 1.0f);
  return g > 1e-5f ? 2.0f * vna_log10f_x_10(g) : -99.0f;          // the firmware's own log: no libm log10f
}
static int8_t  l_cs_drawn = -1;      // the scale on screen now (grid and labels)
// The smallest scale that fits a value, with hysteresis so a value near a boundary does not
// flip scales on every sweep: go up only when it is 10% over the top, come down only when
// it is 10% under the smaller scale (a trace may run up to 10% off the top meanwhile)
static int l_cs_pick(float m, int now) {
  // keep the scale while the value is within 10% either side: no more than 10% over its top,
  // and more than 90% of the next smaller scale's top
  if (now >= 0 && now < 4 && (now == 3 || m <= 1.1f * l_cs_top[now]) && (now == 0 || m > 0.9f * l_cs_top[now - 1])) return now;
  for (int s = 0; s < 3; s++) if (m <= 0.9f * l_cs_top[s] || (s == 2 && m <= l_cs_top[s])) return s;
  return 3;
}
// SWR chart: fit the whole sweep (its highest SWR)
static int l_cs_auto(int now) {
  float m = 1.0f;
  for (int i = 0; i < sweep_points; i++) { float v = dt_swr_point(i); if (v > m) m = v; }
  return l_cs_pick(m, now);
}
// Antenna Check graph: fit the dip (1.3 x the best SWR); the band edges may run off the top
static int l_cs_auto_dip(int now) {
  float m = 99.0f;
  for (int i = 0; i < sweep_points; i++) { float v = dt_swr_point(i); if (v < m) m = v; }
  return l_cs_pick(1.3f * m, now);
}
#endif
#ifdef L_THRU
// What l_curve draws: SWR (bottom 1), or Thru Check's S21 in dB (bottom the scale's loss)
static float (*l_cv)(int) = dt_swr_point;
static float l_cv_bot = 1.0f;
#define L_CV(i)  l_cv(i)
#define L_CV_BOT l_cv_bot
#else
#define L_CV(i)  dt_swr_point(i)
#define L_CV_BOT 1.0f
#endif
static void l_curve(int gx, int gy, int gw, int gh, float top, const int16_t *grid, const pixel_t *gcol, int ng, int mark) {
  int n = sweep_points, py = -1;
  if (n < 2) return;
  // Point i's column is gx + i * (gw - 2) / (n - 1), stepped with a remainder
  // instead of divided (no divide instruction on the H's chip)
  int span = gw - 2, den = n - 1, x = gx, xr = 0;
  for (int i = 0; i < n; i++) {
    int nx = x, nxr = xr + span;
    while (nxr >= den) { nxr -= den; nx++; }
    int xe = i + 1 < n ? nx : gx + gw;
    l_fill(x, gy, xe - x, gh, C_BG);
    for (int k = 0; k < ng; k++) l_fill(x, grid[k], xe - x, 1, gcol[k]);
    if (mark >= x && mark < xe) l_fill(mark, gy, 1, gh, C_TEXT);
    float v = L_CV(i);
    if (!(v < top)) v = top;
#ifdef L_THRU
    if (v < L_CV_BOT) v = L_CV_BOT;
#endif
    int y = gy + gh - 2 - (int)((v - L_CV_BOT) / (top - L_CV_BOT) * (gh - 3));
    int y0 = py < 0 ? y : (py < y ? py : y), y1 = py < 0 ? y : (py > y ? py : y);
    l_fill(x, y0, 2, y1 - y0 + 2, L_TRACE_COL);
    py = y;
    x = nx; xr = nxr;
  }
}

static void l_check_screen(void) {
  char b[32];
  freq_t target = dt_target_freq ? dt_target_freq : get_sweep_frequency(ST_CENTER);
  bool ok = L.have && (L.res.flags & 0x80) && !(L.res.flags & 0x40);
  uint8_t mode = !L.have ? 0 : !ok ? 1 : 2;          // the layout changes with these: draw it all
  if (mode != L.mode) l_live = false;
  L.mode = mode;
#ifdef DT_LITE_LANDSCAPE
  // The graph's AUTO scale, decided before anything is drawn: a new scale redraws the screen
  static int8_t ck_drawn = -1;
  const int ck_sc = L.have ? l_cs_auto_dip(ck_drawn) : 1;
  const bool ck_new = ck_sc != ck_drawn;                 // only the graph's labels need clearing:
  ck_drawn = (int8_t)ck_sc;                              // the graph repaints itself every sweep
#endif
  l_title("ANTENNA CHECK", dt_band >= 0 ? dt_bands[dt_band].name : NULL);
  if (!l_live) l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  float t_swr = 99, t_r = 0, t_x = 0;
  if (ok) dt_at_freq(target, &t_swr, &t_r, &t_x);
  // Big SWR at the target, verdict and stars beside it
  if (mode == 0) l_text(8, 34, 0, 2, C_MUTED, C_BG, "Measuring...");
  else if (mode == 1) {
    l_text(8, 26, 0, 4, C_BAD, C_BG, "No load");
    l_text(8, 70, 0, 1, C_MUTED, C_BG, "Check the coax and connector.");
  } else {
    if (t_swr < 10.0f) plot_printf(b, sizeof b, "%.2f", ARG_F(t_swr)); else strcpy(b, "HIGH");
    pixel_t c = l_swr_color(t_swr);
    l_textf(8, 26, 0, 5, c, C_BG, 166, b);
#ifdef DT_LITE_LANDSCAPE
    if (!l_cal_ok()) l_textf(L_W - 8, 28, 2, 2, C_WARN, C_BG, 80, "NO CAL");   // not GOOD from an uncalibrated reading
    else
#endif
    l_textf(L_W - 8, 28, 2, 2, c, C_BG, 64, t_swr <= 1.5f ? "GOOD" : t_swr <= 2.0f ? "OK" : "HIGH");
    if (l_cal_ok() && !(L.res.flags & 0x20)) l_draw_stars(L_W - 74, 58, l_stars(t_swr));
    else l_fill(L_W - 74, 58, 70, 10, C_BG);
  }
  int y = 88;
  if (!l_live) l_hline(y - 4, C_LINE);
  if (ok) {
    plot_printf(b, sizeof b, "%.2f at %.3f", ARG_F(L.res.swr), ARG_F((float)L.res.f_dip / 1e6f));
    l_row(y, "BEST SWR", b, C_TEXT); y += 14;
    plot_printf(b, sizeof b, "%.1f %c j%.1f", ARG_F(t_r), t_x < 0 ? '-' : '+', ARG_F(t_x < 0 ? -t_x : t_x));
    l_row(y, "Z AT TARGET", b, C_TEXT); y += 14;
  } else y += 28;
  l_fmt_mhz(b, sizeof b, target);
  l_row(y, "TARGET (TAP TO TYPE)", b, C_ACCENT); y += 14;
  // MODE sits under TARGET; tap it or push the jog to step the band-plan segment
  { int lw = l_text(16, y, 0, 1, C_MUTED, C_BG, "MODE (TAP OR PUSH)");
    l_textf(L_W - 8, y, 2, 1, C_ACCENT, C_BG, L_W - 32 - lw, dt_band >= 0 ? dt_mode_name(dt_mode) : "-"); }
  y += 16;
  // Trim advice
  const char *sub = "";
  pixel_t ac = C_MUTED;
  b[0] = 0;
  if (!l_cal_ok()) { strcpy(b, "NOT CALIBRATED"); ac = C_WARN; }
  // A "dip" whose best SWR is still HIGH (10 or more) is only the lowest noisy point of an
  // antenna that matches nowhere in the sweep: no length advice from it, it would wander
  // between ON TARGET and LENGTHEN or SHORTEN from sweep to sweep
  else if (ok && !(L.res.flags & 0x20) && L.res.swr < 10.0f) {
    float ratio = (float)L.res.f_dip / (float)target;
    float pct = (ratio < 1.0f ? 1.0f - ratio : ratio - 1.0f) * 100.0f;
    if (L.res.flags & 0x01)      strcpy(b, "SHORTEN");
    else if (L.res.flags & 0x02) strcpy(b, "LENGTHEN");
    else if (pct < 0.3f)         strcpy(b, "ON TARGET");
    else plot_printf(b, sizeof b, "%s %.1f%%", ratio < 1.0f ? "SHORTEN" : "LENGTHEN", ARG_F(pct));
    ac = pct < 0.3f && !(L.res.flags & 0x03) ? C_GOOD : C_ACCENT;
    if (L.res.flags & 0x03) sub = "The dip is outside the sweep.";
  } else if (ok) { strcpy(b, "NO DIP"); sub = L.res.flags & 0x20 ? "Dummy load, lossy coax or broadband." : "Best SWR is 10 or more: no match here."; }
#ifdef DT_LITE_LANDSCAPE
  // Landscape: the advice bottom left, the graph bottom right beside it, and the
  // line under the advice across the full width just above the keys
  l_textf(8, y + 2, 0, 2, ac, C_BG, 184, b);          // NOT CALIBRATED is the widest
  l_textf(8, L_KEYS_Y - 12, 0, 1, C_MUTED, C_BG, L_W - 16, sub);
  int gx = 210, gy = y + 4, gw = L_W - gx - 8, gh = L_KEYS_Y - 16 - gy;
  const int lx = gx - 3, l3 = gy - 2, l2 = gy + gh / 2 - 3;   // labels pulled apart on the short graph
  // AUTO scale fitted to the dip: top and middle labelled (2 / 1.5 ... 10 / 5.5)
  static const char *const ck_top[4] = {"2", "3", "4", "10"}, *const ck_mid[4] = {"1.5", "2", "2.5", "5.5"};
  const float ck_t = l_cs_top[ck_sc];
  const int sc = ck_sc;
#else
  l_textf(8, y, 0, 2, ac, C_BG, L_W - 16, b);
  l_textf(8, y + 24, 0, 1, C_MUTED, C_BG, L_W - 16, sub);
  // SWR across the band, 1:1 to 3:1, with the target marked
  int gx = 20, gy = 188, gw = L_W - 28, gh = 80;
  const int lx = 8, l3 = gy, l2 = gy + gh / 2 - 5;
#endif
  const int16_t grid[2] = {(int16_t)(gy + gh - 1), (int16_t)(gy + gh / 2)};   // 1:1, 2:1
  const pixel_t gcol[2] = {C_LINE, C_LINE};
#ifdef DT_LITE_LANDSCAPE
  // every sweep: the advice beside them is redrawn every sweep and its clear can touch "1.5"
  if (ck_new && l_live) l_fill(lx - 22, l3, 22, l2 + 12 - l3, C_BG);
  l_text(lx, l3, 2, 1, C_MUTED, C_BG, ck_top[sc]);
  l_text(lx, l2, 2, 1, C_MUTED, C_BG, ck_mid[sc]);
#else
  if (!l_live) {
    l_text(lx, l3, 0, 1, C_MUTED, C_BG, "3");
    l_text(lx, l2, 0, 1, C_MUTED, C_BG, "2");
  }
#endif
  if (L.have && sweep_points > 1) {
    int mark = -1;
    if (target >= frequency0 && target <= frequency1 && frequency1 > frequency0)
      mark = gx + (int)((float)(target - frequency0) / (float)(frequency1 - frequency0) * (gw - 2));
#ifdef DT_LITE_LANDSCAPE
    l_curve(gx, gy, gw, gh, ck_t, grid, gcol, 2, mark);
#else
    l_curve(gx, gy, gw, gh, 3.0f, grid, gcol, 2, mark);
#endif
  } else for (int k = 0; k < 2; k++) l_fill(gx, grid[k], gw, 1, gcol[k]);
  l_keys("MENU", "BAND-", "BAND+", l_cal_ok() ? "BANDS" : "CAL");
}

#ifdef DT_LITE_LANDSCAPE
#define L_TUNE_CHK_X 230                         // Tune Mode's CHECK button, right of the frequency
static void l_tune_leave(void);
// CHECK from Tune Mode: Antenna Check at the frequency being tuned, its TARGET exactly there.
// In a listed band: that band (the narrowest). In the Custom range: Custom. Anywhere else: the
// Custom range moved to centre on it, on a second tap, since that clears the Custom calibration.
static void l_tune_check(void) {
  freq_t f = L.tune_f;
  int best = -1; freq_t bs = 0;
  for (int b = 0; b < DT_BAND_COUNT; b++) {
    freq_t lo = dt_band_lo(b), hi = dt_band_hi(b);
    if (f >= lo && f <= hi && (best < 0 || hi - lo < bs)) { best = b; bs = hi - lo; }
  }
  if (best < 0 && dt_custom_hi > dt_custom_lo && f >= dt_custom_lo && f <= dt_custom_hi) best = DT_BAND_CUSTOM;
  if (best < 0) {
    if (!L.tune_chk) { L.tune_chk = 1; L.live = true; return; }
    l_custom_around(f);
    best = DT_BAND_CUSTOM;
  }
  L.tune_chk = 0;
  l_tune_leave();
  l_open_band(best);
  if (f >= frequency0 && f <= frequency1) dt_target_freq = f;
  l_go(LV_CHECK, 0);
}
#endif
static void l_tune_screen(void) {
  char b[32];
  l_title("TUNE MODE", l_cal_ok() ? NULL : "NO CAL");
  if (!l_live) l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  if (L.tune_swr > 0 && L.tune_swr < 10.0f) {
    plot_printf(b, sizeof b, "%.2f", ARG_F(L.tune_swr));
    l_textf(8, 26, 0, 5, l_swr_color(L.tune_swr), C_BG, 166, b);
  } else l_textf(8, 26, 0, 5, C_BAD, C_BG, 166, "HIGH");
  b[0] = 0;
  if (L.tune_best > 0) plot_printf(b, sizeof b, "best %.2f", ARG_F(L.tune_best));
  l_textf(L_W - 8, 32, 2, 1, C_MUTED, C_BG, 70, b);
  int y = 88;
  if (!l_live) l_hline(y - 4, C_LINE);
#ifdef DT_LITE_LANDSCAPE
  // CHECK, right of the frequency: Antenna Check at this frequency. Armed (a first tap that would
  // move the Custom range), the label says so until the second tap or anything else
  l_textf(8, y, 0, 1, L.tune_chk ? C_WARN : C_MUTED, C_BG, 214, L.tune_chk ? "Moves Custom here: tap again" : "FREQUENCY (TAP TO TYPE)");
  l_fmt_mhz(b, sizeof b, L.tune_f);
  l_textf(8, y + 14, 0, 2, C_ACCENT, C_BG, 214, b);
  static int8_t chk_drawn = -1;                  // the button only when it changes: no flicker each sweep
  if (!l_live || chk_drawn != L.tune_chk) {
    l_fill(L_TUNE_CHK_X, y - 2, L_W - 8 - L_TUNE_CHK_X, 36, L.tune_chk ? C_WARN : C_KEY);
    l_text(L_TUNE_CHK_X + (L_W - 8 - L_TUNE_CHK_X) / 2, y + 8, 1, 2, L.tune_chk ? C_BG : C_TEXT, L.tune_chk ? C_WARN : C_KEY, "CHECK");
    chk_drawn = L.tune_chk;
  }
  y += 44;
#else
  l_text(8, y, 0, 1, C_MUTED, C_BG, "FREQUENCY (TAP TO TYPE)");
  l_fmt_mhz(b, sizeof b, L.tune_f);
  l_textf(8, y + 14, 0, 2, C_ACCENT, C_BG, L_W - 16, b); y += 44;
#endif
  plot_printf(b, sizeof b, "%u kHz", (unsigned)(l_tune_steps[L.tune_step] / 1000));
  l_row(y, "STEP", b, C_TEXT); y += 14;
  plot_printf(b, sizeof b, "%.1f %c j%.1f", ARG_F(L.tune_r), L.tune_x < 0 ? '-' : '+', ARG_F(L.tune_x < 0 ? -L.tune_x : L.tune_x));
  l_row(y, "IMPEDANCE", b, C_TEXT);
  // Meter: 1 to 3, green to 1.5, yellow to 2
#ifdef DT_LITE_LANDSCAPE
  // Landscape: the meter between IMPEDANCE and the keys (at y=200 it would paint over them on every sweep)
  int mx = 8, my = L_KEYS_Y - 38, mw = L_W - 16, mh = 18;
#else
  int mx = 8, my = 200, mw = L_W - 16, mh = 24;
#endif
  float v = L.tune_swr > 0 ? L.tune_swr : 3.0f;
  if (!(v < 3.0f)) v = 3.0f;
  int w = (int)((v - 1.0f) / 2.0f * mw);
  if (w < 2) w = 2;
  if (w > mw) w = mw;
  l_fill(mx, my - 3, mw, 3, C_BG); l_fill(mx, my + mh, mw, 3, C_BG);   // old best marker ends
  l_fill(mx, my, w, mh, l_swr_color(v));                               // bar, then the rest: no clear first
  if (w < mw) l_fill(mx + w, my, mw - w, mh, C_KEY);
  if (L.tune_best > 0 && L.tune_best < 3.0f) l_fill(mx + (int)((L.tune_best - 1.0f) / 2.0f * mw), my - 3, 2, mh + 6, C_TEXT);
  l_text(mx, my + mh + 4, 0, 1, C_MUTED, C_BG, "1"); l_text(mx + mw / 4, my + mh + 4, 1, 1, C_MUTED, C_BG, "1.5");
  l_text(mx + mw / 2, my + mh + 4, 1, 1, C_MUTED, C_BG, "2"); l_text(mx + mw, my + mh + 4, 2, 1, C_MUTED, C_BG, "3+");
  l_keys_plain("MENU", "STEP", "-", "+");
}

#define L_CHART_X 22
#define L_CHART_W (L_W - L_CHART_X - 8)
static void l_chart_screen(void) {
  char b[40];
#ifdef DT_LITE_LANDSCAPE
  l_title("SWR CHART", l_band_title());
#else
  l_title("SWR CHART", dt_band >= 0 ? dt_bands[dt_band].name : NULL);
#endif
#ifdef DT_LITE_LANDSCAPE
  int gx = L_CHART_X, gy = 60, gw = L_CHART_W, gh = L_KEYS_Y - 6 - gy, n = sweep_points;   // below the scale tag, down to just above the keys
#else
  int gx = L_CHART_X, gy = 50, gw = L_CHART_W, gh = 220, n = sweep_points;
#endif
  int16_t grid[4]; pixel_t gcol[4];
#ifdef DT_LITE_LANDSCAPE
  int sc = l_cs_choice ? l_cs_choice - 1 : L.have ? l_cs_auto(l_cs_drawn) : 2;
  if (sc != l_cs_drawn) l_live = false;                       // a new scale: grid and labels too
  l_cs_drawn = sc;
  float top = l_cs_top[sc];
  bool lm = sc == L_CS_LOGMAG;
  int ng = l_cs_lbl[sc][3] ? 4 : 3;
  for (int k = 0; k < ng; k++) {
    grid[k] = gy + gh - 1 - k * (gh - 1) / (ng - 1);
    gcol[k] = k == (lm ? 2 : 1) ? C_MUTED : C_LINE;           // the brighter line: about SWR 2 (-10 dB)
  }
  if (!l_live) {
    l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
    for (int k = 0; k < ng; k++) l_text(gx - 3, grid[k] - 5, 2, 1, C_MUTED, C_BG, l_cs_lbl[sc][k]);
    plot_printf(b, sizeof b, "%s %s", l_cs_choice ? "FIXED" : "AUTO", l_cs_tag[sc]);
    l_text(8, L_BAR_H + 20, 0, 1, C_ACCENT, C_BG, b);
  }
#else
  const float top = 4.0f; const int ng = 4;
  for (int k = 1; k <= 4; k++) {                               // 1 to 4 : 1
    grid[k - 1] = gy + gh - 1 - (k - 1) * (gh - 1) / 3;
    gcol[k - 1] = k == 2 ? C_MUTED : C_LINE;
  }
  if (!l_live) {
    l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
    for (int k = 0; k < 4; k++) {
      plot_printf(b, sizeof b, "%d", k + 1);
      l_text(gx - 6, grid[k] - 5, 2, 1, C_MUTED, C_BG, b);
    }
  }
#endif
  if (L.marker < 0) L.marker = 0;
  if (L.marker >= n) L.marker = n - 1;
  if (L.have && n > 1) {
#ifdef DT_LITE_LANDSCAPE
    if (lm) { l_cv = l_s11_db; l_cv_bot = L_LOGMAG_BOT; }        // l_curve draws dB, -30 to 0
#endif
    l_curve(gx, gy, gw, gh, top, grid, gcol, ng, gx + L.marker * (gw - 2) / (n - 1));
#ifdef DT_LITE_LANDSCAPE
    l_cv = dt_swr_point; l_cv_bot = 1.0f;
#endif
    float v = dt_swr_point(L.marker);
    plot_printf(b, sizeof b, "%.3f MHz", ARG_F((float)getFrequency(L.marker) / 1e6f));
    l_textf(8, L_BAR_H + 6, 0, 1, C_TEXT, C_BG, 100, b);
#ifdef DT_LITE_LANDSCAPE
    if (lm) { float d = l_s11_db(L.marker); if (d < -60.0f) d = -60.0f; plot_printf(b, sizeof b, "%.1f dB", ARG_F(d)); }
    else
#endif
    if (v < 10.0f) plot_printf(b, sizeof b, "SWR %.2f", ARG_F(v)); else strcpy(b, "SWR HIGH");
    l_textf(L_W - 8, L_BAR_H + 4, 2, 2, v < 10.0f ? l_swr_color(v) : C_BAD, C_BG, 120, b);
  } else for (int k = 0; k < ng; k++) l_fill(gx, grid[k], gw, 1, gcol[k]);
  l_keys("MENU", "BAND-", "BAND+", "BANDS");
}

#ifdef DT_LITE_SMITH
// One point of a circle outline, drawn only where it falls inside the chart
#ifdef DT_LITE_LANDSCAPE
// Landscape: the chart in the right half, as big as fits between the title bar and the keys;
// the readouts go in a column on the left
#define L_SM_R  86
#define L_SM_CX (L_W - 8 - L_SM_R)
#define L_SM_CY (L_BAR_H + 2 + L_SM_R)
#else
#define L_SM_CX (L_W / 2)
#define L_SM_CY 166
#define L_SM_R  100
#endif
static int16_t l_sm_box[4];                       // grid dots are drawn only inside this box (x0, y0, x1, y1)
static void l_sm_dot(int x, int y, pixel_t c) {
  int dx = x - L_SM_CX, dy = y - L_SM_CY;
  if (x < l_sm_box[0] || x > l_sm_box[2] || y < l_sm_box[1] || y > l_sm_box[3]) return;
  if (dx * dx + dy * dy <= L_SM_R * L_SM_R + L_SM_R) l_fill(x, y, 1, 1, c);
}
static void l_sm_grow(int x, int y) {              // widen the box to hold a wiped spot (with its edges)
  if (x - 3 < l_sm_box[0]) l_sm_box[0] = x - 3;
  if (y - 3 < l_sm_box[1]) l_sm_box[1] = y - 3;
  if (x + 4 > l_sm_box[2]) l_sm_box[2] = x + 4;
  if (y + 4 > l_sm_box[3]) l_sm_box[3] = y + 4;
}
static void l_sm_circle(int cx, int cy, int r, pixel_t c) {
  for (int x = r, y = 0, e = 1 - r; x >= y; y++) {
    l_sm_dot(cx + x, cy + y, c); l_sm_dot(cx - x, cy + y, c); l_sm_dot(cx + x, cy - y, c); l_sm_dot(cx - x, cy - y, c);
    l_sm_dot(cx + y, cy + x, c); l_sm_dot(cx - y, cy + x, c); l_sm_dot(cx + y, cy - x, c); l_sm_dot(cx - y, cy - x, c);
    if (e < 0) e += 2 * y + 3; else { e += 2 * (y - x) + 5; x--; }
  }
}
// Where a reflection lands on the chart (kept inside the rim)
static void l_sm_xy(int i, int *x, int *y) {
  float re = measured[0][i][0], im = measured[0][i][1], m2 = re * re + im * im;
  if (m2 > 1.0f) { float k = 1.0f / vna_sqrtf(m2); re *= k; im *= k; }
  *x = L_SM_CX + (int)(re * (L_SM_R - 1)); *y = L_SM_CY - (int)(im * (L_SM_R - 1));
}
// The trace now on screen (offsets from the chart's corner). A new sweep wipes only the
// segments that moved, repairs the grid just there and redraws: clearing the chart every
// sweep flickered on the device, and so did redrawing a trace that only shook with noise,
// so a point stays where it is drawn until the reading moves it more than two pixels.
static uint8_t l_sm_old[SWEEP_POINTS_MAX][2];
static uint8_t l_sm_oldn, l_sm_oldm;
static freq_t l_sm_f0, l_sm_f1;
#define L_SM_X0 (L_SM_CX - L_SM_R)
#define L_SM_Y0 (L_SM_CY - L_SM_R)
static void l_sm_seg(const uint8_t *p, const uint8_t *q, pixel_t c) {       // two pixels thick
  int x0 = L_SM_X0 + p[0], y0 = L_SM_Y0 + p[1], dx = q[0] - p[0], dy = q[1] - p[1];
  int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, st = ax > ay ? ax : ay;
  for (int k = 0; k <= st; k++) l_fill(x0 + (st ? dx * k / st : 0), y0 + (st ? dy * k / st : 0), 2, 2, c);
}
static void l_smith_screen(void) {
  char b[40];
  int n = sweep_points;
  bool redraw = !l_live;
#ifdef DT_LITE_LANDSCAPE
  l_title("SMITH CHART", l_band_title());
#else
  l_title("SMITH CHART", dt_band >= 0 ? dt_bands[dt_band].name : NULL);
#endif
  if (L.marker < 0) L.marker = 0;
  if (L.marker >= n) L.marker = n - 1;
  if (!L.have || n < 2) n = 0;
  if (l_sm_f0 != frequency0 || l_sm_f1 != frequency1) { l_sm_oldn = 0; l_sm_f0 = frequency0; l_sm_f1 = frequency1; }
  if (!l_live) {                                    // a full redraw: everything, and nothing to wipe
    l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
    l_sm_box[0] = 0; l_sm_box[1] = 0; l_sm_box[2] = L_W; l_sm_box[3] = L_H;
  } else { l_sm_box[0] = L_W; l_sm_box[1] = L_H; l_sm_box[2] = -1; l_sm_box[3] = -1; }
  // Wipe the parts of the old trace that moved, and remember the new one
  uint8_t om[2] = {0, 0}, os[2] = {0, 0}, prev[2] = {0, 0}, cur[2];
  bool had = l_sm_oldn > 0, pmoved = false;
  if (had) { om[0] = l_sm_old[l_sm_oldm][0]; om[1] = l_sm_old[l_sm_oldm][1]; os[0] = l_sm_old[0][0]; os[1] = l_sm_old[0][1]; }
  for (int i = 0; i < n || i < l_sm_oldn; i++) {
    bool ho = i < l_sm_oldn, moved = true;
    cur[0] = ho ? l_sm_old[i][0] : 0; cur[1] = ho ? l_sm_old[i][1] : 0;
    if (i < n) {
      int x, y;
      l_sm_xy(i, &x, &y);
      x -= L_SM_X0; y -= L_SM_Y0;
      int ex = x - cur[0], ey = y - cur[1];
      moved = !ho || ex > 2 || ex < -2 || ey > 2 || ey < -2;
      if (moved) { l_sm_old[i][0] = x; l_sm_old[i][1] = y; }
    }
    if (ho && i > 0 && (moved || pmoved)) {
      if (l_live) {
        l_sm_seg(prev, cur, C_BG);
        l_sm_grow(L_SM_X0 + prev[0], L_SM_Y0 + prev[1]); l_sm_grow(L_SM_X0 + cur[0], L_SM_Y0 + cur[1]);
      }
      redraw = true;
    }
    if (!ho && i < n) redraw = true;
    prev[0] = cur[0]; prev[1] = cur[1]; pmoved = moved;
  }
  if (had && l_live && (n == 0 || l_sm_oldm != L.marker || om[0] != l_sm_old[L.marker][0] || om[1] != l_sm_old[L.marker][1])) {
    l_fill(L_SM_X0 + om[0] - 2, L_SM_Y0 + om[1] - 2, 5, 5, C_BG); l_sm_grow(L_SM_X0 + om[0], L_SM_Y0 + om[1]); redraw = true;
  }
  if (had && l_live && (n == 0 || os[0] != l_sm_old[0][0] || os[1] != l_sm_old[0][1])) {
    l_fill(L_SM_X0 + os[0] - 1, L_SM_Y0 + os[1] - 1, 3, 3, C_BG); l_sm_grow(L_SM_X0 + os[0], L_SM_Y0 + os[1]); redraw = true;
  }
  l_sm_oldn = n; l_sm_oldm = L.marker;
  if (redraw) {
    // Grid: the rim, the 50 ohm circle, the X = +-50 arcs, the resistance axis, and SWR 2:1
    l_sm_circle(L_SM_CX, L_SM_CY, L_SM_R, C_MUTED);
    l_sm_circle(L_SM_CX + L_SM_R / 2, L_SM_CY, L_SM_R / 2, C_LINE);
    l_sm_circle(L_SM_CX + L_SM_R, L_SM_CY - L_SM_R, L_SM_R, C_LINE);
    l_sm_circle(L_SM_CX + L_SM_R, L_SM_CY + L_SM_R, L_SM_R, C_LINE);
    l_sm_circle(L_SM_CX, L_SM_CY, L_SM_R / 3, C_GOOD);
    if (L_SM_CY >= l_sm_box[1] && L_SM_CY <= l_sm_box[3]) {
      int x0 = L_SM_CX - L_SM_R, x1 = L_SM_CX + L_SM_R;
      if (x0 < l_sm_box[0]) x0 = l_sm_box[0];
      if (x1 > l_sm_box[2] + 1) x1 = l_sm_box[2] + 1;
      if (x1 > x0) l_fill(x0, L_SM_CY, x1 - x0, 1, C_LINE);
    }
  }
  if (n) {
    if (redraw) for (int i = 1; i < n; i++) l_sm_seg(l_sm_old[i - 1], l_sm_old[i], C_ACCENT);
    l_fill(L_SM_X0 + l_sm_old[0][0] - 1, L_SM_Y0 + l_sm_old[0][1] - 1, 3, 3, C_MUTED);               // where the sweep starts
    l_fill(L_SM_X0 + l_sm_old[L.marker][0] - 2, L_SM_Y0 + l_sm_old[L.marker][1] - 2, 5, 5, C_TEXT);  // the marker
    float re = measured[0][L.marker][0], im = measured[0][L.marker][1];
    float d = (1.0f - re) * (1.0f - re) + im * im, v = dt_swr_point(L.marker);
#ifdef DT_LITE_LANDSCAPE
    // Landscape: frequency, SWR, impedance and its sign down the left, beside the chart
    const int sx_ = 8, sw_ = L_SM_CX - L_SM_R - 16, sf_y = L_BAR_H + 6, ss_y = L_BAR_H + 24, sz_y = L_BAR_H + 52, sk_y = L_BAR_H + 66, sk_x = 8, sk_a = 0;
#else
    const int sx_ = L_W - 8, sw_ = 120, sf_y = L_BAR_H + 6, ss_y = L_BAR_H + 4, sz_y = L_BAR_H + 26, sk_y = L_BAR_H + 26, sk_x = L_W - 8, sk_a = 2;
#endif
    plot_printf(b, sizeof b, "%.3f MHz", ARG_F((float)getFrequency(L.marker) / 1e6f));
    l_textf(8, sf_y, 0, 1, C_TEXT, C_BG, 100, b);
    if (v < 10.0f) plot_printf(b, sizeof b, "SWR %.2f", ARG_F(v)); else strcpy(b, "SWR HIGH");
    l_textf(sx_, ss_y, sx_ == 8 ? 0 : 2, 2, v < 10.0f ? l_swr_color(v) : C_BAD, C_BG, sw_, b);
    if (d > 1e-6f) {
      float r = 50.0f * (1.0f - re * re - im * im) / d, x = 100.0f * im / d;
      plot_printf(b, sizeof b, "%.1f %c j%.1f ohm", ARG_F(r), x < 0 ? '-' : '+', ARG_F(x < 0 ? -x : x));
      l_textf(8, sz_y, 0, 1, C_TEXT, C_BG, sx_ == 8 ? sw_ : 140, b);   // landscape: stop short of the chart's rim
      l_textf(sk_x, sk_y, sk_a, 1, C_MUTED, C_BG, 80, x < 0 ? "capacitive" : "inductive");
    } else {                                                                 // a perfect open: no impedance to show
      l_textf(8, sz_y, 0, 1, C_TEXT, C_BG, sx_ == 8 ? sw_ : 140, "");
      l_textf(sk_x, sk_y, sk_a, 1, C_MUTED, C_BG, 80, "");
    }
#ifdef DT_LITE_LANDSCAPE
  } else if (l_live) l_fill(0, L_BAR_H, L_SM_CX - L_SM_R - 4, 62, C_BG);
#else
  } else if (l_live) l_fill(0, L_BAR_H, L_W, 44, C_BG);
#endif
  l_keys("MENU", "BAND-", "BAND+", "BANDS");
}
#endif

static void l_hf_screen(void) {
  char b[24];
  l_title("HF OVERVIEW", NULL);
  if (!l_live) l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  if (!L.hf_ok) {
    l_text(8, 30, 0, 2, C_WARN, C_BG, "No HF calibration");
    l_text(8, 58, 0, 1, C_MUTED, C_BG, "Calibrate HF ALL first.");
    l_keys("MENU", NULL, NULL, "CAL");
    return;
  }
  // SWR 1 to 4 over 1.5-31 MHz, the same chart geometry as SWR Chart (taps too)
#ifdef DT_LITE_LANDSCAPE
  // Landscape: a shorter chart, and the band table across the width in two rows of five
  // above the keys (at y=198 down it ran off the bottom and wrapped onto the title bar)
  const int tab_y = L_KEYS_Y - 26;
  int gx = L_CHART_X, gy = 50, gw = L_CHART_W, gh = tab_y - 22 - gy, n = sweep_points;
#else
  int gx = L_CHART_X, gy = 50, gw = L_CHART_W, gh = 120, n = sweep_points;
#endif
  int16_t grid[4]; pixel_t gcol[4];
  for (int k = 1; k <= 4; k++) {
    grid[k - 1] = gy + gh - 1 - (k - 1) * (gh - 1) / 3;
    gcol[k - 1] = k == 2 ? C_MUTED : C_LINE;
  }
  if (!l_live) {
    for (int k = 0; k < 4; k++) {
      plot_printf(b, sizeof b, "%d", k + 1);
      l_text(gx - 6, grid[k] - 5, 2, 1, C_MUTED, C_BG, b);
    }
    // The HF bands as marks under the chart
    for (int k = 0; k < L_HF_BANDS; k++) {
      int x0 = gx + (int)((float)(dt_band_lo(k) - L_HF_LO) / (L_HF_HI - L_HF_LO) * (gw - 2));
      int x1 = gx + (int)((float)(dt_band_hi(k) - L_HF_LO) / (L_HF_HI - L_HF_LO) * (gw - 2));
      l_fill(x0, gy + gh + 3, x1 - x0 + 2, 5, C_ACCENT);
    }
    l_text(gx, gy + gh + 10, 0, 1, C_MUTED, C_BG, "1.5");
    l_text(gx + gw, gy + gh + 10, 2, 1, C_MUTED, C_BG, "31 MHz");
  }
  if (L.marker < 0) L.marker = 0;
  if (L.marker >= n) L.marker = n - 1;
  if (!L.have || n < 2) { for (int k = 0; k < 4; k++) l_fill(gx, grid[k], gw, 1, gcol[k]); l_keys("MENU", NULL, NULL, "CHECK"); return; }
  l_curve(gx, gy, gw, gh, 4.0f, grid, gcol, 4, gx + L.marker * (gw - 2) / (n - 1));
  float v = dt_swr_point(L.marker);
  plot_printf(b, sizeof b, "%.3f MHz", ARG_F((float)getFrequency(L.marker) / 1e6f));
  l_textf(8, L_BAR_H + 6, 0, 1, C_TEXT, C_BG, 100, b);
  if (v < 10.0f) plot_printf(b, sizeof b, "SWR %.2f", ARG_F(v)); else strcpy(b, "SWR HIGH");
  l_textf(L_W - 8, L_BAR_H + 4, 2, 2, v < 10.0f ? l_swr_color(v) : C_BAD, C_BG, 120, b);
  // Best SWR in each band, two columns of five
  for (int k = 0; k < L_HF_BANDS; k++) {
#ifdef DT_LITE_LANDSCAPE
    int x = 6 + (k % 5) * 61, y = tab_y + (k / 5) * 13, vx = x + 54, vw = 22;   // name left, SWR right (HIGH as HI: five across)
#else
    int x = k < 5 ? 8 : 124, y = 198 + (k % 5) * 16, vx = x + 104, vw = 50;
#endif
    float s = l_hf_best(k);
    l_text(x, y, 0, 1, C_MUTED, C_BG, dt_bands[k].name);   // every time: the first full redraw has no sweep yet
#ifdef DT_LITE_LANDSCAPE
    if (s < 10.0f) plot_printf(b, sizeof b, "%.1f", ARG_F(s)); else strcpy(b, "HI");
#else
    if (s < 10.0f) plot_printf(b, sizeof b, "%.1f", ARG_F(s)); else strcpy(b, "HIGH");
#endif
    l_textf(vx, y, 2, 1, s < 10.0f ? l_swr_color(s) : C_BAD, C_BG, vw, b);
  }
  l_keys("MENU", NULL, NULL, "CHECK");
}

static void l_cable_screen(void) {
  char b[32];
  l_title("CABLE CHECK", NULL);
  l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  int ci = L_CFG_COAX % L_COAX_COUNT;
  bool feet = !(L_CFG_FLAGS & L_FLAG_METRES);
  if (!L.cab_done) {
    l_lines(8, 30, 2, C_TEXT, 26, "Far end open,\nthen MEASURE");
  } else if (!(L.cab.flags & DT_CABLE_VALID) || (L.cab.flags & DT_CABLE_ALIAS)) {
    l_text(8, 30, 0, 2, C_WARN, C_BG, (L.cab.flags & DT_CABLE_ALIAS) ? "Too long" : "No reading");
    l_text(8, 58, 0, 1, C_MUTED, C_BG, (L.cab.flags & DT_CABLE_ALIAS) ? "Too long to measure." : "Calibrate the HF range first.");
  } else if (L.cab.flags & DT_CABLE_LOADED) {
    l_text(8, 30, 0, 2, C_WARN, C_BG, "Far end loaded");
    l_lines(8, 58, 1, C_MUTED, 12, "Take the antenna or load off.\nA very long or lossy cable\nreads this way too.");
  } else {
    float len = 299792458.0f * l_coax[ci].vf * L.cab.delay / 2;
    plot_printf(b, sizeof b, feet ? "%.1f" : "%.2f", ARG_F(feet ? len * 3.28084f : len));
    int w = l_text(8, 26, 0, 5, C_TEXT, C_BG, b);
    l_text(14 + w, 56, 0, 2, C_TEXT, C_BG, feet ? "ft" : "m");
    bool sh = L.cab.flags & DT_CABLE_SHORT;
    l_text(8, 86, 0, 2, sh ? C_WARN : C_GOOD, C_BG, sh ? "SHORT" : "OPEN END");
    if (sh) {
      l_lines(8, 112, 1, C_MUTED, 12, "Should it be open? Then there's\na short at this distance.");
    }
  }
  int y = 150;
  l_hline(y - 6, C_LINE);
  plot_printf(b, sizeof b, "%s  VF %.2f", l_coax[ci].name, ARG_F(l_coax[ci].vf));
  l_row(y, "COAX (jog)", b, C_ACCENT);
  l_text(8, y + 18, 0, 1, C_MUTED, C_BG, "Length uses the coax's VF.");
  l_keys("MENU", "COAX", feet ? "M" : "FT", "MEASURE");
}

static void l_coax_screen(void) {
  char b[40];
  bool feet = !(L_CFG_FLAGS & L_FLAG_METRES);
  const char *u = feet ? "ft" : "m";
  l_title("COAX TEST", NULL);
  if (!l_live || L.cx_step) l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  else l_fill(0, 44, L_W, 62, C_BG);            // a jog step: only the length
  if (L.cx_step == 0) {
    l_text(8, 28, 0, 1, C_MUTED, C_BG, "Real length of the cable (optional)");
    if (L.cx_len10) {
      plot_printf(b, sizeof b, "%d.%d", L.cx_len10 / 10, L.cx_len10 % 10);
      int w = l_text(8, 50, 0, 5, C_TEXT, C_BG, b);
      l_text(14 + w, 80, 0, 2, C_TEXT, C_BG, u);
    } else l_text(8, 66, 0, 2, C_MUTED, C_BG, "Not given");
    int st = l_cx_steps[L.cx_lstep];
    if (st < 10) plot_printf(b, sizeof b, "0.1 %s", u);
    else plot_printf(b, sizeof b, "%d %s", st / 10, u);
    l_row(116, "STEP (TAP TO CHANGE)", b, C_ACCENT);
    l_lines(8, 144, 1, C_TEXT, 14, "Enter the length you measured and\nCoax Test works out its velocity\nfactor (VF). Leave it at 0 to skip:\nthe impedance (Z0) needs no length.");
    l_keys("MENU", "-", "+", "NEXT");
    return;
  }
  if (L.cx_step == 1 || L.cx_step == 2) {
    plot_printf(b, sizeof b, "Step %d of 2", L.cx_step);
    l_text(8, 28, 0, 1, C_MUTED, C_BG, b);
    l_text(8, 48, 0, 1, C_TEXT, C_BG, L.cx_step == 1 ? "Cable on PORT 1 (CH0), far end" : "Now put a SHORT on the far end");
    l_text(8, 70, 0, 4, C_ACCENT, C_BG, L.cx_step == 1 ? "OPEN" : "SHORTED");
    l_text(8, 104, 0, 1, C_MUTED, C_BG, L.cx_step == 1 ? "Nothing on the far end." : "A shorting plug, or the centre");
    if (L.cx_step == 2) l_text(8, 118, 0, 1, C_MUTED, C_BG, "pin tied to the shield.");
    if (L.cx_err) {
      const char *m1 = L.cx_err == L_CX_NOCAL ? "No reading: calibrate HF ALL" : L.cx_err == L_CX_LOADED ? "Far end loaded: take the" :
                       L.cx_err == L_CX_LONG ? "Too long to measure." : L.cx_err == L_CX_SHORTED ? "The far end reads as a short." : "The far end doesn't read as";
      const char *m2 = L.cx_err == L_CX_NOCAL ? "(and VHF/UHF for short cables)." : L.cx_err == L_CX_LOADED ? "antenna or load off." :
                       L.cx_err == L_CX_LONG ? "" : L.cx_err == L_CX_SHORTED ? "Open it (or a fault?) and MEASURE." : "a short. Check it and MEASURE.";
      l_text(8, 150, 0, 1, C_WARN, C_BG, m1);
      l_text(8, 164, 0, 1, C_WARN, C_BG, m2);
    }
    l_keys("BACK", NULL, NULL, "MEASURE");
    return;
  }
  // Results
  l_text(8, 28, 0, 1, C_MUTED, C_BG, "IMPEDANCE (Z0)");
  if (L.cx_z0 > 0) {
    plot_printf(b, sizeof b, L.cx_z0 < 100 ? "%.1f" : "%.0f", ARG_F(L.cx_z0));
    int w = l_text(8, 44, 0, 5, C_TEXT, C_BG, b);
    l_text(14 + w, 74, 0, 2, C_TEXT, C_BG, "ohm");
  } else {
    l_text(8, 52, 0, 2, C_WARN, C_BG, "Couldn't tell");
    l_text(8, 78, 0, 1, C_MUTED, C_BG, "Try a longer cable, or check both ends.");
  }
  int y = 110;
  l_hline(y - 6, C_LINE);
  float len = l_cx_len_m();
  if (len > 0 && L.cx.delay > 0) {
    float vf = 2.0f * len / (299792458.0f * L.cx.delay);
    plot_printf(b, sizeof b, "%.2f", ARG_F(vf));
    l_row(y, "VELOCITY FACTOR", b, vf < 0.3f || vf > 1.0f ? C_WARN : C_ACCENT); y += 16;
    plot_printf(b, sizeof b, "%d.%d %s", L.cx_len10 / 10, L.cx_len10 % 10, u);
    l_row(y, "LENGTH (YOURS)", b, C_TEXT); y += 16;
    if (vf < 0.3f || vf > 1.0f) { l_text(8, y + 4, 0, 1, C_WARN, C_BG, "That VF is unlikely: check the length."); y += 18; }
  } else { l_row(y, "VELOCITY FACTOR", "enter a length", C_MUTED); y += 16; }
  plot_printf(b, sizeof b, "%.1f ns", ARG_F(L.cx.delay * 0.5e9f));
  l_row(y, "DELAY (ONE WAY)", b, C_TEXT); y += 24;
  l_text(8, y, 0, 1, C_MUTED, C_BG, "Z0 from open and short: needs no VF.");
  l_text(8, y + 14, 0, 1, C_MUTED, C_BG, "Most coax is 50 or 75 ohm.");
  l_keys("MENU", feet ? "M" : "FT", NULL, "AGAIN");
}

static void l_cal_step_screen(void) {
  char b[40];
#ifdef DT_LITE_LANDSCAPE
  // Landscape: the instructions on the left, the OPEN / SHORT / LOAD list on the
  // right half, and the warning across the full width underneath both
  const int part_y = 60, how_y = 106, list_x = 196, list_y = 28, val_x = L_W - 8, warn_y = 146;
#else
  const int part_y = 66, how_y = 112, list_x = 16, list_y = 148, val_x = L_W - 16, warn_y = 232;
#endif
  l_title("CALIBRATE", l_cal_label(L.cal_range));
  l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  plot_printf(b, sizeof b, "Step %d of %d", L.cal_step + 1, L_CAL_STEPS);
  l_text(8, 26, 0, 1, C_MUTED, C_BG, b);
  l_text(8, 46, 0, 1, C_TEXT, C_BG, "Attach the");
  l_text(8, part_y, 0, 4, C_ACCENT, C_BG, l_cal_part[L.cal_step]);
#ifdef L_THRU
  // THRU (optional): PORT 1 joined to PORT 2 through the leads S21 will be measured with
  if (L.cal_step == 3) l_lines(8, how_y - 6, 1, C_MUTED, 12, "Join PORT 1 to PORT 2:\nyour two leads and the\nbarrel, then MEASURE.\nSKIP: antennas only.");
  else
#endif
  l_lines(8, how_y, 1, C_MUTED, 12, "On PORT 1 (CH0), finger-tight,\nthen MEASURE.");
  for (int i = 0; i < L_CAL_STEPS; i++) {
    int y = list_y + i * 26;
    pixel_t c = i < L.cal_step ? C_GOOD : i == L.cal_step ? C_ACCENT : C_MUTED;
    l_text(list_x, y, 0, 2, c, C_BG, l_cal_part[i]);
    l_text(val_x, y + 4, 2, 1, c, C_BG, i < L.cal_step ? "done" : i == L.cal_step ? "now" : "");
  }
  if (L.cal_warn) {
    static const char *const looks[5] = {"", "an OPEN", "a SHORT", "a LOAD", "a LOAD"};
    if (L.cal_warn == 5) {
      l_lines(8, warn_y, 1, C_WARN, 12, "OPEN and SHORT read alike:\nredo OPEN.");
    } else if (L.cal_warn == 4) {
      l_lines(8, warn_y, 1, C_WARN, 12, L.cal_step == 2 ? "OPEN and LOAD read alike:\nredo OPEN." : "The OPEN step read a LOAD:\nredo OPEN.");
    } else {
      plot_printf(b, sizeof b, "That reads like %s.", looks[L.cal_warn]);
      l_text(8, warn_y, 0, 1, C_WARN, C_BG, b);
      l_text(8, warn_y + 12, 0, 1, C_WARN, C_BG, "Check the part.");
    }
    l_keys("BACK", L.cal_warn == 5 ? NULL : "IGNORE", NULL, L.cal_warn >= 4 ? "REDO" : "MEASURE");
  } else l_keys("BACK", L_CAL_STEPS == 4 && L.cal_step == 3 ? "SKIP" : NULL, NULL, "MEASURE");
}

static void l_cal_done_screen(void) {
  l_title("CALIBRATE", NULL);
  l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  if (L.cal_bad) {
    l_text(8, 30, 0, 3, C_WARN, C_BG, "Not saved");
    l_lines(8, 70, 1, C_TEXT, 12, "Flash didn't keep the calibration.\nTry again; if it fails again,\nplease open an issue on GitHub.");
  } else {
    l_text(8, 30, 0, 3, C_GOOD, C_BG, "Calibrated");
    l_text(8, 70, 0, 2, C_TEXT, C_BG, l_cal_label(L.cal_range));
    l_lines(8, 96, 1, C_MUTED, 12, "Every band in this range now\nuses it.");
#ifdef L_THRU
    l_text(8, 128, 0, 1, (cal_status & CALSTAT_ET) ? C_GOOD : C_MUTED, C_BG,
           (cal_status & CALSTAT_ET) ? "With THRU: Thru Check can use it." : "No THRU: antennas only.");
#endif
  }
  l_keys("MENU", "REDO", NULL, "CHECK");
}

static void l_about_screen(void) {
  l_title("ABOUT", NULL);
  l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  l_text(8, 28, 0, 3, C_ACCENT, C_BG, "DipStick");
  l_text(8, 62, 0, 2, C_ACCENT, C_BG, "Lite");
  l_text(L_W - 8, 68, 2, 1, C_TEXT, C_BG, DT_LITE_VERSION);
#ifdef DT_LITE_LANDSCAPE
  // This fork's version, under Lite's: the build's VERSION (make ... VERSION=v1.2 for a release;
  // otherwise git describe, so a test build shows its commit)
  l_text(L_W - 8, 82, 2, 1, C_ACCENT, C_BG, "Landscape " VERSION);
#endif
  l_text(8, 86, 0, 1, C_ACCENT, C_BG, "Community built");     // for everyone who tests, reports and sends code
  l_text(8, 99, 0, 1, C_TEXT, C_BG, "by Dude Tested and Friends");
  l_lines(8, 118, 1, C_MUTED, 12, "Free and open source (GPL).\nBuilt on NanoVNA-D by DiSlord,\nfrom the original NanoVNA by edy555.");
  l_lines(8, 160, 1, C_MUTED, 12, "github.com/HamRadioDude/\nNanoVNA-DipStick");
#ifdef DT_LITE_LANDSCAPE
  // Landscape: this build's fork beside the original's link, and the easter egg
  // top right (at the bottom it would sit under the keys)
  // (from y 156: the credits above run under this column as far down as "...by edy555.")
  l_text(176, 156, 0, 1, C_ACCENT, C_BG, "Landscape by Slushy90");
  l_lines(176, 168, 1, C_MUTED, 11, "github.com/Slushy90/\nNanoVNA-DipStick/\nreleases");   // where the builds are
  if (L.about_taps >= 5) {
    l_fill(L_W - 200, 24, 192, 34, C_ACCENT);
    l_text(L_W - 104, 32, 1, 2, C_BG, C_ACCENT, "DUDE APPROVED");
  }
#else
  if (L.about_taps >= 5) {
    l_fill(12, 196, L_W - 24, 40, C_ACCENT);
    l_text(L_W / 2, 206, 1, 2, C_BG, C_ACCENT, "DUDE APPROVED");
  }
#endif
  l_keys("BACK", NULL, NULL, NULL);                 // back to Settings
}

#ifdef L_THRU
//------------------------------------------------------------------------------
// Thru Check screens
//------------------------------------------------------------------------------
#define L_TH_X 40                                // FLEX strip: left edge, top, height
#define L_TH_Y 130
#define L_TH_H 62
static const uint8_t l_th_scales[4] = {1, 3, 10, 30};   // dB from the best reading to the strip's bottom
static float l_s21_point(int i) { return -l_th_loss(i); }
// One strip column: reading i (columns follow the ring, so only the newest two change)
static void l_th_col(int i) {
  int x = L_TH_X + i * 2;
  l_fill(x, L_TH_Y, 2, L_TH_H, C_BG);
  l_fill(x, L_TH_Y, 2, 1, C_LINE); l_fill(x, L_TH_Y + L_TH_H - 1, 2, 1, C_LINE);
  bool full = L.th_n == L_TH_N;
  if (full ? i == L.th_head : i >= L.th_head) return;            // the gap, or not read yet
  float sc = l_th_scales[L.th_sc], base = L.th_base;
  int y = 0, py = -1;
  for (int k = 0; k < 2; k++) {                                  // this reading, then the one before
    int j = i - k;
    if (j < 0 || (k && (full ? j == L.th_head : j >= L.th_head))) break;
    float d = L.th_hist[j] / 8.0f - base;
    if (d < 0) d = 0;
    int yy = L_TH_Y + 1 + (int)(d / sc * (L_TH_H - 3));
    if (yy > L_TH_Y + L_TH_H - 2) yy = L_TH_Y + L_TH_H - 2;
    if (k) py = yy; else y = yy;
  }
  if (py < 0) py = y;
  float d = L.th_hist[i] / 8.0f - base;
  l_fill(x, y < py ? y : py, 2, (y > py ? y - py : py - y) + 2, d > 3.0f ? C_WARN : d > 0.5f ? C_ACCENT : C_GOOD);
}

// CHOKE: the winding (or the coax's shield, end to end) in series from PORT 1 to PORT 2.
// For a series Z between two 50 ohm ports S21 = 100 / (100 + Z), so Z = 100 (1/S21 - 1).
static float l_choke_z(int i) {
  float a = measured[1][i][0], b = measured[1][i][1], m2 = a * a + b * b;
  if (m2 < 1e-12f) m2 = 1e-12f;
  float re = a / m2 - 1.0f, im = -b / m2;
  return 100.0f * vna_sqrtf(re * re + im * im);
}
static float l_choke_log(int i) { float z = l_choke_z(i); return vna_log10f_x_10(z > 1.0f ? z : 1.0f) * 0.1f; }   // log10 of the ohms
static void l_ohms(char *b, int n, float z) {          // 850, 4.2k, 12k
  if (z < 999.5f) plot_printf(b, n, "%d", (int)(z + 0.5f));
  else if (z < 9950.0f) plot_printf(b, n, "%.1fk", ARG_F(z / 1000.0f));
  else plot_printf(b, n, "%dk", (int)(z / 1000.0f + 0.5f));
}
static void l_choke_screen(int sl) {
  char b[40], z1[12];
  int n = sweep_points;
  if (L.marker < 0) L.marker = 0;
  if (L.marker >= n) L.marker = n - 1;
  int gx = 34, gy = 110, gw = L_W - gx - 8, gh = L_KEYS_Y - 4 - gy;
  if (!L.have || n < 2) {
    if (!l_live) l_lines(8, 30, 1, C_MUTED, 14, "Measuring...\nThe choke's winding goes between PORT 1 and\nPORT 2: in series, not across.");
    l_keys("MENU", "RANGE", NULL, "FLEX");
    return;
  }
  int lo = 0, a = -1, z = -1;                  // the least choking point; the span at 1000 ohms or more
  for (int i = 0; i < n; i++) {
    float v = l_choke_z(i);
    if (v < l_choke_z(lo)) lo = i;
    if (v >= 1000.0f) { if (a < 0) a = i; z = i; }
  }
  float zl = l_choke_z(lo), zm = l_choke_z(L.marker);
  l_ohms(b, sizeof b, zm);
  l_textf(96, 24, 2, 3, C_TEXT, C_BG, 90, b);
  if (!l_live) l_text(102, 34, 0, 1, C_TEXT, C_BG, "ohms");
  plot_printf(b, sizeof b, "at %.3f MHz", ARG_F((float)getFrequency(L.marker) / 1e6f));
  l_textf(L_W - 8, 24, 2, 1, C_ACCENT, C_BG, 120, b);
  // At the marker (put it on the band in use): an end-fed's feedline choke wants 1000 ohms
  // or more, 5000 is good. Past 50k it is more likely not joined (S21 near nothing).
  const char *v = zm > 50000.0f ? "OPEN?" : zm >= 5000.0f ? "GOOD" : zm >= 1000.0f ? "OK" : "WEAK";
  l_textf(L_W - 8, 38, 2, 2, zm > 50000.0f ? C_WARN : zm >= 5000.0f ? C_GOOD : zm >= 1000.0f ? C_ACCENT : C_WARN, C_BG, 120, v);
  l_ohms(z1, sizeof z1, zl);
  plot_printf(b, sizeof b, "%s at %.3f", z1, ARG_F((float)getFrequency(lo) / 1e6f));
  l_row(66, "LEAST CHOKING (ohms)", b, C_TEXT);
  if (a < 0) strcpy(b, "nowhere");
  else if (a == 0 && z == n - 1) strcpy(b, "the whole range");
  else plot_printf(b, sizeof b, "%.3f - %.3f MHz", ARG_F((float)getFrequency(a) / 1e6f), ARG_F((float)getFrequency(z) / 1e6f));
  l_row(80, "1000 ohms OR MORE", b, C_TEXT);
  if (!l_live) l_text(8, 94, 0, 1, C_MUTED, C_BG, "Winding in series, PORT 1 to PORT 2.");
  // The graph: ohms on a log scale, 10 to 20k, lines at 1k and 5k
  const float top = 4.3f, bot = 1.0f;          // log10 of 20k and 10
  int16_t grid[2] = {(int16_t)(gy + gh - 2 - (int)((3.699f - bot) / (top - bot) * (gh - 3))),
                     (int16_t)(gy + gh - 2 - (int)((3.0f - bot) / (top - bot) * (gh - 3)))};
  pixel_t gcol[2] = {C_GOOD, C_ACCENT};
  if (!l_live) {
    l_fill(0, gy - 6, gx, gh + 12, C_BG);
    l_text(gx - 3, grid[0] - 5, 2, 1, C_MUTED, C_BG, "5k");
    l_text(gx - 3, grid[1] - 5, 2, 1, C_MUTED, C_BG, "1k");
    l_text(gx - 3, gy + gh - 12, 2, 1, C_MUTED, C_BG, "10");
  }
  l_cv = l_choke_log; l_cv_bot = bot;
  l_curve(gx, gy, gw, gh, top, grid, gcol, 2, gx + L.marker * (gw - 2) / (n - 1));
  l_cv = dt_swr_point; l_cv_bot = 1.0f;
  l_keys("MENU", "RANGE", NULL, "FLEX");
}

static void l_thru_screen(void) {
  char b[40];
  int sl = L.th_sweep ? (l_thru_ok(L.th_slot) ? L.th_slot : -1) : l_thru_slot(L.th_f);
  l_title(L.th_sweep == 2 ? "CHOKE CHECK" : "THRU CHECK", L.th_sweep ? (sl >= 0 ? (sl == L_CUSTOM_SLOT ? "Custom" : sl < L_CAL_PRESETS ? l_cal_ranges[sl].name : "SWEEP") : NULL) : "FLEX");
  if (sl < 0) {                                  // no calibration with a THRU anywhere
    if (l_live) return;                          // nothing on it changes as the unit sweeps
    l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
    l_text(8, 30, 0, 2, C_WARN, C_BG, "No THRU calibration");
    l_lines(8, 64, 1, C_MUTED, 14, "Calibrate a range and do its 4th step,\nTHRU: PORT 1 joined to PORT 2 with\nyour two leads and the barrel.\nThen the leads' loss reads as 0 dB.");
    l_keys("MENU", NULL, NULL, "CAL");
    return;
  }
  if (!l_live) l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
  if (L.th_sweep == 2) { l_choke_screen(sl); return; }
  if (L.th_sweep) {
    // SWEEP: the loss at the marker, the least and most in the range, the 3 dB pass band
    int n = sweep_points;
    if (L.marker < 0) L.marker = 0;
    if (L.marker >= n) L.marker = n - 1;
    int gx = 34, gy = 110, gw = L_W - gx - 8, gh = L_KEYS_Y - 4 - gy;
    if (L.have && n > 1) {
      int lo = 0, hi = 0;
      for (int i = 1; i < n; i++) { float v = l_th_loss(i); if (v < l_th_loss(lo)) lo = i; if (v > l_th_loss(hi)) hi = i; }
      float best = l_th_loss(lo), worst = l_th_loss(hi);
      plot_printf(b, sizeof b, "%.2f", ARG_F(l_th_loss(L.marker)));
      l_textf(96, 24, 2, 3, C_TEXT, C_BG, 90, b);
      if (!l_live) l_text(102, 34, 0, 1, C_TEXT, C_BG, "dB loss");
      plot_printf(b, sizeof b, "at %.3f MHz", ARG_F((float)getFrequency(L.marker) / 1e6f));
      l_textf(L_W - 8, 30, 2, 1, C_ACCENT, C_BG, 120, b);
      plot_printf(b, sizeof b, "%.2f dB at %.3f", ARG_F(best), ARG_F((float)getFrequency(lo) / 1e6f));
      l_row(58, "LEAST LOSS", b, C_TEXT);
      plot_printf(b, sizeof b, "%.2f dB at %.3f", ARG_F(worst), ARG_F((float)getFrequency(hi) / 1e6f));
      l_row(72, "MOST LOSS", b, C_TEXT);
      int a = lo, z = lo;                       // 3 dB either side of the least loss
      while (a > 0 && l_th_loss(a - 1) <= best + 3.0f) a--;
      while (z < n - 1 && l_th_loss(z + 1) <= best + 3.0f) z++;
      if (a == 0 && z == n - 1) strcpy(b, "the whole range");
      else plot_printf(b, sizeof b, "%.3f - %.3f MHz", ARG_F((float)getFrequency(a) / 1e6f), ARG_F((float)getFrequency(z) / 1e6f));
      l_row(86, "WITHIN 3 dB (PASS BAND)", b, C_TEXT);
      // Scale: 0 dB near the top, the bottom the smallest of 3, 10, 30, 60 dB that fits
      float bot = worst < 2.7f ? 3.0f : worst < 9.0f ? 10.0f : worst < 27.0f ? 30.0f : 60.0f;
      static float drawn;
      if (bot != drawn) { drawn = bot; l_fill(0, gy - 6, gx, gh + 12, C_BG); }
      int16_t grid[3] = {(int16_t)(gy + 1 + (int)(0.5f / (bot + 0.5f) * (gh - 3))), (int16_t)(gy + 1 + (int)(3.5f / (bot + 0.5f) * (gh - 3))), (int16_t)(gy + gh - 2)};
      pixel_t gcol[3] = {C_MUTED, C_LINE, C_LINE};
      l_text(gx - 3, grid[0] - 5, 2, 1, C_MUTED, C_BG, "0");
      if (grid[1] - grid[0] >= 12) l_text(gx - 3, grid[1] - 5, 2, 1, C_MUTED, C_BG, "-3");
      plot_printf(b, sizeof b, "-%d", (int)bot);
      l_text(gx - 3, grid[2] - 7, 2, 1, C_MUTED, C_BG, b);
      l_cv = l_s21_point; l_cv_bot = -bot;
      l_curve(gx, gy, gw, gh, 0.5f, grid, gcol, 3, gx + L.marker * (gw - 2) / (n - 1));
      l_cv = dt_swr_point; l_cv_bot = 1.0f;
    } else if (!l_live) l_text(8, 30, 0, 1, C_MUTED, C_BG, "Measuring...");
    l_keys("MENU", "RANGE", NULL, "CHOKE");
    return;
  }
  // FLEX: the loss now (big), the verdict, best and worst since RESET, the strip
  if (!l_live) l_text(159, 54, 0, 2, C_TEXT, C_BG, "dB");
  if (L.have) {                                  // four characters at most: the huge digits are wide
    float v = L.th_loss;
    if (v < 0 && v > -0.05f) v = 0;              // just below 0 after a THRU calibration: noise, not gain
    if (v >= 99.5f) strcpy(b, "HIGH");
    else if (v <= -9.5f) plot_printf(b, sizeof b, "%d", (int)(v - 0.5f));          // -12
    else plot_printf(b, sizeof b, v < 0 || v >= 9.995f ? "%.1f" : "%.2f", ARG_F(v));  // -2.5, 12.3, 0.30
    l_textf(155, 24, 2, 5, C_TEXT, C_BG, 151, b);        // "0.00", the widest, is 150 pixels
  }
  float drop = L.have ? L.th_max - L.th_base : 0;
  if (drop < 0) drop = 0;
  const char *v = "", *sub = "";
  pixel_t vc = C_MUTED;
  if (L.have && L.th_loss > 40.0f) { v = "NO SIGNAL"; vc = C_WARN; sub = "Open, or not joined."; }
  else if (L.have && drop >= 3.0f) { v = "DROPOUT"; vc = C_WARN; sub = "It dropped out."; }
  else if (L.have && drop >= 0.5f) { v = "WOBBLE"; vc = C_ACCENT; sub = "Loss came and went."; }
  else if (L.have) { v = "STEADY"; vc = C_GOOD; sub = "Flex it and watch."; }
  l_textf(L_W - 8, 28, 2, 2, vc, C_BG, 120, v);
  l_textf(L_W - 8, 56, 2, 1, C_MUTED, C_BG, 120, sub);
  if (!l_live) l_hline(80, C_LINE);
  l_fmt_mhz(b, sizeof b, L.th_f);
  l_row(84, "FREQUENCY (TAP OR JOG)", b, C_ACCENT);
  if (L.have) plot_printf(b, sizeof b, drop >= 9.95f ? "%.1f dB" : "%.2f dB", ARG_F(drop)); else b[0] = 0;
  l_row(98, "WORST DROP SINCE RESET", b, drop >= 3.0f ? C_WARN : drop >= 0.5f ? C_ACCENT : C_TEXT);
  if (L.have) plot_printf(b, sizeof b, L.th_max >= 9.95f ? "%.1f to %.1f dB" : "%.2f to %.2f dB", ARG_F(L.th_min), ARG_F(L.th_max)); else b[0] = 0;
  l_row(112, "LOSS, BEST TO WORST", b, C_TEXT);
  // The strip, its scale the smallest that holds the worst drop (it only grows till RESET)
  int sc = L.th_sc;
  while (sc < 3 && drop > 0.9f * l_th_scales[sc]) sc++;
  if (sc != L.th_sc || !l_live || L.th_full) {
    L.th_sc = sc; L.th_full = 0;
    l_fill(0, L_TH_Y - 4, L_TH_X, L_TH_H + 8, C_BG);
    l_text(L_TH_X - 4, L_TH_Y - 4, 2, 1, C_MUTED, C_BG, "0");
    plot_printf(b, sizeof b, "-%d", l_th_scales[sc]);
    l_text(L_TH_X - 4, L_TH_Y + L_TH_H - 10, 2, 1, C_MUTED, C_BG, b);
    for (int i = 0; i < L_TH_N; i++) l_th_col(i);
  } else if (L.th_n) {                           // a sweep: the newest reading and the gap after it
    l_th_col((L.th_head + L_TH_N - 1) % L_TH_N);
    l_th_col(L.th_head);
  }
  l_keys("MENU", "RESET", "FREQ", "SWEEP");
}
#endif

static void l_keypad_screen(void) {
  l_title(L.kp_target == 2 ? "CUSTOM: START" : L.kp_target == 3 ? "CUSTOM: END" : L.kp_target == L_KP_THRU ? "ENTER FREQUENCY" : L.kp_target ? "ENTER TARGET" : "ENTER FREQUENCY", NULL);
  if (!l_live) {
    l_fill(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H, C_BG);
    for (int i = 0; i < 12; i++) {
      int x = L_KP_X + (i % 3) * L_KP_COL_W, y = L_KP_Y + (i / 3) * L_KP_ROW_H;
      char t[2] = {l_kp_keys[i], 0};
      l_fill(x + 2, y + 2, L_KP_COL_W - 4, L_KP_ROW_H - 4, C_KEY);
      l_text(x + L_KP_COL_W / 2, y + (L_KP_ROW_H - 20) / 2, 1, 2, C_TEXT, C_KEY, t);
    }
  }
#ifdef DT_LITE_LANDSCAPE
  // The number, right-aligned against the pad; the help or error message under it,
  // on two lines, redrawn only when it changes (the pad stays up while Tune sweeps)
  static const char *kp_msg;
  static char from[64];
  const char *m = "Type it, then" L_NL "press kHz" L_NL "or MHz.";
  if (L.kp_target == 3) {                         // custom range: the start already typed
    plot_printf(from, sizeof from, "From %u.%03u MHz.\nType the end.", (unsigned)(L.kp_lo / 1000000), (unsigned)(L.kp_lo / 1000 % 1000));
    m = from;
  } else if (L.kp_target == 2 && dt_custom_hi) {  // a range is set: what BACK keeps
    plot_printf(from, sizeof from, "Now %u.%03u-%u.%03u\nType the start,\nor KEEP it.",
                (unsigned)(dt_custom_lo / 1000000), (unsigned)(dt_custom_lo / 1000 % 1000), (unsigned)(dt_custom_hi / 1000000), (unsigned)(dt_custom_hi / 1000 % 1000));
    m = from;
  }
  if (L.kp_err) m = L.kp_err;
  l_textf(L_KP_X - 8, 40, 2, 3, C_TEXT, C_BG, L_KP_X - 12, L.kp);
  if (!l_live || m != kp_msg) {
    l_fill(0, 90, L_KP_X, 60, C_BG);
    l_lines(8, 92, 1, L.kp_err ? C_WARN : C_MUTED, 18, m);
    kp_msg = m;
  }
#else
  l_textf(L_W - 10, 30, 2, 3, C_TEXT, C_BG, L_W - 20, L.kp);
  const char *hint = "Type it, then press kHz or MHz.";
  char from[40];
  if (L.kp_target == 3) { plot_printf(from, sizeof from, "From %u.%03u MHz. Type the end.", (unsigned)(L.kp_lo / 1000000), (unsigned)(L.kp_lo / 1000 % 1000)); hint = from; }
  l_textf(8, 68, 0, 1, L.kp_err ? C_WARN : C_MUTED, C_BG, L_W - 16, L.kp_err ? L.kp_err : hint);
#endif
#ifdef DT_LITE_LANDSCAPE
  // A Custom range already set: the way out keeps it, and says so
  l_keys((L.kp_target == 2 || L.kp_target == 3) && dt_custom_hi ? "KEEP" : "BACK", L.kp_target == 1 ? "RESET" : NULL, "kHz", "MHz");
#else
  l_keys("BACK", L.kp_target == 1 ? "RESET" : NULL, "kHz", "MHz");    // RESET: the target back to the MODE's frequency
#endif
}

static void l_render(void) {
  l_live = !L.dirty;                     // only a sweep or a value change: no clear, no flash
  L.dirty = L.live = false;
  switch (L.view) {
    case LV_MENU:      l_list("DIPSTICK LITE", LM_MAIN_N, l_menu_label, l_menu_value); l_keys(NULL, "UP", "DOWN", "OPEN"); break;
    case LV_SETTINGS:  l_list("SETTINGS", LM_SET_N, l_set_label, l_set_value); l_keys("MENU", "UP", "DOWN", "OPEN"); break;
    case LV_BANDS:     l_list("BANDS", DT_BANDS_ALL, l_band_label, l_band_value);
                       if (L.sel == DT_BAND_CUSTOM && dt_custom_hi) {   // CHANGE is easy to miss: say what it does, in place of MORE ABOVE
                         int sy = L_BAR_H + L_ROWS * L_ROW_H;
#ifdef DT_LITE_LANDSCAPE
                         // Landscape: one short strip; on the right, clear of the arrow over UP
                         l_fill(L_W / 2, sy, L_W / 2, L_KEYS_Y - sy, C_BG);
                         l_text(L_W - 8, sy, 2, 1, C_ACCENT, C_BG, "CHANGE types a new range.");
#else
                         l_fill(0, sy, L_W, L_KEYS_Y - sy, C_BG);
                         l_text(12, sy + 6, 0, 1, C_ACCENT, C_BG, "CHANGE types a new range.");
#endif
                       }
                       l_keys("MENU", "UP", L.sel == DT_BAND_CUSTOM && dt_custom_hi ? "CHANGE" : "DOWN", "OPEN"); break;
#ifdef DT_LITE_LANDSCAPE
    case LV_CAL_SETUP: l_vcol = l_cal_vcol; l_list("CALIBRATE", L_CAL_ROWS, l_cal_label, l_cal_value); l_vcol = NULL; l_keys("MENU", "UP", "DOWN", "START"); break;
#else
    case LV_CAL_SETUP: l_list("CALIBRATE", L_CAL_ROWS, l_cal_label, l_cal_value); l_keys("MENU", "UP", "DOWN", "START"); break;
#endif
    case LV_CHECK:     l_check_screen(); break;
    case LV_TUNE:      l_tune_screen(); break;
    case LV_CHART:     l_chart_screen(); break;
#ifdef DT_LITE_SMITH
    case LV_SMITH:     l_smith_screen(); break;
#endif
    case LV_CABLE:     l_cable_screen(); break;
#ifdef L_THRU
    case LV_THRU:      l_thru_screen(); break;
#endif
    case LV_COAX:      l_coax_screen(); break;
    case LV_CAL_STEP:  l_cal_step_screen(); break;
    case LV_CAL_DONE:  l_cal_done_screen(); break;
    case LV_ABOUT:     l_about_screen(); break;
    case LV_HF:        l_hf_screen(); break;
    case LV_KEYPAD:    l_keypad_screen(); break;
  }
}

//------------------------------------------------------------------------------
// Input: jog (up/down/push, long push = back), soft keys and taps
//------------------------------------------------------------------------------
static int l_list_len(void) {
  return L.view == LV_MENU ? LM_MAIN_N : L.view == LV_SETTINGS ? LM_SET_N : L.view == LV_BANDS ? DT_BANDS_ALL : L.view == LV_CAL_SETUP ? L_CAL_ROWS : 0;
}

static void l_open_check(void) {
  if (dt_band < 0) { l_go(LV_BANDS, 5); return; }
  l_open_band(dt_band);
  l_go(LV_CHECK, 0);
}

static void l_back(void) {
  switch (L.view) {
    case LV_TUNE: l_tune_leave(); l_go(LV_MENU, LM_TUNE); break;
    case LV_HF: if (dt_band >= 0) dt_select_band(dt_band); l_go(LV_MENU, LM_HF); break;
    case LV_CAL_STEP: if (dt_band >= 0) dt_select_band(dt_band); l_go(LV_CAL_SETUP, L.cal_range); break;
#ifdef L_THRU
    case LV_THRU: l_th_leave(); l_go(LV_MENU, LM_THRU); break;
    case LV_KEYPAD: if (L.kp_target == L_KP_THRU) { l_go(LV_THRU, 0); break; }
      if ((L.kp_target == 2 || L.kp_target == 3) && dt_custom_hi) { l_open_band(DT_BAND_CUSTOM); l_go(L.kp_ret, 0); break; }   // KEEP: the range there is
#else
    case LV_KEYPAD:
#endif
      l_go(L.kp_target >= 2 ? LV_BANDS : L.kp_target ? LV_CHECK : LV_TUNE, L.kp_target >= 2 ? DT_BAND_CUSTOM : 0); break;   // (Tune Mode keeps running under its number pad)
    case LV_COAX:
      if (L.cx_step == 1 || L.cx_step == 2) { L.cx_step--; L.cx_err = 0; L.dirty = true; break; }
      l_go(LV_MENU, LM_COAX); break;
    case LV_SETTINGS: l_go(LV_MENU, LM_SET); break;
    case LV_ABOUT: l_go(LV_SETTINGS, LM_ABOUT - LM_GEN); break;
    case LV_CABLE: l_save_coax(); l_go(LV_MENU, LM_CABLE); break;
    case LV_BANDS: case LV_CHECK: case LV_CHART: case LV_SMITH: case LV_CAL_SETUP: case LV_CAL_DONE:
      l_go(LV_MENU, L.view == LV_CHECK ? LM_CHECK : L.view == LV_CHART ? LM_CHART : L.view == LV_SMITH ? LM_SMITH :
                    L.view == LV_BANDS ? LM_CHECK : LM_CAL);
      break;
    default: break;
  }
}

// The stock screens Lite still shows (ui.c: touch calibration and test,
// firmware update) are landscape: turn the screen for them and back
void dtl_ui_landscape(bool on) {
  if (on) { lcd_set_rotation(0); return; }
  l_rotate();
  L.dirty = true;
}
// The message box (ui.c) is drawn over the portrait screen: redraw it afterwards
void dtl_ui_redraw(void) { L.dirty = true; }
static void l_select(void) {
  switch (L.view) {
    case LV_MENU: case LV_SETTINGS:
      switch (L.view == LV_SETTINGS ? LM_GEN + L.sel : L.sel) {
        case LM_CHECK: l_open_check(); break;
        case LM_TUNE:  l_tune_open(); break;
        case LM_CHART: if (dt_band < 0) { l_go(LV_BANDS, 5); break; } l_open_band(dt_band); l_go(LV_CHART, 0); break;
#ifdef DT_LITE_SMITH
        case LM_SMITH: if (dt_band < 0) { l_go(LV_BANDS, 5); break; } l_open_band(dt_band); l_go(LV_SMITH, 0); break;
#endif
        case LM_HF:    l_hf_open(); break;
        case LM_CABLE: L.saved_coax = L_CFG_COAX; L.cab_done = 0; l_go(LV_CABLE, 0); break;
        case LM_COAX:  L.cx_step = 0; L.cx_err = 0; if (!L.cx_lstep) L.cx_lstep = 1; l_go(LV_COAX, 0); break;
#ifdef L_THRU
        case LM_THRU:  l_th_open(); break;
#endif
        case LM_CAL:   l_go(LV_CAL_SETUP, 0); break;
        case LM_SET:   l_go(LV_SETTINGS, 0); break;
        case LM_GEN:   config._band_mode = (config._band_mode + 1) % 3; si5351_set_band_mode(config._band_mode); config_save(); L.dirty = true; break;
        case LM_ROT:   L_CFG_FLAGS ^= L_FLAG_ROT_ALT; config_save(); l_rotate(); L.dirty = true; break;
        case LM_JOG:   L_CFG_FLAGS ^= L_FLAG_JOG_REV; config_save(); L.dirty = true; break;
        case LM_PWR:   L_CFG_BAND ^= L_BAND_PWR_MENU; config_save(); L.dirty = true; break;
        case LM_ITU: {
          int r = dt_itu >= DT_ITU_R3 ? DT_ITU_R1 : dt_itu + 1;
          l_itu_store(r);
          dt_itu_apply(r);
          if (dt_band >= 0) dt_select_band(dt_band);
          config_save();
          L.dirty = true;
          break;
        }
        case LM_LINK:  apply_VNA_mode(VNA_MODE_CONNECTION, VNA_MODE_TOGGLE); config_save(); L.dirty = true; break;   // also moves the shell over
        case LM_TOUCH:
          // Started by a tap, the finger is still on the row: let it lift first, or the
          // stock routine takes that same tap as its first point and shows only the
          // second (issue #19). It runs in landscape and turns back (dtl_ui_landscape).
          l_touch_wait_up();
          ui_touch_cal_exec();
          config_save();                             // (it was lost at power-off unless another setting was changed)
          L.dirty = true; break;
        case LM_DFU:                                 // first press asks, second goes dark for a flash
          if (!L.dfu_armed) { L.dfu_armed = 1; L.dirty = true; break; }
#ifdef __DFU_SOFTWARE_MODE__
          ui_enter_dfu();
#endif
          break;
        case LM_ABOUT: l_go(LV_ABOUT, 0); break;
      }
      break;
    case LV_BANDS:
#ifdef DT_LITE_LANDSCAPE
      if (L.sel == DT_BAND_CUSTOM) { l_kp_open(2); break; }   // Custom: type a range (BACK keeps the one there is)
#else
      if (L.sel == DT_BAND_CUSTOM && !dt_custom_hi) { l_kp_open(2); break; }   // nothing typed yet: type it
#endif
      l_open_band(L.sel); l_go(LV_CHECK, 0); break;
    case LV_CAL_SETUP:
      if (L.sel == L_CAL_PRESETS && !dt_custom_hi) { l_kp_open(2); break; }
      l_cal_begin(L.sel); break;
    case LV_CAL_STEP:
      if (L.cal_warn >= 4) { L.cal_step = 0; L.cal_warn = 0; L.dirty = true; }
      else l_cal_measure();
      break;
    case LV_CAL_DONE: l_open_check(); break;
    case LV_CHECK: dt_mode_cycle(1); L.dirty = true; break;   // jog push: next MODE (long push or MENU: back)
    case LV_CHART: case LV_SMITH: case LV_ABOUT: l_back(); break;
    case LV_HF: l_hf_zoom(); break;
    case LV_KEYPAD: l_kp_enter(1000000); break;  // jog push: MHz
    case LV_TUNE: L.tune_step = (L.tune_step + 1) % L_TUNE_STEPS; L.live = true; break;
    case LV_CABLE: l_cable_measure(); break;
#ifdef L_THRU
    case LV_THRU:                                // jog push: FLEX RESET; SWEEP: FLEX at the marker
      if (L.th_sweep) { L.th_f = getFrequency(L.marker); L.th_sweep = 0; l_th_apply(); }
      else l_th_reset();
      break;
#endif
    case LV_COAX:                                // jog push: the main key
      if (L.cx_step == 0) { L.cx_step = 1; L.dirty = true; }
      else if (L.cx_step == 1) l_cx_open();
      else if (L.cx_step == 2) l_cx_short();
      else l_back();
      break;
  }
}

static void l_move(int dir) {
  int n = l_list_len();
  if (n) { L.sel = (L.sel + n + dir) % n; L.dfu_armed = 0; L.dirty = true; return; }
  switch (L.view) {
    case LV_CHECK: {  // Match the H4: jog adjusts TARGET, touch keys select bands.
      if (dt_band < 0 || frequency1 <= frequency0) break;
      freq_t step = (dt_band_hi(dt_band) - dt_band_lo(dt_band)) / 50;
      if (!step) step = 1;
      freq_t t = dt_target_freq ? dt_target_freq : get_sweep_frequency(ST_CENTER);
      if (t < frequency0 || t > frequency1) break;
      if (dir > 0) t += step < frequency1 - t ? step : frequency1 - t;
      if (dir < 0) t -= step < t - frequency0 ? step : t - frequency0;
      if (dt_target_freq != t) { dt_target_freq = t; L.live = true; }
      break;
    }
    case LV_CHART: case LV_SMITH: case LV_HF: L.marker += dir * (sweep_points > 60 ? 2 : 1); L.live = true; break;
    case LV_TUNE: {
#ifdef DT_LITE_LANDSCAPE
      if (L.tune_chk) { L.tune_chk = 0; L.live = true; }
#endif
      freq_t st = l_tune_steps[L.tune_step], f = L.tune_f;
      if (dir > 0 && f + st <= FREQUENCY_MAX) f += st;
      if (dir < 0 && f >= FREQUENCY_MIN + st) f -= st;
      if (f != L.tune_f) { L.tune_f = f; l_tune_apply(); }
      break;
    }
    case LV_CABLE: L_CFG_COAX = (L_CFG_COAX + L_COAX_COUNT + dir) % L_COAX_COUNT; L.dirty = true; break;
#ifdef L_THRU
    case LV_THRU:                                // FLEX: 1 MHz steps (10 above 100 MHz), within a THRU; SWEEP: the marker
      if (L.th_sweep) { L.marker += dir * 2; L.live = true; break; }
      {
        freq_t st = L.th_f >= 100000000 ? 10000000 : 1000000, f = L.th_f / st * st;
        if (dir > 0) f += st; else if (f == L.th_f && f >= st) f -= st;
        if (l_thru_slot(f) >= 0) { L.th_f = f; l_th_apply(); }
      }
      break;
#endif
    case LV_COAX:
      if (L.cx_step == 0) {
        int v = L.cx_len10 + dir * l_cx_steps[L.cx_lstep];
        if (v < 0) v = 0;
        if (v > 9999) v = 9999;
        L.cx_len10 = v; L.live = true;
      }
      break;
    default: break;
  }
}

// UP/DOWN keys on a list: a whole page at a time, onto the page's first row,
// so a long list is a press or two and a tap. Pages wrap round. UP from a page
// the jog has scrolled part way goes to the start of that page first. A list
// that fits on one page keeps one row per press; the jog always moves one row.
static void l_page(int dir) {
  int n = l_list_len();
  if (n <= L_ROWS) { l_move(dir); return; }
  int pages = (n + L_ROWS - 1) / L_ROWS, p = L.top / L_ROWS;
  if (dir > 0) p = (p + 1) % pages;
  else if (L.top % L_ROWS == 0) p = (p + pages - 1) % pages;
  L.top = p * L_ROWS; L.sel = L.top; L.dfu_armed = 0; L.dirty = true;
}

static void l_key(int k) {
  int n = l_list_len();
  if (n) {                                         // lists: MENU (not on the main menu), UP, DOWN, the action
    if (k == 0) l_back();
    if (k == 1) l_page(-1);
    if (k == 2) { if (L.view == LV_BANDS && L.sel == DT_BAND_CUSTOM && dt_custom_hi) l_kp_open(2); else l_page(1); }   // CHANGE
    if (k == 3) l_select();
    return;
  }
  switch (L.view) {
    case LV_CHECK: case LV_CHART: case LV_SMITH:    // MENU, BAND-, BAND+, BANDS (CAL when not calibrated)
      if (k == 0) l_back();
      if (k == 1) l_band_step(-1);
      if (k == 2) l_band_step(1);
      if (k == 3) { if (L.view == LV_CHECK && !l_cal_ok()) l_go(LV_CAL_SETUP, 0); else l_go(LV_BANDS, dt_band >= 0 ? dt_band : 0); }
      break;
    case LV_TUNE:                                   // MENU, STEP, -, +
#ifdef DT_LITE_LANDSCAPE
      if (L.tune_chk) { L.tune_chk = 0; L.live = true; }
#endif
      if (k == 0) l_back();
      if (k == 1) { L.tune_step = (L.tune_step + 1) % L_TUNE_STEPS; L.live = true; }
      if (k == 2) l_move(-1);
      if (k == 3) l_move(1);
      break;
    case LV_CABLE:                                  // MENU, COAX, M or FT, MEASURE
      if (k == 0) l_back();
      if (k == 1) l_move(1);
      if (k == 2) { L_CFG_FLAGS ^= L_FLAG_METRES; config_save(); L.saved_coax = L_CFG_COAX; L.dirty = true; }
      if (k == 3) l_cable_measure();
      break;
    case LV_COAX:
      if (L.cx_step == 0) {
        if (k == 0) { l_back(); break; }           // MENU (STEP: tap the STEP row)
        if (k == 1) l_move(-1);
        if (k == 2) l_move(1);
        if (k == 3) l_select();
      } else if (L.cx_step < 3) {
        if (k == 0) l_back();
        if (k == 3) l_select();
      } else {                                     // MENU, M or FT, -, AGAIN
        if (k == 0) l_go(LV_MENU, LM_COAX);
        if (k == 3) { L.cx_step = 0; L.dirty = true; }
        if (k == 1) {                            // units: keep the length the same
          float m = l_cx_len_m();
          L_CFG_FLAGS ^= L_FLAG_METRES; config_save();
          float v = (L_CFG_FLAGS & L_FLAG_METRES) ? m : m * 3.28084f;
          L.cx_len10 = (int16_t)(v * 10.0f + 0.5f);
          L.dirty = true;
        }
      }
      break;
    case LV_CAL_STEP:
      if (k == 0) l_back();
      if (k == 1 && L.cal_warn && L.cal_warn != 5) l_cal_advance();
#ifdef L_THRU
      else if (k == 1 && L.cal_step == 3) l_cal_advance();      // SKIP the THRU
#endif
      if (k == 3) l_select();
      break;
    case LV_CAL_DONE:                               // MENU, REDO, -, CHECK
      if (k == 0) l_back();
      if (k == 1) l_cal_begin(L.cal_range);
      if (k == 3) l_open_check();
      break;
    case LV_ABOUT: if (k == 0) l_back(); break;
#ifdef L_THRU
    case LV_THRU:                                   // MENU, RESET or RANGE, FREQ, SWEEP or FLEX (CAL with no THRU)
      if (k == 0) { l_back(); break; }
      if (L.th_sweep ? !l_thru_ok(L.th_slot) : l_thru_slot(L.th_f) < 0) { if (k == 3) l_go(LV_CAL_SETUP, 0); break; }
      if (k == 1) { if (L.th_sweep) { L.th_slot = l_thru_next(L.th_slot); l_th_apply(); } else l_th_reset(); }
      if (k == 2 && !L.th_sweep) l_kp_open(L_KP_THRU);
      if (k == 3) {                                  // FLEX -> SWEEP -> CHOKE -> FLEX (at the marker)
        if (L.th_sweep == 2) l_select();
        else if (L.th_sweep == 1) { L.th_sweep = 2; L.dirty = true; }   // the same sweep, shown as ohms
        else { L.th_sweep = 1; l_th_apply(); }
      }
      break;
#endif
    case LV_KEYPAD:                                 // BACK, RESET (the target only), kHz, MHz
      if (k == 0) l_back();
      if (k == 1 && L.kp_target == 1) { dt_mode_apply(); l_go(LV_CHECK, 0); }
      if (k == 2) l_kp_enter(1000);
      if (k == 3) l_kp_enter(1000000);
      break;
    case LV_HF:                                     // MENU, -, -, CHECK (CAL when there is no HF calibration)
      if (k == 0) l_back();
      if (k == 3) l_hf_zoom();
      break;
  }
}

static void l_touch(int x, int y) {
  if (y >= L_KEYS_Y) { l_key(l_key_slot(x * 4 / L_W)); return; }   // screen position to key (see l_keys5)
  int n = l_list_len();
  if (n && y >= L_BAR_H) {
    // only the rows on screen: under the last one, above the keys, is not a row
    int r = (y - L_BAR_H) / L_ROW_H, i = L.top + r;
    if (r < L_ROWS && i < n) { if (L.sel != i) L.dfu_armed = 0; L.sel = i; l_select(); }
    return;
  }
  if (L.view == LV_ABOUT) { if (L.about_taps < 5 && ++L.about_taps == 5) L.dirty = true; return; }
#ifdef DT_LITE_LANDSCAPE
  // "Custom" in the title bar of Antenna Check or a chart: type a new range
  if (y < L_BAR_H && dt_band == DT_BAND_CUSTOM && (L.view == LV_CHECK || L.view == LV_CHART || L.view == LV_SMITH)) { l_kp_open(2); return; }
#endif
  if (L.view == LV_KEYPAD) {
    if (y >= L_KP_Y && x >= L_KP_X) {
      int r = (y - L_KP_Y) / L_KP_ROW_H, c = (x - L_KP_X) / L_KP_COL_W;
      if (r > 3) r = 3;
      if (c > 2) c = 2;
      l_kp_press(l_kp_keys[r * 3 + c]);
    }
    return;
  }
#ifdef DT_LITE_LANDSCAPE
  if (L.view == LV_TUNE && y >= 84 && y < 126 && x >= L_TUNE_CHK_X - 4) { l_tune_check(); return; }
  if (L.view == LV_TUNE && L.tune_chk) { L.tune_chk = 0; L.live = true; }   // any other tap: not moving Custom
#endif
  if (L.view == LV_TUNE && y >= 88 && y < 132) { l_kp_open(0); return; }
#ifdef L_THRU
  if (L.view == LV_THRU && !L.th_sweep && y >= 80 && y < 96 && l_thru_slot(L.th_f) >= 0) { l_kp_open(L_KP_THRU); return; }
#endif   // tap FREQUENCY: type it
#ifdef DT_LITE_LANDSCAPE
  if (L.view == LV_TUNE && y >= 132 && y < 146) { L.tune_step = (L.tune_step + 1) % L_TUNE_STEPS; L.live = true; return; }   // tap STEP: next step, as the key does
#endif
  if (L.view == LV_CHECK) {
    // TARGET at y=116, MODE just under it (same layout as l_check_screen)
#ifdef DT_LITE_LANDSCAPE
    // Landscape: taller zones, split halfway between the two rows (TARGET text 116-126,
    // MODE 130-140); MODE runs on down over the advice, where nothing else is tapped
    if (y >= 106 && y < 128) { l_kp_open(1); return; }                     // tap TARGET: type it
    if (y >= 128 && y < 150) { dt_mode_cycle(1); L.dirty = true; return; }
#else
    if (y >= 116 && y < 130) { l_kp_open(1); return; }                     // tap TARGET: type it
    if (y >= 130 && y < 146) { dt_mode_cycle(1); L.dirty = true; return; }
#endif
  }
  if (L.view == LV_COAX && L.cx_step == 0 && y >= 108 && y < 136) {   // tap STEP: 0.1, 1, 10
    L.cx_lstep = (L.cx_lstep + 1) % 3; L.live = true; return;
  }
#ifdef DT_LITE_LANDSCAPE
  // SWR chart: a tap on the scale numbers (left of the chart) or on the scale tag changes the scale
  if (L.view == LV_CHART && y > L_BAR_H && y < L_KEYS_Y && (x < L_CHART_X + 2 || (y < 58 && x < 110))) {
    l_cs_choice = (uint8_t)((l_cs_choice + 1) % 6); L.dirty = true; return;     // AUTO, 4 SWR scales, S11 dB
  }
  if ((L.view == LV_CHART || (L.view == LV_HF && L.hf_ok && y < L_KEYS_Y - 28)) && y > L_BAR_H) {   // HF: not the band table
#else
  if ((L.view == LV_CHART || (L.view == LV_HF && L.hf_ok && y < 180)) && y > L_BAR_H) {
#endif   // HF: the chart, not the band table          // tap the chart: move the marker there
    if (x >= L_CHART_X && x < L_CHART_X + L_CHART_W) { L.marker = (x - L_CHART_X) * (sweep_points - 1) / (L_CHART_W - 1); L.live = true; }
  }
}

// Jog held left or right: keep moving until it is let go, as on the H4 (dt_jog_hold).
// Starts after 0.4 s, then about 8 steps a second, faster after 2 s and again after
// 4 s. The screen updates every step; sweeps wait until the jog is released.
// Keep coax selection at one step per press.
#define L_HOLD_DELAY MS2ST(400)
static void l_jog_hold(int d) {
  if (L.view == LV_CABLE) return;
  systime_t t0 = chVTGetSystemTimeX(), last = t0;
  int n = 0;
  if (L.dirty || L.live) l_render();
  // Let go means open for 40 ms: a worn or lightly held jog opens for a moment, and stopping on
  // that one reading left it held but ignored, as if frozen, until let go and pressed again
  for (int open = 0; ; ) {
    chThdSleepMilliseconds(10);
    if (!(get_buttons() & (BUTTON_UP | BUTTON_DOWN))) { if (++open >= 4) break; continue; }
    open = 0;
    systime_t now = chVTGetSystemTimeX();
    if (now - t0 < L_HOLD_DELAY) continue;
    if (now - last < (n < 8 ? MS2ST(120) : MS2ST(60))) continue;
    last = now;
    int steps = l_list_len() || n < 24 ? 1 : n < 48 ? 3 : 8;   // lists: one row at a time
    for (int i = 0; i < steps; i++) l_move(d);
    n++;
    if (L.dirty || L.live) l_render();
  }
  last_button = get_buttons();                     // the release is not a new press
  last_button_down_ticks = chVTGetSystemTimeX();
}

// A PC program's `scan`, `freq` or `pause` leaves sweeping paused on its own frequencies and
// point count, and stock starts it again only on the console's `resume`. Lite has no RESUME key,
// so its screens waited for a sweep that never came until a power cycle (issue #174; #259 on the
// H4). Lite does what `resume` does once the program is done with the unit (dtl_host_done(),
// main.c: idle after a `scan`, the port let go after `pause` or `freq`), or on a key or a touch
// on the unit; a screen that sweeps a band or a tune frequency sets that up again, as when it
// opened. Of the console's commands only `touch` (a tap sent from the PC) raises OP_LEVER or
// OP_TOUCH, so a PC program's commands keep their pause.
void dtl_resume_sweep(void);                        // main.c
static void l_resume(void) {
  dtl_resume_sweep();
  if (L.view == LV_TUNE || (L.view == LV_KEYPAD && !L.kp_target)) { dt_tune_reset(); l_tune_apply(); }
#ifdef L_THRU
  else if (L.view == LV_THRU || (L.view == LV_KEYPAD && L.kp_target == L_KP_THRU)) l_th_apply();
#endif
  else if (dt_band >= 0 && (L.view == LV_CHECK || L.view == LV_CHART || L.view == LV_SMITH || L.view == LV_KEYPAD))
    dt_select_band(dt_band);
  L.have = false;
  L.dirty = true;
}

static void dt_ui_input(void) {
  if (!(sweep_mode & SWEEP_ENABLE) && ((operation_requested & (OP_LEVER | OP_TOUCH)) || dtl_host_done()))
    l_resume();
  if (operation_requested & OP_LEVER) {
    uint16_t status = btn_check();
    if (status & EVT_BUTTON_SINGLE_CLICK) {
      if (btn_wait_release() == EVT_BUTTON_DOWN_LONG) l_back();
      else l_select();
    }
    // As on the H4: with the ports on top, the wheel's UP is down the screen;
    // the other orientation swaps it back, and Jog: reversed swaps both
    int d = (status & EVT_UP) ? 1 : (status & EVT_DOWN) ? -1 : 0;
    if (L_CFG_FLAGS & L_FLAG_ROT_ALT) d = -d;
    if (L_CFG_FLAGS & L_FLAG_JOG_REV) d = -d;
    if (d) { l_move(d); l_jog_hold(d); }
  }
  if (operation_requested & OP_TOUCH) {
    if (touch_check() == EVT_TOUCH_PRESSED) {
      int lx, ly;
      touch_position(&lx, &ly);                  // landscape panel coordinates
#ifdef DT_LITE_LANDSCAPE
      if (L_CFG_FLAGS & L_FLAG_ROT_ALT) l_touch(LCD_WIDTH - 1 - lx, LCD_HEIGHT - 1 - ly);
      else                              l_touch(lx, ly);
#else
      if (L_CFG_FLAGS & L_FLAG_ROT_ALT) l_touch(ly, LCD_WIDTH - 1 - lx);
      else                              l_touch(LCD_HEIGHT - 1 - ly, lx);
#endif
      l_touch_wait_up_or_cmd();   // (not "until RELEASED": a routine run by the tap may have seen the release already)
    }
  }
  if ((L.dirty || L.live) && L.active) l_render();
}

//------------------------------------------------------------------------------
// Sweep results, start
//------------------------------------------------------------------------------
bool dt_ui_draw(uint16_t redraw) {
  if (!L.active) return false;
  if ((redraw & REDRAW_PLOT) && !dt_sweep_fresh) {
    // What is swept changed (update_frequencies() asks for REDRAW_PLOT too) and no sweep of
    // it has completed: measured[] still holds the old one, so show nothing until it has
    L.have = false;
    L.dirty = true;
  } else if (redraw & REDRAW_PLOT) {
    dt_sweep_fresh = false;
    if (L.view == LV_TUNE) {
      dt_tune_read(&L.tune_swr, &L.tune_r, &L.tune_x);
      if (L.tune_swr < 50.0f && (!L.tune_best || L.tune_swr < L.tune_best)) L.tune_best = L.tune_swr;
      L.live = true;
#ifdef L_THRU
    } else if (L.view == LV_THRU) {
      l_th_read();
      L.live = true;
#endif
    } else if (L.view == LV_CHECK || L.view == LV_CHART || L.view == LV_SMITH || (L.view == LV_HF && L.hf_ok)) {
      dt_analyze(&L.res);
      L.have = true;
      L.live = true;
    }
  }
  if (L.dirty || L.live) l_render();
  return true;
}

void dt_ui_enter(void) {
  L.active = true;
  l_rotate();
  l_go(LV_MENU, LM_CHECK);
}

void dt_ui_start(void) {
#ifdef DT_LITE_LANDSCAPE
  // Test builds 12-15 kept "Bands: mine" in FLAGS bit 0x10, which is the shared 75 ohm
  // reference bit (DT_FLAG_Z75, set only by the H4's Settings -> Reference). Lite has no
  // 75 ohm setting, so here the bit can only be that leftover: clear it once and save
  if (L_CFG_FLAGS & DT_FLAG_Z75) { L_CFG_FLAGS &= ~DT_FLAG_Z75; config_save(); }
#endif
  dt_itu_apply(l_itu_load());
  l_custom_load();
  dt_ui_enter();
  int b = (int)(L_CFG_BAND & 0x1F) - 1;
  if (b >= 0 && b < DT_BANDS_ALL && dt_band_cal_slot(b) >= 0) {
    l_open_band(b);                              // the band is kept either way: Antenna Check opens on it
    if (!(L_CFG_BAND & L_BAND_PWR_MENU)) l_go(LV_CHECK, 0);
  }
}
