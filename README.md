![LOOT StP](images/banner.png)

# LOOT StP

42 walls of dungeon loot for the Razmasynth Telewizor 26', a black-and-white video synth module for eurorack. Swords, gems, potions, crystal balls, and chests that bite.

By SPIKE the Percussionist ([@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist)). Telewizor hardware and original firmware by [Razmasynth](#credits).

**[How to install](#how-to-install)**

**[Read the manual (PDF)](LOOT_StP_manual.pdf)**: every screen, and what CV and TRIG do in it.

## Controls

| Control | What it does |
|---|---|
| TRIG IN | a random other screen |
| MENU | next screen |
| MENU held for 1 second | lock or unlock the screen (a padlock shows). Locked, a gate sets off its trick |
| CV IN | plays the screen |
| FX held | black and white swapped |

## The screens

All 42 screens by [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist). The tricks also happen by themselves, every 10 to 27 seconds.

![All the screens](images/patterns.png)

| Screen | CV | Trick |
|---|---|---|
| **Sword** | how fast the columns slide past each other | every sword spins to point the other way, and the columns reverse |
| **Gem** | how fast the wall drifts | a glint sweeps across, with sparkles |
| **Skull** | how far the jaws hang open; neighbours are opposite | the jaws chatter and the eyes light up |
| **Potion** | how full the bottles are | the corks pop and the potions boil over |
| **Coin** | how fast they spin | the whole hoard drops, like a jackpot |
| **Key** | how fast the rows slide past each other | every key makes a quarter turn, as if in a lock |
| **Eyeball** | where they look, left to right | a blink runs across, then they all look around in a panic |
| **Mimic** | how many of the chests are alive | a few chests bite, even when they all look safe |
| **Torch** | how high the flames burn | they all blow out, then relight one by one |
| **Bomb** | how fast the fuses burn | a chain of explosions |
| **Mushroom** | how much they sway | they puff out spores |
| **Scroll** | how far they unroll | they snap shut, then roll open again |
| **Ring** | how fast they turn | the stones flash in a wave |
| **Crown** | how high they bob | the jewels twinkle in a wave |
| **Shield** | how fast the emblems change | a hit shakes them, with sparks |
| **Chicken leg** | how much they wobble | eaten bite by bite, down to the bone |
| **Axe** | how fast they tumble | they all rear up and slam down, chips flying |
| **Bow** | how far the bows are drawn | they all fire, and the arrows fly past |
| **Heart** | how fast they beat | they break in two, then mend |
| **Bones** | which way they point | they rattle, then stand up as little skeletons and dance |
| **Spellbook** | how fast the pages turn | the spell gets out |
| **Magic wand** | how many sparks fall off the stars | every wand casts a ring of sparks |
| **Hourglass** | how much sand has run through | they flip over and the sand starts again |
| **Amulet** | how wide they swing | the eye in each one opens and glares |
| **Crystal ball** | how thick the mist gets | the mist clears, and each ball shows a vision |
| **Bat** | how wide they swoop | they all scatter upward, then flutter back down |
| **Spider** | how far down they hang | they drop, dangle and climb back up |
| **Slime** | how high they hop | each one splits in two, then they ooze back together |
| **War hammer** | how fast the columns slide past each other | they swing over and pound twice |
| **Goblet** | how fast the rows slide past each other | bottoms up: they all turn over and back |
| **Spike trap** | how far the spikes stick out | they stab up, row after row |
| **Dungeon gate** | how far the gates are raised | they all slam shut, then creep open again |
| **Rune stone** | which runes are carved | the runes light up in a wave |
| **Bag of gold** | how high they hop | they burst open, coins everywhere |
| **Cauldron** | how hard they boil | they rattle and boil over |
| **Stone crusher** | how high they hang | they slam down, dust flying, and grind back up |
| **Saw blade** | how fast they spin | every row races along its slot and back |
| **Chains** | how fast they are hauled | a hard yank: they rattle |
| **Trident** | how hard they stab | they turn over and strike down |
| **Portal** | how fast they swirl | they close to a dot, then burst open |
| **Ankh tablet** | how fast the columns slide | black and white swap in a wave |
| **Dragon** | how much fire they breathe | they rear up, then a wide blast of fire |

## Files

| | |
|---|---|
| `LOOT_StP.hex` | compiled and ready to upload |
| `SPIKE_Telewizor26_LOOT/` | the full sketch, as it runs on my module |
| `LOOT_StP_manual.pdf` | the manual |

## How to install

For the **Telewizor 26'**. Not for the older FR-4 Edition. You need a USB cable that fits the Arduino Nano on the module and carries data (some only charge).

> **First: rack power off. Then take the module out, and unplug the ribbon cable and every patch cable.** Never connect USB while the module has rack power. A patched cable can also make the upload fail.

### 1. Get ready

1. On this page, click **Code**, then **Download ZIP**, and unzip it.
2. Install the [Arduino IDE](https://www.arduino.cc/en/software) and open it.
3. In **Tools > Board > Boards Manager**, install **Arduino AVR Boards**.
4. In **Tools > Manage Libraries**, install **TVout** (1.0.2).

### 2. Connect the module

1. Plug the module into your computer by USB.
2. Choose **Tools > Board > Arduino AVR Boards > Arduino Nano**.
3. Choose **Tools > Processor > ATmega328P**.
4. Choose the module in **Tools > Port**. Not sure which it is? It's the one that disappears when you unplug the cable.

### 3. Save the firmware that's on it now

Installing replaces the module's firmware, so make a copy first. This step uses `avrdude`, which comes with Arduino AVR Boards. It's in:

- **Mac:** `~/Library/Arduino15/packages/arduino/tools/avrdude/`
- **Windows:** `%LOCALAPPDATA%\Arduino15\packages\arduino\tools\avrdude\`

In there, open the version folder, then `bin`. Run it in a terminal, with your own port in place of `PORT`:

```
avrdude -c arduino -b 115200 -p atmega328p -P PORT -U flash:r:my_backup.hex:i
```

### 4. Install

1. In the Arduino IDE, open `SPIKE_Telewizor26_LOOT/SPIKE_Telewizor26_LOOT.ino`.
2. Click **Upload** (the arrow) and wait for it to say it's done.

Or skip the sketch and send the ready-made file with `avrdude`:

```
avrdude -c arduino -b 115200 -p atmega328p -P PORT -D -U flash:w:LOOT_StP.hex:i
```

### 5. Put it back

Unplug USB **first**. Then reconnect the ribbon cable, the same way round as before, and turn the rack on. Our imp adventurer finds a treasure chest. Or does he? Then the module starts on a random screen. Nothing is saved.

### If it doesn't work

- **"not in sync" or it can't connect:** check that every patch cable is out, then try the other bootloader: **ATmega328P (Old Bootloader)** in the IDE, or `-b 57600` with `avrdude`.
- **No port shows up:** try another USB cable. Some Nano copies also need a CH340 driver.

## Building from the command line

```
arduino-cli compile -b arduino:avr:nano SPIKE_Telewizor26_LOOT
```

25544 / 30720 bytes of flash, 388 bytes of RAM globals.

## Credits

- **Telewizor** hardware and original firmware: Razmasynth, (c) Benoit Bender & Kévin Tkac 2016/2026
- **TVout** library: (c) 2010 Myles Metzer, MIT-style licence. Not included here
- **The imp** in the startup: from [pandemoNOIZium](https://github.com/SPIKE-the-Percussionist/pandemonoizium), SPIKE the Percussionist

## Licence

Shared with Razmasynth's permission under [Creative Commons Attribution 4.0 (CC BY 4.0)](https://creativecommons.org/licenses/by/4.0/): use it, change it and share it, as long as you give credit and say what you changed. Credit line:

> Telewizor by Razmasynth (Benoit Bender & Kévin Tkac), patterns by SPIKE the Percussionist
