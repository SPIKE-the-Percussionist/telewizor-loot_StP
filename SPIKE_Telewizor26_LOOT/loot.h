//  LOOT StP: the 42 screens. Each has a tile() (draws one tile; cx, cy = its top left, c, r = column, row, id = number, k = the trick's time in it),
//  and may have an update() (once a picture) and an onTrick() (when the trick starts). Everything is placed from the tile's top left.
//  1 rad in the mock-up = 41 of sin8's 256. The mock-up runs at 30 pictures a second; el and now count video frames (60).
#ifndef LOOT_H
#define LOOT_H
typedef void (*Hook)();
struct Screen { Hook tile, update, onTrick; uint8_t reach; };    // reach = how many rows its trick can stick out of its own 24 x 24; ROAMS = anywhere
#define ROAMS 255
#define SHUF ((uint8_t)(id * 7 + 3) % 20)                        // the tiles in a mixed order

// ---------- Sword: CV = how fast the columns slide past each other. Trick = every sword spins to point the other way, and the columns reverse
void swordTrick() { st.dir ^= 1; }
void swordUpdate() { const uint16_t d = el * (19 + cv * 10); st.o += st.dir ? 24576 - d : d; if (st.o >= 24576) st.o -= 24576; }     // 256 = a pixel
PATTERN swordTile()
{
  const uint8_t odd = c & 1, end = (odd ^ st.dir) * 2, o = st.o >> 8;
  move(0, odd ? o : -o); put(sword, 0, 0, k < 0 ? (end + 2) & 3 : k < 9 ? (end + 3) & 3 : end);
}

// ---------- Gem: CV = how fast the wall drifts. Trick = a glint sweeps across, with sparkles
void gemUpdate() { advance(3 + cv * 2, 61440); const uint16_t o = st.o >> 6; st.each[0] = o % 120; st.each[1] = o / 2 % 96; }                 // 64 = a pixel; 960 pixels = the drift is back where it began
PATTERN gemTile()
{
  move(st.each[0] + (r & 1) * 12, st.each[1]); if (!inStrip(cy, 12)) return;
  put(k >= 0 && k < 12 ? gemLit : gem, 0, gemTop);
  if (k >= 4 && k < 14) plus(10, 2, (k < 9 ? k - 2 : 15 - k) >> 1);
}

// ---------- Skull: CV = how far the jaws hang open (neighbours are opposite). Trick = the jaws chatter and the eyes light up
void skullAt(int8_t j, uint8_t d) { put(skull, 0, j); put(jaw, 0, j + jawTop + d); }
PATTERN skullTile()
{
  const boolean on = k >= 0 && k < 40; const uint8_t d = on ? k >> 2 & 1 : (cv >= 14) ^ ((c + r) & 1);
  skullAt(0, d);
  if (d) row(7, 0x1080);                                         // the jaw hinges
  if (on) row(3, 0x1080);
}

// ---------- Potion: CV = how full the bottles are. Trick = the corks pop and the potions boil over
PATTERN potionTile()
{
  const boolean on = k >= 0 && k < 36; const uint8_t b = now >> 1, s = c * 7 + r * 13;
  const uint8_t lev = on ? 64 : 160 - cv * 22 / 7;               // 16 = a pixel
  const uint16_t *w = pixels(liquid);
  for (uint8_t j = liquidTop, end = j + (pgm_read_byte(liquid) & 31); j < end; j++, w++)
  {
    if (!HERE(j) || j * 16 + 16 < lev) continue;
    uint16_t m = *w;
    if (j * 16 < lev + 16)                                       // the surface, with its waves
    {
      uint16_t t = 0x2000; uint8_t a = 98 + b * (on ? 29 : 9) + s * 24;
      for (uint8_t i = 2; i < 10; i++, a += 49, t >>= 1) if (j * 16 < lev + (sin8(a) * (on ? 13 : 6) >> 7)) m &= ~t;
    }
    row(j, m);
  }
  for (uint8_t q = 0; q < 3; q++)
  {
    const uint8_t up = (uint8_t)((uint8_t)(b * (on ? 14 : 5) >> 4) + q * 5 + s) % 13, by = (21 - up) >> 1;
    if (by * 16 > lev + 16) dot(4 + q * 2, by, 0);
  }
  put(flask, 0, flaskTop);
  row(on ? -((sin8(k * 32 / 9) * 9 + 127) >> 8) : 0, 0x0600);    // the cork
  if (on && k > 4) for (uint8_t q = 0; q < 3; q++) dot(4 + rndN(5), 2 - rndN(3));
}

// ---------- Coin: CV = how fast they spin. Trick = the whole hoard drops, like a jackpot
void coinUpdate() { advance(5 + cv * 11 / 4, 1536); }            // 256 = a sixth of a turn
PATTERN coinTile()
{
  uint8_t f = (uint8_t)((st.o >> 8) + c + r) % 6, m = 0; if (f > 3) { f = 6 - f; m = MIRROR; }
  if (trickT < 60) { uint8_t t = trickT; move(0, t * t * 2 / 75 + (c & 1 ? sin8(t * 32 / 15) * 6 >> 7 : 0)); }
  put(coins + f * coinsN, 0, 0, m);
}

// ---------- Key: CV = how fast the rows slide past each other. Trick = every key makes a quarter turn, as if in a lock
void keyTrick() { st.dir = (st.dir + 1) & 3; }
void keyUpdate() { advance(13 + cv * 10, 30720); }
PATTERN keyTile() { const uint8_t o = st.o >> 8; move(r & 1 ? o : -o, 0); put(key, 0, 0, k < 0 ? (st.dir + 3) & 3 : st.dir); }

// ---------- Eyeball: CV = where they look, left to right. Trick = a blink runs across, then they all look around in a panic
void eyeTrick() { st.dir++; }
PATTERN eyeTile()
{
  int8_t lx = (cv * 9 + 29) / 56 - 2, ly = 0;
  if (k >= 6 && k < 44) { uint8_t q = (k - 6) / 12; if (q > 2) q = 2; q = id * 57 + q * 101 + st.dir * 29; q ^= q >> 3; lx = (q >> 4) % 5 - 2; ly = (q & 15) % 5 - 2; }
  const uint16_t *d = pixels(eyeDisc), *e = pixels(eyeRim);
  for (uint8_t j = 1; j < 11; j++, d++, e++)
  {
    if (!HERE(j)) continue;
    const uint8_t b = j < 6 ? 11 - 2 * j : 2 * j - 11;           // rows from the middle, doubled
    if (k >= 0 && k < 10 && b * 8 > 10 + 17 * (k < 5 ? 5 - k : k - 5)) { row(j, *e); continue; }    // under the lid
    uint16_t w = *d; const int8_t q = j - 4 - ly;
    if (q >= 0 && q < 4) { w &= ~(0xF000 >> (4 + lx)); if (q == 1) w |= 0x8000 >> (6 + lx); }
    row(j, w);
  }
}

// ---------- Mimic: CV = how many of the chests are alive. Trick = a few chests bite, even when they all look safe
void mimicTrick() { for (uint8_t q = 0; q < 3; q++) st.each[q] = rndN(20); }
PATTERN mimicTile()
{
  uint8_t g = 0; const uint8_t t = trickT < 64 ? trickT >> 1 : 255;
  if (SHUF * 28 < cv * 19) { const uint8_t p = ((now >> 1) + id * 11) % 48; g = p >= 28 && p >> 2 & 1 ? 2 : 1; }
  if (t < 32 && (st.each[0] == id || st.each[1] == id || st.each[2] == id)) g = t < 6 || (t >> 2) % 3 == 2 ? 1 : 2;
  put(chests + g * chestsN);
}

// ---------- Torch: CV = how high the flames burn. Trick = they all blow out, then relight one by one
PATTERN torchTile()
{
  const uint8_t b = now >> 1; const int16_t lit = (int16_t)(trickT >> 1) - 22 - SHUF * 2;
  put(stick, 0, stickTop);
  if (k >= 0 && lit < 0) { for (uint8_t q = 0; q < 3; q++) { const uint8_t h = (uint8_t)(b + q * 5 + id * 3) % 15; dot((sin8(h * 29) * 3 + 1524) >> 8, 4 - (h * 3 + 2) / 5); } return; }
  put(flames + (lit >= 0 && lit < 5 ? 0 : cv * 3 / 29) * flamesN, 0, 0, (uint8_t)(b + id * 3) & 4 ? MIRROR : 0);
}

// ---------- Bomb: CV = how fast the fuses burn. Trick = a chain of explosions
const uint8_t fuse[7] PROGMEM = { 0x52, 0x61, 0x71, 0x82, 0x92, 0xA1, 0xB0 };
void boom(uint8_t e)                                             // an explosion, e = 0..9
{
  if (e < 4)
  {
    const int8_t R = 3 + e;
    for (int8_t j = -R; j <= R; j++)
    {
      if (!inStrip(cy + 7 + j, 1)) continue;
      uint16_t w = 0; for (int8_t i = 5; i >= -R; i--) { const uint8_t d = i * i + j * j; w >>= 1; if (d <= R * R && !(e > 1 && d < (e == 2 ? 11 : 24))) w |= 0x8000; }
      // w: columns -R .. 5 of the ring, from the left; the mirror image makes the other half
      bits(cx + 5 - R, cy + 7 + j, w, 1); for (int8_t i = 6; i <= R; i++) { const uint8_t d = i * i + j * j; if (d <= R * R && !(e > 1 && d < (e == 2 ? 11 : 24))) dot(5 + i, 7 + j); }
    }
  }
  burst(10, 14, 3 + e, e < 4 ? 5 + e : 9);
}
void bombUpdate() { advance(2 + cv * 5 / 9, 1280); }             // 1024 = a fuse
PATTERN bombTile()
{
  if (k >= 0 && k < 16) { if (k < 10) boom(k); return; }
  const uint16_t p = (st.o + SHUF * 140) % 1280;
  if (p > 1024) { const uint8_t e = (p - 1024) * 5 >> 6; if (e < 10) boom(e); return; }
  put(bomb, 0, bombTop);
  const uint8_t L = ((1024 - p) * 7 + 1023) >> 10; int8_t x = 5, y = 2;
  for (uint8_t i = L; i--;) { const uint8_t f = pgm_read_byte(&fuse[i]); if (i == L - 1) { x = f >> 4; y = f & 15; } dot(f >> 4, f & 15); }
  const boolean z = ((trickT >> 1) + id) & 2;                    // the spark: + x + x
  for (uint8_t q = 0; q < 4; q++) { const int8_t a = q & 1 ? 1 : -1; if (z) dot(q & 2 ? x : x + a, q & 2 ? y + a : y); else dot(x + a, q & 2 ? y + a : y - a); }
}

// ---------- Mushroom: CV = how much they sway. Trick = they puff out spores
void mushUpdate() { advance(626 + cv * 19); }                    // 65536 = a whole turn
PATTERN mushTile()
{
  const int8_t sw = (sin8((st.o >> 8) + c * 33 + r * 20) * (10 + cv * 3 / 2) + 1024) >> 11, sq = k >= 0 && k < 6 ? 2 : 0;
  put(stem, 0, stemTop);
  const int8_t half = (sw + 1) >> 1; bits(cx + 4 + half, cy + 7, 0xF000, 1); bits(cx + 4 + half, cy + 8, 0xF000, 1);
  bits(cx + sw, cy + 7 + sq, 0xFFF0, 0); put(cap, sw, sq + capTop);
  if (k >= 4 && k < 26) for (uint8_t p = 0; p < 9; p++)
  {
    if (k > 18 && (p + k) & 1) continue;
    const uint8_t a = 128 + (p * 2 + 1) * 64 / 9; const int16_t d = 40 + (k - 4) * (9 + p * 5 % 4 * 2) / 4;       // 8 = a pixel
    dot(6 + sw + (sin8(a + 64) * (d * 9 >> 3) >> 10), 5 + ((sin8(a) * (d * 13 >> 4) + 512) >> 10));
  }
}

// ---------- Scroll: CV = how far they unroll. Trick = they snap shut, then roll open again
PATTERN scrollTile()
{
  int16_t want = 28 + cv * 5; if (k >= 0 && k < 28) want = k < 12 ? 0 : want * (k - 12) >> 4;
  const uint8_t h = (want + 14) / 28, p = h * 2; const int8_t top = 4 - h;
  for (uint8_t j = 0; j < p; j++) row(top + 2 + j, !(j & 1) || j == p - 1 ? 0x3FC0 : j & 2 ? 0x21C0 : 0x2040);       // paper, with lines of writing
  row(top, 0xFFF0); row(top + 1, 0xBFD0); row(top + 2 + p, 0xBFD0); row(top + 3 + p, 0xFFF0);
}

// ---------- Ring: CV = how fast they turn. Trick = the stones flash in a wave
void ringUpdate() { advance(4 + cv * 2); }
PATTERN ringTile()
{
  const uint8_t f = ((st.o >> 8) + c + r) & 3;
  put(rings + (f == 3 ? 1 : f) * ringsN);
  if (k >= 0 && k < 14) burst(11, 2, 4, 3 + (k < 7 ? k : 14 - k) * 5 / 8);
}

// ---------- Crown: CV = how high they bob. Trick = the jewels twinkle in a wave
void crownUpdate() { advance(521 + cv * 15); }
PATTERN crownTile()
{
  move(0, (sin8((st.o >> 8) + c * 49 + r * 24) * (10 + cv * 5 / 2) + 1024) >> 11);
  put(crown, 0, crownTop);
  if (k >= 0 && k < 24) { const uint8_t w = k >> 3, h = k & 7; plus(w == 0 ? 0 : w == 1 ? 6 : 11, 2, h < 4 ? h : 7 - h); if (k & 2) row(7, 0x2640); }
}

// ---------- Shield: CV = how fast the emblems change. Trick = a hit shakes them, with sparks
void shieldUpdate() { advance(1 + cv * cv / 24, 1280); }
PATTERN shieldTile()
{
  const boolean hit = k >= 0 && k < 14;
  put(shields + (uint8_t)((st.o >> 8) + c * 2 + r) % 5 * shieldsN, hit ? (int8_t)(0x4041312 >> (24 - (k >> 1) * 4) & 15) - 2 : 0);
  if (hit && k < 9) burst(22, 2, 2 + (k + 1) / 2, 3 + k * 3 / 5);
}

// ---------- Chicken leg: CV = how much they wobble. Trick = eaten bite by bite, down to the bone
void legUpdate() { advance(1304 + cv * 65); }
PATTERN legTile()
{
  const uint8_t b = k < 0 || k >= 56 ? 0 : 1 + (k >> 3), h = k & 7, ph = (st.o >> 8) + c * 53 + r * 37;
  const boolean bite = b && b < 5; const int8_t jolt = bite && h < 2;
  put(legs + (b > 3 ? 4 : b) * legsN, ((sin8(ph) * (cv * 3 / 2) + 1024) >> 11) - jolt, ((sin8(ph * 2 + 64) * (cv * 3 / 4) + 1024) >> 11) + jolt);
  if (bite && h < 5) for (uint8_t q = 0; q < 3; q++) dot(10 + q - (h * 3 + 4) / 10, 7 + h + (q & 1));       // crumbs
}

// ---------- Axe: CV = how fast they tumble. Trick = they all rear up and slam down, chips flying
void axeUpdate() { advance(2 + cv * 8 / 5); }
PATTERN axeTile()
{
  const boolean hit = k >= 0 && k < 18;
  put(axe, 0, !hit ? 0 : k < 6 ? -k : k < 8 ? 3 : 0, hit ? 0 : (st.o + (c + r) * 128) >> 8 & 3);
  if (hit && k >= 6) for (uint8_t q = 0; q < 6; q++) { const int8_t d = k - 5; dot((192 + (q * 2 - 5) * (10 + 6 * d)) >> 5, (400 - d * (38 + (q & 1) * 16) + d * d * 5) >> 5); }
}

// ---------- Bow: CV = how far the bows are drawn. Trick = they all fire, and the arrows fly past
PATTERN bowTile()
{
  const boolean shot = k >= 0 && k < 24; int8_t d = cv * 24 / 7;   // how far it is drawn, 32 = a pixel
  if (shot) d = k < 6 ? (k & 1 ? 32 : -32) : k > 14 ? d * (k - 14) / 10 : 0;
  put(bow, 3, 0);
  for (uint8_t j = 0; j < 11; j++) if (HERE(j)) dot((112 - (d * (j < 6 ? j : 10 - j) * 13 >> 6)) >> 5, j);
  if (shot && k >= 13) return;                                   // the arrow has gone
  const uint8_t ax = shot ? k * 4 : 0; if (ax && c * 24 + ax > 120) return;
  const int16_t t = cx + ((112 - d) >> 5) + ax;
  if (!HERE(4) && !HERE(6)) return;
  bits(t, cy + 5, 0xFFF8, 1); bits(t + 10, cy + 4, 0xC000, 1); bits(t + 10, cy + 6, 0xC000, 1);
}

// ---------- Heart: CV = how fast they beat. Trick = they break in two, then mend
void heartUpdate() { advance(655 + cv * 152); }                  // 65536 = a beat
PATTERN heartTile()
{
  if (k >= 0 && k < 34)
  {
    int8_t gap = k < 6 ? 0 : k < 24 ? (k - 4) >> 1 : 4 - ((k - 24) >> 1); if (gap > 4) gap = 4; if (gap < 0) gap = 0;
    const uint16_t *w = pixels(hearts);
    for (uint8_t j = heartsTop; j < 11; j++, w++)
    {
      const uint16_t right = j & 2 ? 0x01FF : 0x03FF;            // a zigzag crack
      bits(cx - gap, cy + j + (gap >> 1), *w & ~(right << 1 | 1), 1); bits(cx + gap, cy + j, *w & right, 1);
    }
    return;
  }
  const uint8_t p = (st.o >> 8) + (c + r) * 15;
  put(p < 36 || (p > 66 && p < 102) ? hearts : hearts + heartsN, 0, heartsTop);
}

// ---------- Bones: CV = which way they point: the wall turns with the CV. Trick = they rattle, then stand up as little skeletons and dance
PATTERN bonesTile()
{
  const boolean rattle = k >= 0 && k < 10;
  if (k >= 10 && k < 44)
  {
    const uint8_t pop = k < 15 ? k - 10 : 5, dy = (pop * 6 + 5) / 10; const int8_t sway = k < 16 ? 0 : ((k >> 2) + c) & 1 ? 1 : -1;
    put(boneD, sway, dy); put(boneD, sway, dy, 1);
    if (k >= 14) { for (int8_t j = -4; j < 7; j++) bits(cx + 1 - sway, cy + j, 0xFFC0, 0); move(-sway, 0); skullAt(-4, k >> 2 & 1); }
    return;
  }
  const uint8_t q = (rattle ? k >> 1 : cv * 7 / 25 + c + r) & 3; const int8_t x = rattle ? (k & 1) * 2 - 1 : 0;
  put(q & 1 ? boneD : boneV, x, 0, q >> 1);
}

// ---------- Spellbook: CV = how fast the pages turn. Trick = the spell gets out
void bookUpdate() { advance(41 + cv * 26, 6560); }               // 32 x 205: half a turn is 128, then a rest
PATTERN bookTile()
{
  put(book, 0, bookTop);
  const uint8_t a = ((st.o >> 5) + (c * 3 + r * 5) * 27) % 205;
  if (a < 128)
  {
    const int8_t x = sin8(a + 64), y = sin8(a);
    const int16_t up = (128 + 3 * y) / 5;
    for (uint8_t q = 0; q < 6; q++) dot(6 + (x * q >> 7), (448 - up * q) >> 7);
    column(6 + (x * 5 >> 7), (320 - 3 * y) >> 7, 6);
  }
  if (k >= 0 && k < 32) for (uint8_t q = 0; q < 6; q++)
  {
    const int8_t d = k - q * 3; if (d < 0 || d > 16) continue;
    plus(6 + (sin8(d * 20 + q * 81) * (16 + 5 * d) >> 11), (40 - 9 * d) >> 4, !(q & 1));
  }
}

// ---------- Magic wand: CV = how many sparks fall off the stars. Trick = every wand casts a ring of sparks
PATTERN wandTile()
{
  const uint8_t b = now >> 1;
  put(handle, 0, handleTop);
  uint8_t d = (uint8_t)(b + c * 5 + r * 11) % 26, x = c + r;     // falling sparks: 9 steps and 5 columns from one to the next
  for (uint8_t q = (cv * 3 + 7) / 14; q; q--)
  {
    if (d < 20) dot(5 + x, 5 + (d + 1) / 2);
    if ((d += 9) >= 26) d -= 26;
    if ((x += 5) >= 10) x -= 10;
  }
  put(star, 4, -1);
  if (k >= 0 && k < 16) for (uint8_t q = 0; q < 12; q++)
  {
    if (k > 10 && (q + k) & 1) continue;
    const uint8_t a = q * 64 / 3 + k * 4; dot(9 + ((sin8(a + 64) * (10 + k) + 128) >> 8), 3 + ((sin8(a) * (10 + k) + 128) >> 8));
  }
}

// ---------- Hourglass: CV = how much sand has run through. Trick = they flip over and the sand starts again
const uint8_t sand[5] PROGMEM = { 3, 3, 3, 2, 1 };               // half its width, from the top level down to the neck
PATTERN glassTile()                                              // 12 x 16: from 2 rows above the tile to 2 below
{
  if (k >= 0 && k < 5) { put(glassSide, -2); return; }
  put(glass, 0, -2); put(glass + glassN, 0, 6);
  const uint8_t f = k >= 5 && k < 45 ? cv * (k - 5) / 40 : cv, b = now >> 1, n = (f * 5 + 14) / 28;
  for (uint8_t j = 0; j < 5; j++)
  {
    const uint8_t y = j < n ? 11 - j : j; if (!HERE(y)) continue;
    uint8_t h = pgm_read_byte(&sand[j]); if (j < n && h > n - j) h = n - j;              // what has run through lies in a heap
    row(y, h == 3 ? 0x1F80 : h == 2 ? 0x0F00 : 0x0600);
  }
  if (f < 28) for (uint8_t j = 6; j < 12 - n; j++) if ((j + b) & 1) dot(5 + (b >> 2 & 1), j);
}

// ---------- Amulet: CV = how wide they swing. Trick = the eye in each one opens and glares
void chain(int8_t x, int8_t dx, int8_t dy)                       // from (x, -3), every other dot
{
  const uint8_t n = abs(dx) > dy ? abs(dx) : dy; const int8_t a = dx * 64 / n, b = dy * 64 / n;
  int16_t X = x * 64 + 32, Y = -160; for (uint8_t q = 0; q <= n; q += 2, X += a * 2, Y += b * 2) dot(X >> 6, Y >> 6);
}
void amuletUpdate() { advance(678); }
PATTERN amuletTile()
{
  const int16_t s = sin8((st.o >> 8) + c * 20) * (6 + cv * 21 / 8) >> 7;      // 16 = a pixel
  const int8_t x = (56 + s) >> 4, y = (1664 - ((s * s >> 4) * 23 >> 4)) >> 8;
  chain(1, x + 1, y + 2); chain(10, x - 7, y + 2); put(pendant, x, y);
  if (k >= 0 && k < 26) { dot(x + 2 + (k >> 3 & 1), y + 2 + (k >> 4 & 1)); if (k & 2 || k < 8) burst(x * 2 + 5, y * 2 + 5, 5, 5 + (k < 13 ? k : 26 - k) / 5); }
}

// ---------- Crystal ball: CV = how thick the mist gets. Trick = the mist clears, and each ball shows a vision
const uint8_t ballW[8] PROGMEM = { 1, 3, 3, 4, 4, 3, 3, 1 };     // half the room inside, row by row
PATTERN ballTile()
{
  put(ball);
  if (k >= 6 && k < 44) put(visions + (id & 3) * visionsN, 3 + (k >> 3 & 1), 2);
  else
  {
    dot(3, 2); dot(2, 3);
    const int16_t lim = k >= 0 && k < 52 ? 152 : cv * 11 - 203;
    const uint8_t p1 = (now * 21 >> 3) + id * 41, p2 = id * 81 - (now * 15 >> 3);
    for (uint8_t j = 1; j < 9; j++)
    {
      if ((uint8_t)(cy + j - bt) >= BAND) continue;
      const uint8_t w = pgm_read_byte(&ballW[j - 1]); uint16_t b = 0;
      for (uint8_t i = 6 - w + ((w ^ j ^ 1) & 1); i < 6 + w; i += 2) if (sin8(i * 37 + p1) + sin8(j * 45 + i * 20 + p2) < lim) b |= 0x8000 >> i;
      row(j, b);
    }
  }
  if (k >= 4 && k < 10) burst(11, 9, 7, 6 + (k - 4) * 2 / 3);
}

// ---------- Bat: CV = how wide they swoop. Trick = they all scatter upward, then flutter back down
void batUpdate()                                                 // how high each one is, once a picture
{
  advance(626); id = 0;
  for (r = 0; r < 4; r++) for (c = 0; c < 5; c++, id++)
  {
    k = tileTime(); int16_t y = (sin8(((st.o >> 8) + id * 69) * 2) * (cv * 16 / 7) + 1024) >> 11;
    if (k >= 0 && k < 48) { const uint8_t q = k < 24 ? k : 48 - k; y -= q * q * 7 >> 5; }
    st.each[id] = wrapY(r * 24 + 8 + y);
  }
}
PATTERN batTile()
{
  cy = st.each[id]; if (!inStrip(cy, 8)) return;
  const uint8_t b = now >> 1;
  move((sin8((st.o >> 8) + id * 69) * (cv * 24 / 7) + 1024) >> 11, 0);
  put(bats + ((k >= 0 && k < 24 ? b >> 1 : (uint8_t)(b + id * 3) >> 2) & 1) * batsN, -1);
}

// ---------- Spider: CV = how far down they hang. Trick = they drop, dangle and climb back up
void spiderUpdate()                                              // how far down each one hangs, once a picture
{
  id = 0;
  for (r = 0; r < 4; r++) for (c = 0; c < 5; c++)
  {
    k = tileTime();
    int16_t d = cv * 5 + (sin8((now * 11 >> 3) + c * 81 + r * 41) * 13 >> 7);           // 16 = a pixel
    if (k >= 0 && k < 44) { const int8_t m = k < 6 ? k * 11 : k < 20 ? 64 + (sin8(k * 41) >> 4) : (44 - k) * 8 / 3; d += (176 - d) * m >> 6; }
    st.each[id++] = ((d + 8) >> 4) + 4;                          // + 4: never below 0
  }
}
PATTERN spiderTile()
{
  const uint8_t d = st.each[id];                                 // 4 = at the top
  column(5, -6, d - 1);
  put(spiders + ((k >= 0 && k < 44 ? k >> 1 : ((now >> 1) + c * 5) >> 4) & 1) * spidersN, 0, d - 8);
}

// ---------- Slime: CV = how high they hop. Trick = each one splits in two, then they ooze back together
void slimeUpdate() { advance(1475); }                            // 65536 = a hop
PATTERN slimeTile()
{
  if (k >= 0 && k < 36)
  {
    uint8_t g = (k < 18 ? k : 36 - k) >> 1; if (g > 5) g = 5;
    const int8_t h = abs((sin8(k * 18) * 3 + 64) >> 7);
    put(slimeS, 3 - g, 7 - h); put(slimeS, 3 + g, 4 + h); return;
  }
  const uint8_t p = (st.o >> 8) + (c * 2 + r) * 33;
  if (p < 51 || p > 235) { put(slimeSq, -1, 7); return; }
  if (p < 82 || p > 220) { put(slimeN, 0, 5); return; }
  const uint8_t u = p - 82, h = ((u * (138 - u) >> 5) * (16 + cv * 36 / 7) + 1190) / 2380;
  if (h > 3 && u < 55) put(slimeUp, 0, 4 - h); else put(slimeN, 0, 5 - h);
}

// ---------- War hammer: CV = how fast the columns slide past each other. Trick = they swing over and pound twice
void hammerUpdate() { advance(13 + cv * 9, 24576); }             // 256 = a pixel
PATTERN hammerTile()
{
  const uint8_t o = st.o >> 8, h = k >= 0 && k < 24 ? k % 12 : 11;
  move(0, (c & 1 ? o : -o) + (h == 6 || h == 7 ? 3 : 0)); put(hammer, 0, 0, h < 6 ? 3 : 0);
}

// ---------- Goblet: CV = how fast the rows slide past each other. Trick = bottoms up: they all turn over and back
void gobletUpdate() { advance(13 + cv * 9, 30720); }
PATTERN gobletTile() { const uint8_t o = st.o >> 8; move(r & 1 ? o : -o, 0); put(goblet, 0, 0, k < 0 || k >= 28 ? 0 : k < 4 ? 1 : k < 24 ? 2 : 3); }

// ---------- Spike trap: CV = how far the spikes stick out. Trick = they stab up in a wave
PATTERN spikeTile()
{
  const uint8_t h = k < 0 || k >= 20 ? 1 + (cv * 8 + 14) / 28 : k < 3 ? 0 : k < 14 ? 9 : 23 - k;
  const uint16_t *w = pixels(spikes);
  for (uint8_t j = 10 - h; j < 10; j++, w++) if (HERE(j)) row(j, *w);
  bits(cx - 2, cy + 10, 0xFFFE, 1); bits(cx - 2, cy + 11, 0xFFFE, 1);
}

// ---------- Dungeon gate: CV = how far the gates are raised. Trick = they all slam shut, then creep open again
PATTERN gateTile()
{
  const uint8_t up = k < 0 || k >= 40 ? (cv * 9 + 14) / 28 : k < 12 ? 0 : (cv * 9 * (k - 12) + 392) / 784, jolt = k >= 0 && k < 6 ? k & 1 : 0;
  for (int8_t j = -2; j < 12; j++)
  {
    if (!HERE(j + jolt)) continue;
    const uint8_t q = j + up;
    bits(cx - 1, cy + j + jolt, j == -2 ? 0x1FE0 : j == -1 ? 0x3FF0 : 0xC00C | (q >= 12 ? 0 : (q & 3) == 1 ? 0x1FE0 : 0x1260), 1);     // the arch; the posts, and the bars
  }
}

// ---------- Rune stone: CV = which runes are carved: the wall turns with the CV. Trick = the runes light up in a wave
PATTERN runeTile()
{
  const boolean lit = k >= 0 && k < 22 && !(k > 14 && k & 2);
  const uint8_t *p = runes + (uint8_t)(cv * 10 / 29 + c + r * 2) % 5 * runesN;
  const uint16_t *s = pixels(stone);
  for (uint8_t j = 0; j < 12; j++, s++)
  {
    if (!HERE(j)) continue;
    const uint16_t cut = j > 2 && j < 9 ? pgm_read_byte(p + j - 2) << 4 : 0, w = *s;
    row(j, !lit ? w & ~cut : j == 0 || j == 11 ? w : (w & ~(w << 1 & w >> 1)) | cut);
  }
}

// ---------- Bag of gold: CV = how high they hop. Trick = they burst open, coins everywhere
void bagUpdate() { advance(730); }                               // 65536 = a whole turn
PATTERN bagTile()
{
  if (!inStrip(cy - 8, 24)) return;
  const boolean open = k >= 0 && k < 26;
  put(bag, 0, open ? 0 : -((abs(sin8((st.o >> 8) + c * 45 + r * 29)) * (cv * 16 / 7) + 512) >> 10));
  if (open) for (uint8_t q = 0; q < 6; q++)
  {
    const int8_t x = (704 + (q * 2 - 5) * k * 18) >> 7, y = (192 - k * (115 + q % 3 * 15) + k * k * 7) >> 7;
    bits(cx + x, cy + y, 0xC000, 1); bits(cx + x, cy + y + 1, 0xC000, 1);
  }
}

// ---------- Cauldron: CV = how hard they boil. Trick = they rattle and boil over
PATTERN potTile()
{
  const boolean over = k >= 0 && k < 36;
  put(pot, over ? k >> 1 & 1 : 0, 3);
  if (!inStrip(cy - 5, 8)) return;
  uint8_t p = (uint16_t)((over ? now : now >> 1) + c * 5 + r * 3) % 21;
  for (uint8_t q = 0, n = over ? 6 : (cv * 5 + 14) / 28; q < n; q++, p = p > 13 ? p - 14 : p + 7)
  {
    if (p > 15) continue;
    const int8_t x = 2 + (q * 5 + c + r) % 8, y = (15 - p * 4) >> 3;       // each bubble climbs, then pops: a dot
    row(y, p < 14 ? 0xC000 >> x : 0x8000 >> x); if (p < 14) row(y + 1, 0xC000 >> x);
  }
}

// ---------- Stone crusher: CV = how high they hang. Trick = they slam down, dust flying, and grind back up
PATTERN blockTile()
{
  const int8_t rest = 5 - (cv * 9 + 14) / 28;
  put(block, 0, k < 0 || k >= 40 ? rest : k < 5 ? rest - (k >> 1) : k < 8 ? 7 : k < 16 ? 7 - (k < 12 ? k & 1 : 0) : 7 - ((7 - rest) * (k - 16) + 12) / 24);
  if (k >= 7 && k < 16) for (uint8_t q = 0; q < 3; q++)
  {
    const uint8_t d = k - 6, x = d * (3 + q * 2) / 10; const int8_t y = 16 - (q * 3 + (d > 4 ? 0 : d)) / 2;
    dot(-1 - x, y); dot(12 + x, y);
  }
}

// ---------- Saw blade: CV = how fast they spin. Trick = every row races along its slot and back
void sawUpdate() { advance(6 + cv * 4); }                        // 256 = a picture
PATTERN sawTile()
{
  const uint8_t t = trickT < 80 ? trickT >> 1 : 0; const int8_t g = (sin8(t * 32 / 5) * 24 + 64) >> 7;
  move(r & 1 ? g : -g, 0); put(saws + ((t ? t : st.o >> 8) & 3) * sawsN);
}

// ---------- Chains: CV = how fast they are hauled, every other one the other way. Trick = a hard yank: they rattle
void chainUpdate() { advance(6 + cv * 45 / 7, 24576); }          // 256 = a pixel
PATTERN chainTile()
{
  uint8_t o = st.o >> 8; int8_t z = 0;
  k = (int16_t)(trickT >> 1) - c * 3;
  if (k >= 0 && k < 20) { o += (sin8(k * 32 / 5) * 8 + 64) >> 7; z = (sin8(k * 78 + r * 66) * (20 - k) / 6 + 64) >> 7; }
  move(z, c & 1 ? o : -o);
  if (!inStrip(cy, 27)) return;
  put(ring8);
  uint8_t x = cx + 5, d = wrapY(bt - cy); if (x >= 120) x -= 120;       // the link seen from the side: 2 pixels wide, rows 9 to 26
  uint8_t *a = band + (x >> 3), *b = x >= 112 ? a - 14 : a + 1; const uint8_t m = pgm_read_byte(&mask8[x & 7]), m1 = m | m >> 1, m2 = m & 1 ? 0x80 : 0;
  for (uint8_t y = BAND; y; y--, a += 15, b += 15) { if (d > 8 && d < 27) { *a |= m1; *b |= m2; } if (++d == 96) d = 0; }
}

// ---------- Trident: CV = how hard they stab. Trick = they turn over and strike down
void tridentUpdate() { advance(939); }                           // 65536 = a stab
PATTERN tridentTile()
{
  const boolean on = k >= 0 && k < 26, down = on && k < 22;
  move(0, (on ? k < 6 ? -4 : k < 9 ? 4 : k < 14 ? 3 : 0 : -((sin8((st.o >> 8) + c * 51 + r * 33) * (cv * 5) / 28 + 64) >> 7)) - 1);
  if (!inStrip(cy, 14)) return;
  put(prongs + down * prongsN, 0, down ? 7 : 0);
  for (uint8_t j = down ? 0 : 7, n = 0; n < 7; n++, j++) if (n == 3) row(j, 0x0F00); else row(j, 0x0600);
}

// ---------- Portal: CV = how fast they swirl. Trick = they close to a dot, then burst open
void portalUpdate() { advance(8 + cv * 11 / 3); }                // 256 = a picture
PATTERN portalTile()
{
  const uint16_t *p = swirl[((st.o >> 8) + c + r) & 3];
  const boolean on = k >= 0 && k < 26; const uint8_t d = k - 16;
  const uint16_t R = k < 8 ? 4 * (8 - k) * (8 - k) : k < 16 ? 4 : d * d * 23 / 4;      // how far open: 4 x the radius squared
  for (uint8_t j = 0; j < 14; j++, p++)
  {
    if (!HERE(j - 1)) continue;
    uint16_t w = pgm_read_word(p);
    if (on) { const int8_t b = 2 * j - 13; uint16_t m = 0; for (uint8_t i = 0; i < 7; i++) { const uint8_t a = 13 - 2 * i; if (a * a + b * b < R) m |= 0x8000 >> i | 4 << i; } w &= m; }
    bits(cx - 1, cy + j - 1, w, 1);
  }
  if (on && k >= 16 && k < 24) burst(11, 11, k - 10, k - 9);
}

// ---------- Ankh tablet: CV = how fast the columns slide past each other. Trick = black and white swap in a wave
void ankhUpdate() { advance(6 + cv * 5, 24576); }                // 256 = a pixel
PATTERN ankhTile()
{
  const uint8_t o = st.o >> 8; const boolean white = k >= 0 && k < 24;
  move(0, (c & 1 ? o : -o) - 5);                                 // the tablet: 18 x 21, always 3 pixels in from a byte's edge
  if (!inStrip(cy, 21)) return;
  uint8_t d = wrapY(bt - cy), *b = band + c * 3;
  for (uint8_t y = BAND; y; y--, b += 15)
  {
    if (d < 21)
    {
      uint8_t a0 = 0, a1 = 0, a2 = 0;
      if (d > 1 && d < 19) { const uint8_t *p = ankh + (uint8_t)(d - 2) * 3; a0 = pgm_read_byte(p); a1 = pgm_read_byte(p + 1); a2 = pgm_read_byte(p + 2); }
      if (!white) { const boolean end = d == 0 || d == 20; a0 = ~a0 & (end ? 0x07 : 0x1F); a1 = ~a1; a2 = ~a2 & (end ? 0xE0 : 0xF8); }
      b[0] |= a0; b[1] |= a1; b[2] |= a2;
    }
    if (++d == 96) d = 0;
  }
}

// ---------- Dragon: CV = how much fire they breathe. Trick = they rear up, then a wide blast. The fire always stops above the next row
void dragonUpdate() { advance(1356); st.dir = 10 - (now >> 1) % 11; }       // the flicker (65536 = a turn); where the fire's pattern begins
const uint16_t fireWide[8] PROGMEM = { 0, 0x0180, 0x03C0, 0x07E0, 0x0FF0, 0x1FF8, 0x3FFC, 0x7FFE };       // the middle 0, 2, 4 .. 14 of 16 pixels
PATTERN dragonTile()
{
  const boolean on = k >= 0 && k < 34;
  int8_t L = 0;                                                  // how long the fire is
  if (on) { if (k > 6) { L = (k < 28 ? k - 6 : 34 - k) * 2; if (L > 8 || L < 0) L = 8; } }
  else if (cv > 1) L = (cv * 64 + sin8((st.o >> 8) + c * 82 + r * 41) * 2 + 128) >> 8;
  const uint8_t up = on && k > 3 && k < 7 ? 5 : 4;
  int8_t j = bt - cy + up;                                       // the first row of the dragon in this strip; the fire is rows 14 and on
  uint8_t *b = band + c * 3;                                     // always 4 pixels in from a byte's edge
  for (uint8_t y = BAND; y; y--, j++, b += 15)
  {
    if (j < 0) continue;
    uint16_t w;
    if (j < 14) w = pgm_read_word(dragon + j);
    else
    {
      const uint8_t i = j - 14; if ((int8_t)i >= L) break;
      uint8_t h = on ? 2 + i : 1 + ((i + 1) >> 1), m = i + st.dir; const uint8_t e = L - i + (on ? 3 : 0);
      if (h > (on ? 7 : 4)) h = on ? 7 : 4;
      if (h > e) h = e;
      if (m > 10) m -= 11;
      w = pgm_read_word(&fire[i > 3][m]) & pgm_read_word(fireWide + h);
    }
    const uint8_t a = w >> 8, z = w; b[0] |= a >> 4; b[1] |= a << 4 | z >> 4; b[2] |= z << 4;
  }
}

const Screen menu[] PROGMEM = {
  { swordTile, swordUpdate, swordTrick, ROAMS }, { gemTile, gemUpdate, 0, ROAMS }, { skullTile, 0, 0, 0 }, { potionTile, 0, 0, 0 },
  { coinTile, coinUpdate, 0, ROAMS }, { keyTile, keyUpdate, keyTrick, 0 }, { eyeTile, 0, eyeTrick, 0 }, { mimicTile, 0, mimicTrick, 0 },
  { torchTile, 0, 0, 0 }, { bombTile, bombUpdate, 0, 0 }, { mushTile, mushUpdate, 0, 2 }, { scrollTile, 0, 0, 0 },
  { ringTile, ringUpdate, 0, 0 }, { crownTile, crownUpdate, 0, 1 }, { shieldTile, shieldUpdate, 0, 1 }, { legTile, legUpdate, 0, 0 },
  { axeTile, axeUpdate, 0, 0 }, { bowTile, 0, 0, 0 }, { heartTile, heartUpdate, 0, 0 }, { bonesTile, 0, 0, 0 },
  { bookTile, bookUpdate, 0, 3 }, { wandTile, 0, 0, 5 }, { glassTile, 0, 0, 0 }, { amuletTile, amuletUpdate, 0, 0 },
  { ballTile, 0, 0, 0 }, { batTile, batUpdate, 0, ROAMS }, { spiderTile, spiderUpdate, 0, 3 }, { slimeTile, slimeUpdate, 0, 0 },
  { hammerTile, hammerUpdate, 0, ROAMS }, { gobletTile, gobletUpdate, 0, 0 }, { spikeTile, 0, 0, 0 }, { gateTile, 0, 0, 0 },
  { runeTile, 0, 0, 0 }, { bagTile, bagUpdate, 0, ROAMS },
  { potTile, 0, 0, 0 }, { blockTile, 0, 0, 0 }, { sawTile, sawUpdate, 0, 0 },
  { chainTile, chainUpdate, 0, ROAMS }, { tridentTile, tridentUpdate, 0, 0 }, { portalTile, portalUpdate, 0, 3 },
  { ankhTile, ankhUpdate, 0, ROAMS }, { dragonTile, dragonUpdate, 0, 0 },
};
#define SCREENS (sizeof menu / sizeof menu[0])
#endif
