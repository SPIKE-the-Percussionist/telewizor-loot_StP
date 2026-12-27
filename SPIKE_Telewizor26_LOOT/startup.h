//  The startup (about 12 s, MENU skips it): pandemoNOIZium's imp adventurer meets a mimic. Drawn in the same strips as the screens, doubled pixels.
#ifndef STARTUP_H
#define STARTUP_H
const uint8_t RAZ[72] PROGMEM = {0x3F,0xCF,0xEF,0xC7,0xF8,0xFC,0xFE,0xC1,0x70,0xBF,0xD8,0x30,0x3F,0xCF,0xE0,0x27,0xFD,0xFD,0x00,0xC1,0x78,0xBF,0xD8,0x30,0x30,0x58,0x2F,0xE6,0x6D,0x05,0xFE,0xFF,0x7C,0x86,0x1F,0xF0,0x37,0xDF,0xEF,0xC6,0x6D,0xFC,0xFE,0x03,0x6F,0x86,0x1F,0xF0,0x37,0x9F,0xEC,0x06,0x6D,0xFC,0x06,0x03,0x63,0x86,0x18,0x30,0x31,0xD8,0x27,0xE6,0x6D,0x05,0xFC,0x7E,0x61,0x86,0x18,0x30};
const uint8_t IMPS[11] PROGMEM = { 0x22, 0x1C, 0x36, 0x14, 0x0E, 0x1E, 0x16, 0x12, 0x33, 0x14, 0x1E };       // 7 rows, then 2 for each step
const uint8_t GEAR[12] PROGMEM = { 0x04, 0x14, 0x05, 0x15, 0x06, 0x76, 0x86, 0x85, 0x94, 0xA3, 0xB2, 0xC1 };  // his shield and sword: x + 1, y
const uint8_t FONT[42] PROGMEM = {16,16,16,16,16,16,31, 14,17,17,17,17,17,14, 31,4,4,4,4,4,4, 15,16,16,14,1,1,30, 4,4,14,4,4,4,3, 30,17,17,30,16,16,16};   // L O T S t P
const uint8_t WORD[8] PROGMEM = { 0, 1, 1, 2, 9, 3, 4, 5 };

void box(int16_t x, int16_t y, uint8_t w, uint8_t h, uint8_t on = 1)     // cut off at the screen's edges, not wrapped
{
  for (; h; h--, y++) { const int16_t q = y - bt; if (q < 0 || q >= BAND) continue; for (uint8_t i = 0; i < w; i++) { const int16_t a = x + i; if (a >= 0 && a < 120) { uint8_t *p = band + q * 15 + (a >> 3), m = 0x80 >> (a & 7); if (on) *p |= m; else *p &= ~m; } } }
}
void big(const uint8_t *p, int16_t x, int16_t y, uint8_t turn = 0)
{
  const uint16_t *w = pixels(p, turn);
  for (uint8_t j = pgm_read_byte(p) & 31; j; j--, w++, y += 2) for (uint8_t i = 0; i < 12; i++) if (*w & 0x8000 >> i) box(x + i * 2, y, 2, 2);
}
void chest(uint8_t g, int16_t x, int16_t y) { box(x, y, 24, 22, 0); big(chests + g * chestsN, x, y); }
void imp(int16_t x, uint8_t step, uint8_t from)
{
  for (uint8_t j = from; j < 9; j++) { const uint8_t b = pgm_read_byte(&IMPS[step && j > 6 ? j + 2 : j]); for (uint8_t i = 0; i < 6; i++) if (b & 1 << i) box(x + i * 2, 66 + j * 2, 2, 2); }
  if (!from) for (uint8_t i = 0; i < 12; i++) { const uint8_t g = pgm_read_byte(&GEAR[i]); box(x + ((g >> 4) - 1) * 2, 66 + (g & 15) * 2, 2, 2); }
}
PATTERN scene(uint16_t t)
{
  for (uint8_t x = 0; x < 120; x += 8) box(x, 84, 6, 1);         // the floor
  int8_t ly = t < 28 ? (int8_t)(t / 2) - 6 : 8;
  for (uint8_t j = 0; j < 6; j++) { const int8_t q = ly + j - bt; if (ly + j >= 0 && q >= 0 && q < BAND) for (uint8_t i = 0; i < 12; i++) { const uint8_t b = pgm_read_byte(&RAZ[j * 12 + i]); uint8_t *p = band + q * 15 + 1 + i; p[0] |= b >> 4; p[1] |= b << 4; } }
  const uint8_t step = t >> 2 & 1, chew = step ? 2 : 1;
  if (t < 128)
  {
    chest(t > 45 && t < 72, 80 + (t > 108 ? (int8_t)(t & 1) * 2 - 1 : 0), 62);          // it peeks while he isn't close
    imp(t < 100 ? (int16_t)t - 46 : 54, t < 100 && step, 0);
    if (t > 104 && t < 124) { box(59, 50, 2, 7); box(59, 59, 2, 2); }                       // !
  }
  else if (t < 134) { const uint8_t q = t - 128; imp(54, 0, 0); chest(2, 80 - q * 16 / 3, 62 - q * 3); }    // the pounce
  else if (t < 172) { imp(54, t >> 1 & 1, 6); chest(chew, 48, 54); }                        // only his legs, kicking
  else if (t < 206) chest(t < 200 ? chew : 0, 48, 62);                                      // chomp, chomp, gulp
  else
  {
    const uint8_t q = t - 206;
    chest(q < 12 || (t > 234 && t < 284) ? 2 : t > 290 && t % 40 > 2, 48, 62);
    if (q < 26) big(sword, 60 + q, 50 - q * (26 - q) / 6 + q * 6 / 13, q >> 2 & 3); else big(sword, 86, 62, 2);      // all that's left: his sword
    for (uint8_t i = 0; i < 8; i++)
    {
      int16_t n = (int16_t)t - 236 - i * 6; const uint8_t g = pgm_read_byte(&WORD[i]); if (n <= 0 || g == 9) continue; if (n > 10) n = 10;
      for (uint8_t j = 0; j < 7; j++) { const uint8_t b = pgm_read_byte(&FONT[g * 7 + j]); for (uint8_t m = 0; m < 5; m++) if (b & 16 >> m) box(55 + (i * 12 - 42) * n / 10 + m * 2, 66 - 18 * n / 5 + j * 2, 2, 2); }
    }
  }
}
void startup()
{
  while (display.frames < 720 && isHigh(MENU_PIN))
  {
    const uint16_t t = display.frames >> 1;
    for (bt = 0; bt < 96; bt += BAND) { memset(band, 0, sizeof band); scene(t); show(); }
    while (display.frames >> 1 == t) TV.delay_frame(1);
  }
  while (!isHigh(MENU_PIN)) TV.delay_frame(1);                   // the press that skips it does nothing else
}
#endif
