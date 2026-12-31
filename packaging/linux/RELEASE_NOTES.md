The Super Nintendo's Secret of Mana as a native Linux program, for people whose eyes notice everything.

**You need your own ROM of Secret of Mana (USA).** Nothing from the ROM is in the download.

### New in 1.0.1

- **Running works again.** In 1.0.0, a dash (hold A) fell back to walking after one step with the *Gentle* or *Soft* camera. That was our own bug, not the port's. Now it runs exactly as in the original.

**Updating?** Save at an inn first. A save state may only fit the version that made it.

### What's in it

- **240 pictures a second:** the world moves half a pixel at a time instead of jumping by two. Or 60, with one switch
- **A gentle camera** that starts and stops softly
- **Even stairs:** no more walking and standing four steps at a time in the Water Palace
- **Calm flashes** in story scenes and when a boss is beaten, and **gentle shaking** in earthquakes
- **Soft steps:** the heroes' heads no longer hop with every stride
- **Smooth flights** by cannon and on Flammie, and a ring menu that slides open
- **Still softening** (off at first): no snap to razor sharpness when the picture stops
- **Save states:** L2 saves and R2 loads (or F5 and F6), nine more slots with dates, and an Undo
- Widescreen, no slowdown, three players and New Game +, from the [native port](https://github.com/jeff-strutb/secretofmana) by Jeffrey Wilbur

### Start it

1. Download the `.AppImage` below and make it executable (right-click → Properties → Permissions, or `chmod +x`).
2. Double-click it and choose your ROM. It asks only once.

It runs on 64-bit Linux from about 2020 on (glibc 2.31 or newer) with a Vulkan driver.

**I haven't finished the game yet.** I've played to Gaia's Navel, and tried Northtown and Flammie with later saves. More bugs turned up here than in Chrono Trigger, so there may be some left. Save often, at inns too, and please open an issue if you see something odd.

**If you are sensitive to flashing lights:** spells and whoever gets hit can still flash, and after a boss the picture fades slowly to bright white.

Everything else is in the [README](https://github.com/gabbycat4/SecretOfMana-EasyOnTheEyes#readme). Source of the engine: [gabbycat4/nativeshvc](https://github.com/gabbycat4/nativeshvc/tree/easy-on-the-eyes-som).
