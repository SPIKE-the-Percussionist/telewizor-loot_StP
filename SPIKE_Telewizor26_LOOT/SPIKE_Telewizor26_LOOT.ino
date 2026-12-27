//***********************************************************************************************************************************************
//**                                                  LOOT StP for the RAZMASYNTH TELEWIZOR 26'
//**                                                  (c) Benoit Bender & Kevin Tkac 2016/2026
//**                                            patterns: SPIKE the Percussionist, 2026-12-27
//**
//**  Wallpapers of dungeon loot. The engine comes from SPIKE's RITUALS StP.
//**  GATE = a random screen. MENU tap = next screen. MENU held 1 s = lock / unlock (a padlock shows): locked, the gate does the screen's trick.
//**  CV plays the screen (26..54 of 63 = SPIKE's LFO range = the whole range). FX held = inverted. Random screen at power-up; nothing is saved.
//***********************************************************************************************************************************************
#include <TVout.h>
#include <stdint.h>
#include "sprites.h"

#define FX_PIN 3                                                 // buttons: LOW = pressed (26')
#define MENU_PIN 4
#define GATE_PIN 6
#define isHigh(pin) ((PIND >> (pin)) & 1)
#define PATTERN __attribute__((noinline)) void

TVout TV;

// ---------- what every screen can use ----------
#define BAND 12
uint8_t band[BAND * 15], bt;                                     // one strip of 12 rows, and its first row on the screen
uint8_t cv, el;                                                  // CV 0..28, video frames since the last picture
uint16_t now, trickT;                                            // video frames: a running clock, and since the trick began
int16_t k;                                                       // the trick's time in THIS tile (30 a second; it crosses the wall as a wave; < 0 = not there yet)
uint8_t cx, cy, c, r, id;                                        // this tile: its picture's top left, column, row, number
struct { uint16_t o; uint8_t dir, each[20]; } st;                         // the screens' own memory: only one runs at a time

int16_t tileTime() { return (int16_t)(trickT >> 1) - 2 * (c + r); }

uint16_t seed = 0xBEEF;
uint8_t rnd8() { seed ^= seed << 7; seed ^= seed >> 9; seed ^= seed << 8; return seed; }
uint8_t rndN(uint8_t n) { return (uint16_t)rnd8() * n >> 8; }

const int8_t sin64[64] PROGMEM = { 0, 12, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 117, 122, 125, 126, 127, 126, 125, 122, 117, 112, 106, 98, 90, 81, 71, 60, 49, 37, 25, 12, 0, -12, -25, -37, -49, -60, -71, -81, -90, -98, -106, -112, -117, -122, -125, -126, -127, -126, -125, -122, -117, -112, -106, -98, -90, -81, -71, -60, -49, -37, -25, -12 };
inline int8_t sin8(uint8_t a) { return pgm_read_byte(&sin64[a >> 2]); }                // 256 = a whole turn; -127..127

const uint8_t mask8[8] PROGMEM = { 128, 64, 32, 16, 8, 4, 2, 1 };

// ---------- drawing: everything wraps round the edges and stays inside the strip ----------
uint8_t wrapY(int16_t y) { while (y < 0) y += 96; while (y >= 96) y -= 96; return y; }
boolean inStrip(int16_t y, uint8_t n) { const uint8_t d = wrapY(bt - y); return d < n || d > 96 - BAND; }      // do rows y .. y+n-1 touch the strip?
void bits(int16_t x, int16_t y, uint16_t b, uint8_t on)          // 16 pixels in a row, the top bit at x
{
  const uint8_t yy = wrapY(y) - bt; if (yy >= BAND) return;
  while (x < 0) x += 120; while (x >= 120) x -= 120;
  uint8_t i = (uint8_t)x >> 3; const uint8_t s = x & 7; uint8_t v[3] = { (uint8_t)(b >> 8), (uint8_t)b, 0 };
  if (s) { const uint8_t f = pgm_read_byte(&mask8[s - 1]); const uint16_t h = v[0] * f, l = v[1] * f; v[0] = h >> 8; v[1] = (uint8_t)h | l >> 8; v[2] = l; }     // times 128, 64 .. = a shift
  uint8_t *p = band + yy * 15;
  for (uint8_t q = 0; q < 3; q++) { if (on) p[i] |= v[q]; else p[i] &= ~v[q]; if (++i == 15) i = 0; }
}
#define HERE(j) ((uint8_t)(cy + (j) - bt) < BAND)                // is this row of the tile in the strip? (for tiles that stay in their cell)

// from here on: i, j = columns and rows from this tile's top left (cx, cy)
void move(int16_t dx, int16_t dy) { dx += cx; while (dx < 0) dx += 120; while (dx >= 120) dx -= 120; cx = dx; cy = wrapY(cy + dy); }
__attribute__((noinline)) void row(int8_t j, uint16_t b, uint8_t on = 1) { bits(cx, cy + j, b, on); }
void dot(int8_t i, int8_t j, uint8_t on = 1)
{
  uint8_t y = cy + j; if (y >= 96) y += j < 0 ? 96 : -96;
  y -= bt; if (y >= BAND) return;
  uint8_t x = cx + i; if (x >= 120) x += i < 0 ? 120 : -120;
  uint8_t *p = band + y * 15 + (x >> 3); const uint8_t m = pgm_read_byte(&mask8[x & 7]); if (on) *p |= m; else *p &= ~m;
}
void column(int8_t i, int8_t j, uint8_t n) { while (n--) dot(i, j++); }
void plus(int8_t i, int8_t j, int8_t n) { for (int8_t a = -n; a <= n; a++) { dot(i + a, j); dot(i, j + a); } }
void advance(uint16_t d, uint16_t top = 0) { st.o += el * d; if (top && st.o >= top) st.o -= top; }        // the screen's own clock

// the last 4 pictures used, unpacked and turned: neighbours that differ don't have to be made again for every strip
struct Pic { const uint8_t *p; uint8_t turn; uint16_t row[12]; } pics[4]; uint8_t picNext;
#define MIRROR 4
const uint16_t *pixels(const uint8_t *p, uint8_t turn = 0)      // a picture's rows. turn = quarter turns (12 x 12 only) or MIRROR
{
  for (Pic *q = pics; q < pics + 4; q++) if (q->p == p && q->turn == turn) return q->row;
  Pic *q = &pics[picNext]; picNext = (picNext + 1) & 3; q->p = p; q->turn = turn;
  const uint8_t head = pgm_read_byte(p), n = head & 31;
  for (uint8_t j = 0; j < n; j++)
  {
    uint16_t w = pgm_read_byte(++p) << 8;
    if (!(head & 0xC0)) w |= pgm_read_byte(++p);
    else if (head & 0x80) { w <<= 2; uint16_t m = head & 0x40 ? 0x0020 : 0x0010; for (uint16_t t = 0x8000; t > 0x0200; t >>= 1, m <<= 1) if (w & t) w |= m; }
    q->row[j] = w;
  }
  if (turn == MIRROR) for (uint8_t j = 0; j < n; j++) { uint16_t v = q->row[j], w = 0; for (uint8_t i = 12; i--;) { w >>= 1; if (v & 0x8000) w |= 0x8000; v <<= 1; } q->row[j] = w; }
  else while (turn--)
  {
    uint16_t old[12]; memcpy(old, q->row, 24);
    for (uint8_t j = 0; j < 12; j++) { uint16_t w = 0; for (uint8_t i = 12; i--;) { w <<= 1; if (old[i] & 0x8000) w |= 1; old[i] <<= 1; } q->row[j] = w << 4; }
  }
  return q->row;
}
void put(const uint8_t *p, int8_t i = 0, int8_t j0 = 0, uint8_t turn = 0)
{
  uint8_t n = pgm_read_byte(p) & 31, yy = wrapY(cy + j0), j = 0;
  if (yy >= bt) { yy -= bt; if (yy >= BAND) { if (yy + bt + n <= 96 || bt) return; j = 96 - yy; yy = 0; } }
  else { j = bt - yy; yy = 0; }
  if (j >= n) return;
  n -= j; if (n > BAND - yy) n = BAND - yy;
  const uint16_t *w = pixels(p, turn) + j;
  uint8_t x = cx + i; if (x >= 120) x += i < 0 ? 120 : -120;
  if (x >= 104) { for (yy += bt; n; n--) bits(x, yy++, *w++, 1); return; }        // over the right edge: the slow way
  uint8_t *o = band + yy * 15 + (x >> 3); const uint8_t s = x & 7, f = s ? pgm_read_byte(&mask8[s - 1]) : 0;
  for (; n; n--, w++, o += 15)
  {
    const uint8_t h = *w >> 8, l = *w;
    if (!f) { o[0] |= h; o[1] |= l; continue; }
    const uint16_t a = h * f, b = l * f;                         // times 2, 4, 8.. = a shift, in 2 cycles
    o[0] |= a >> 8; o[1] |= (uint8_t)a | b >> 8; o[2] |= b;
  }
}
void burst(int8_t x2, int8_t y2, uint8_t r0, uint8_t r1)         // 8 rays; the middle in half pixels
{
  for (uint8_t d = 0; d < 8; d++) for (uint8_t q = r0; q <= r1; q++)
  {
    const int8_t w = d & 1 ? q * 3 / 2 : q * 2;
    dot((x2 + 1 + ((sin8(d * 32 + 64) * w + 64) >> 7)) >> 1, (y2 + 1 + ((sin8(d * 32) * w + 64) >> 7)) >> 1);
  }
}

void show() { memcpy(display.screen + bt * 15, band, sizeof band); }     // a finished strip

#include "loot.h"
#include "startup.h"

// ---------- the padlock: MENU held ----------
uint8_t locked, icon;
const uint8_t shackle[8] PROGMEM = { 0x30, 0x50, 0x60, 0x70, 0x72, 0x83, 0x84, 0x84 };       // its round top: half the width outside, inside
void padlock()
{
  for (uint8_t y = 0; y < 44; y++)
  {
    const uint8_t Y = 26 + y; if (!inStrip(Y, 1)) continue;
    const uint8_t edge = y == 0 || y == 43;                      // a black box, 36 x 44, with a white frame
    for (uint8_t x = 42; x < 72; x += 10) bits(x, Y, 0xFFFF, edge);
    bits(42, Y, 0x8000, 1); bits(77, Y, 0x8000, 1);
    const uint8_t q = y - (locked ? 8 : 3);                      // locked: both legs go into the body. Open: the whole shackle is lifted clear
    if (q < 17)
    {
      const uint8_t t = q < 8 ? pgm_read_byte(&shackle[q]) : 0x84, o = 8 - (t >> 4), i = 8 - (t & 15);
      bits(52, Y, ((0xFFFF >> o) & (0xFFFF << o)) & ~((0xFFFF >> i) & (0xFFFF << i)), 1);
    }
    if (y >= 25 && y < 41)
    {
      bits(48, Y, 0xFFFF, 1); bits(56, Y, 0xFFFF, 1);
      if (y >= 29 && y < 33) bits(58, Y, 0xF000, 0); else if (y >= 33 && y < 37) bits(59, Y, 0xC000, 0);     // the keyhole
    }
  }
}

// ---------- the module ----------
uint8_t screenNo; uint16_t waitT;
void trick() { trickT = 0; waitT = 600 + rnd8() * 4; const Hook f = (Hook)pgm_read_ptr(&menu[screenNo].onTrick); if (f) f(); }   // by itself: every 10 to 27 s
void go(uint8_t n) { screenNo = n; memset(&st, 0, sizeof st); trick(); }                                                       // a new screen arrives with its trick
void next() { go(screenNo + 1 < SCREENS ? screenNo + 1 : 0); }
void jump() { const uint8_t n = rndN(SCREENS - 1); go(n < screenNo ? n : n + 1); }       // any other screen, all equally likely

uint8_t readCV()                                                 // 0..63, the average of 102 quick readings, as on the other sets
{
  ADCSRA = 0x82; ADMUX = 0x40; ADCSRA |= (1 << ADSC);
  while (!(ADCSRA & 0x10));
  ADCSRA |= (1 << ADSC);
  uint16_t sum = 0;
  for (uint8_t i = 102; i; i--) { while (!(ADCSRA & 0x10)); uint16_t v = ADCL; v |= ADCH << 8; ADCSRA |= (1 << ADSC); sum += v >> 2; }
  ADCSRA = 0;
  return sum / 408;
}

void setup()
{
  TIMSK0 = 0;                                                    // no Arduino clock: it would disturb the picture
  DDRD &= ~(1 << FX_PIN | 1 << MENU_PIN | 1 << GATE_PIN); PORTD |= 1 << FX_PIN | 1 << MENU_PIN; PORTD &= ~(1 << GATE_PIN);
  PCMSK2 = 1 << GATE_PIN;                                        // the chip notes every change at the gate by itself (PCIFR), however short
  ADCSRA = 0x82;                                                 // the random start: noise in the lowest bits of all 8 analog inputs
  for (uint8_t i = 255; i; i--) { ADMUX = 0x40 | (i & 7); ADCSRA |= 1 << ADSC; while (ADCSRA & 1 << ADSC); seed = (seed << 1 | seed >> 15) ^ ADCL; i = i + (ADCH & 0); }
  if (!seed) seed = 1;
  TV.begin(NTSC, 120, 96);
  startup();
  go(rndN(SCREENS));
}

void loop()
{
  static uint8_t last, gateWas, menuT;
  if ((uint8_t)display.frames == last) TV.delay_frame(1);        // never more than one picture for each video frame
  el = (uint8_t)display.frames - last; last += el; if (el > 6) el = 6;     // everything moves by time, so a slow picture doesn't slow it down
  rnd8();                                                        // keeps rolling, so when the gate comes matters too
  now += el; if (trickT < 20000) trickT += el;
  icon = icon > el ? icon - el : 0;

  // gate: a change was noted, and it wasn't just the end of a long one
  const uint8_t g = isHigh(GATE_PIN);
  if (PCIFR & 1 << PCIF2) { PCIFR = 1 << PCIF2; if (g || !gateWas) { if (locked) trick(); else jump(); } }
  gateWas = g;
  // MENU: a tap acts on release, a second's hold locks or unlocks
  if (!isHigh(MENU_PIN)) { if (menuT < 60 && (menuT += el) >= 60) { locked = !locked; icon = 60; menuT = 255; } }
  else { if (menuT && menuT < 60) next(); menuT = 0; }
  if (waitT > el) waitT -= el; else trick();

  const uint8_t v = readCV(); cv = v < 26 ? 0 : v > 54 ? 28 : v - 26;
  Screen s; memcpy_P(&s, &menu[screenNo], sizeof s);
  if (s.update) s.update();
  if (s.reach != ROAMS && trickT > 150) s.reach = 0;             // only the tricks reach out
  for (bt = 0; bt < 96; bt += BAND)
  {
    memset(band, 0, sizeof band);
    for (uint8_t q = 0; q < 5; q++)                              // columns 0 2 4 1 3: neighbours often hold different pictures
    {
      c = q * 2 % 5;
      for (r = 0; r < 4; r++)
      {
        if (s.reach != ROAMS && !inStrip(r * 24 - s.reach, 24 + 2 * s.reach)) continue;
        cx = c * 24 + 6; cy = r * 24 + 6; id = r * 5 + c; k = tileTime(); s.tile();
      }
    }
    if (icon) padlock();
    if (!isHigh(FX_PIN)) for (uint8_t i = 0; i < sizeof band; i++) band[i] = ~band[i];
    show();
  }
}
