# Secret of Mana: Easy on the Eyes

**The Super Nintendo's Secret of Mana as a native Linux program, for people whose eyes notice everything.**

The boy, the girl and the sprite from 1993, now gliding at 240 pictures a second. The camera starts and stops softly. The stairs of the Water Palace no longer stutter. The white flicker in the story scenes is gone, and the earthquake sways instead of smearing. The flights over the world, by cannon and on Flammie, flow instead of crumbling. And with a pull of the left trigger, the whole game is saved right where you stand.

This game strained my eyes even more than *Chrono Trigger* did. Everything in it moves fast: walking is twice as fast as there, and three people, their weapons and half a dozen Rabites all move at once. So this version began the same way as the others, with one question: *why does this hurt my eyes?* Each answer was measured in the running game first and fixed after that. This page shows all of them.

**Linux only, released as an AppImage of about 3 MB. You need your own copy of the game (ROM).**

| | |
|---|---|
| **240** | pictures a second, from a game that takes 60 steps |
| **½** | of a pixel: how far the world moves from one picture to the next while you walk. It used to jump 2 whole pixels |
| **18,536** | game steps in a row, in 5 minutes of real play at 240 Hz, each with exactly its 4 pictures |
| **830,000** | times a person standing still was checked against the moving ground, in one test over about 130 places. Not one was sliding |
| **800×** | steadier: the ground under Flammie. Its speed usually changed by 1.6 pixels from picture to picture, now by 0.002 |
| **7** | rows on the Comfort page. Each one can be switched back to the original |
| **11** | save states: one on a button, nine to choose from, and one that undoes your last load |

> **Please read this first: I haven't finished the game yet.** I've played from the beginning to Gaia's Navel, and tried Northtown, the cannons and Flammie with later saves. This game also had more bugs to find than *Chrono Trigger* did, so there are probably some left. Save often, keep a normal save, and [tell me what you find](../../issues). [What was found and fixed so far](#bugs-found-along-the-way).

**Jump to:** [Features](#features) · [Download and play](#download-and-play) · [Controls](#controls) · [Save states](#save-states) · [How far it has been tested](#how-far-it-has-been-tested) · [What computer you need](#what-computer-you-need) · [How the tricks work](#how-the-tricks-work) · [Bugs found along the way](#bugs-found-along-the-way) · [Troubleshooting](#troubleshooting) · [Building it yourself](#building-it-yourself)

---

## Features

### Easy on the eyes

These are the seven rows of the **Comfort page**: press **Esc** (or **Options** on a PS4 controller) and choose **Comfort**. Don't like something? Turn it off. It changes at once and is remembered.

| Row | Choices (**default**) | What it does |
|---|---|---|
| **Camera** | **Gentle** / Soft / Instant | The view picks up speed and slows down, instead of jerking into motion. |
| **Diagonals** | **Even** / Original | Walking diagonally is as fast as walking straight. In the original it's 41 % faster. |
| **Flashes** | **Calm** / Original | No white flicker in story scenes, and no red-and-white burst when a boss is beaten. |
| **Shaking** | **Gentle** / Off / Original | Earthquakes, bosses and spells sway the ground softly instead of rattling it. |
| **Steps** | **Soft** / Original | The heroes' heads rise and sink softly instead of hopping with every stride. |
| **Still Softening** | **Off** / Light / Medium / Strong | No sudden snap to razor sharpness when the picture stops. |
| **Frame Rate** | **Smooth** / 60 | As many pictures as your screen can show (*Smooth 240* on a 240 Hz monitor), or one for every game step. |

**My own tip:** try *Still Softening* on **Medium** or **Strong** and walk around Northtown for a minute. I play on Strong. It's off at first because it's a matter of taste, but for me it's the row I'd miss most.

### Always on

- **Everything glides:** the map, the heroes, townspeople, enemies, bosses, arrows, thrown axes and boomerangs, damage numbers and the ring menu.
- **Stairs are even.** The original walks four steps and stands four steps, all the way down.
- **Townspeople walk instead of hopping,** and your two companions no longer twitch behind you.
- **The ring menu slides open.** When you stand high in the picture, the original pushes the whole map down in two big jolts. Here it slides.
- **Flying is calm.** The ground, the horizon, the haze and the shadow under Flammie all move evenly, and he is drawn whole in every picture.
- **Your screen is the clock.** On 240, 120 and 60 Hz screens every game step stays as long as the one before.

### Save states

Save anywhere: in a fight, with a ring menu open, even in the middle of a flight. **L2** saves and **R2** loads, or **F5** and **F6**. Nine more slots show the date, your level and the place. And there's an **Undo** for the moment you load by mistake. [More below.](#save-states)

### From the native port underneath

This version stands on [Jeffrey Wilbur's native port](https://github.com/jeff-strutb/secretofmana) (release 2.3), which already brings a lot:

- **Not an emulator.** The whole game was rewritten as readable C, routine by routine, and checked against the original.
- **Widescreen**, with more of the map at the sides.
- **No slowdown and no sprite limit**, and sound effects never cut a voice out of the music.
- **Up to three players**, on one computer or over the local network.
- **New Game +**, a second version of the game with changed combat, magic and balance, inspired by the hack *Secret of Mana, Turbo* ([what's in it](docs/som/native/PLUS.md)).
- **Many bugs of the original fixed**, and texts that the US version had softened are back to what they meant ([the whole list](docs/som/native/DEPARTURES.md)).
- **A pause menu in the game's own style**, where you can change every key and button.

> **If you are sensitive to flashing lights:** *Calm* removes the two flashes named above, and only those. Spells, shimmering enemies and whoever gets hit can still flash. After a boss, the whole picture still fades slowly to bright white, stays there for about four seconds and fades back. It doesn't flicker, but it is bright. Not every scene of the game has been checked.

---

## Download and play

1. Download the `.AppImage` from the [Releases](../../releases/latest) page.
2. Make it executable: right-click it, open **Properties → Permissions**, and tick **Allow executing as program**. Or run `chmod +x` on the file in a terminal.
3. Double-click it. When asked, choose your own ROM of **Secret of Mana (USA)**. The game checks that it's the right one, takes what it needs from it in about two seconds, and never asks again.

**Which ROM?** The USA release: 2 MB, a `.sfc` or `.smc` file, not patched or translated.

| | |
|---|---|
| **MD5** | `10a894199a9adc50ff88815fd9853e19` |
| **SHA-1** | `8133041a363e3cc68cedef40b49b6d20d03c505d` |

An extra 512 bytes at the start (a "copier header") are no problem. Your ROM file is only read, never changed.

Saved games, save states and settings are kept in `~/.local/share/secret-of-mana-eote`, so they survive updates.

**From a terminal**, or if no window appears to choose the file:

```sh
./SecretOfMana-EasyOnTheEyes-x86_64.AppImage "/path/to/Secret of Mana (USA).sfc"
```

The AppImage is **English only**. The port can also speak French, German and Japanese, but only with those ROMs and when you [build it yourself](#building-it-yourself).

---

## Controls

| What | Keyboard | PS4 controller |
|---|---|---|
| Move | Arrow keys | D-pad or left stick |
| Attack, talk, confirm | **Z** | ✕ |
| **Hold to run** | **X** | ○ |
| Ring menu, back | **A** | □ |
| Your companions' ring menus | **S** | △ |
| Switch hero | **Shift** | Share |
| Keep facing one way, previous / next | **Q** / **W** | L1 / R1 |
| Start: join or drop out, map while flying | **Enter** | press the right stick |
| Pause menu | **Esc** | Options |
| **Save state / load state** | **F5** / **F6** | **L2** / **R2** |
| Fullscreen | **F11** | |

Everything in this table but Esc, Options and the F keys can be changed under **Esc → Controls**. Other controllers work too, with the buttons in the same places. If you put one of the game's own actions on L2 or R2, that trigger belongs to the action and no longer saves or loads.

**Two or three players:** connect more controllers. Once the girl or the sprite is with you, another player joins with **Options**. All the comfort features stay on when you share one computer. In a game **over the network** they rest, because every machine has to calculate exactly the same thing.

---

## Save states

| | |
|---|---|
| **F5** or **L2** | Saves the exact moment at once, without a question. A small **Saved** appears in the corner. |
| **F6** or **R2** | Loads it again, also at once. |
| **Esc → Save State** | Nine more slots, each with its date and time, the leader's level and the place. |
| **Esc → Load State** | The same list, plus **Undo**. |

**Undo saves you from yourself.** Before every load, the game you were just playing is put aside. Loaded the wrong one? Load *Undo*, and you're back on the very same pixel. Do it again, and you're where you came from.

**The triggers are careful.** L2 and R2 count from halfway down, and only again once you've let go. A finger that rests on the trigger won't load over and over.

**The colours in the list tell you what you'll get:**

| Colour | What happens |
|---|---|
| Green | The very moment, with every enemy, every spark and the music |
| Yellow | Made by another version of the program: you start at the door you last came in by, with everything you own |
| Grey | Empty, or made by another version during a boss fight, a story scene or a flight: it can't be loaded |

> **Before you update to a new version, save at an inn as well.** Normal saves always work. A save state is a copy of the running program, and an exact copy only fits the version that made it.

---

## How far it has been tested

Honestly: less than *Chrono Trigger*. This is what I know.

| | |
|---|---|
| **Played by me, on my own screen** | From the beginning to Gaia's Navel: Potos, the first boss, the Water Palace, dungeons, shops, fights, the cannon |
| **Tried with later saves** | Northtown, and flying Flammie |
| **Only checked by a test program** | About 130 places with random walking, 75 rooms with 39 kinds of enemies and all weapons, 18 rooms with bosses |
| **Not tested** | The rest of the story, the ending, New Game +, more than one player, and playing over the network with this version |

The story, the maps and the fighting rules are not touched by the comfort features, so most of what could go wrong is in the picture. If you see something odd, set the rows of the Comfort page back to **Original** one at a time. If it goes away, tell me which row it was. That helps more than anything.

---

## What computer you need

| | |
|---|---|
| **System** | 64-bit Linux (x86-64) with glibc 2.31 or newer: about everything since 2020 |
| **Graphics** | A graphics card with a Vulkan driver |
| **Screen** | Any. 240 Hz is the most fun. 120 Hz is just as even, only with fewer pictures. 60 Hz shows the game's own 60 steps |

**Really tested:** CachyOS (KDE Plasma) with an AMD graphics card, a 1920 × 1080 monitor at 240 Hz and a PS4 controller. Anything similar should be fine, but that's my guess. If you try something else, I'd love to hear how it went.

**Other refresh rates** like 144 or 165 Hz work, but 60 game steps don't divide evenly into them, so some steps stay on the screen a little longer than others. If your monitor offers 120 Hz, try that.

**Windows and Mac:** there is no build, because I couldn't test one. The [original port](https://github.com/jeff-strutb/secretofmana) has both, without the comfort features.

---

## How the tricks work

The game itself still thinks in 1993: 60 steps a second, and every step has its picture. All the comfort work happens *between* the game and your screen. Walls, doors, enemies, hits and scripts are exactly where they always were. (One row is the exception, and [it says so](#even-diagonals-the-41--nobody-asked-for).)

**In this section:** [Half a pixel](#half-a-pixel) · [The clock](#the-screen-is-the-clock) · [Stairs](#the-stairs-of-the-water-palace) · [People and enemies](#people-rabites-and-bosses) · [Gentle camera](#a-camera-with-weight) · [Stopping](#the-art-of-stopping) · [Soft steps](#the-head-that-hopped) · [Diagonals](#even-diagonals-the-41--nobody-asked-for) · [Calm flashes](#calm-flashes) · [Shaking](#the-earthquake-that-was-a-smear) · [Ring menu](#the-ring-menu) · [Flying](#the-cannon-and-flammie) · [Still softening](#still-softening-blurring-the-picture-so-it-looks-sharper) · [Northtown](#the-paving-of-northtown) · [240 or 60](#240-or-60) · [How it was checked](#trust-but-check)

### Half a pixel

In *Secret of Mana* you walk **2 pixels per game step**, and run 3. That's fast. On a full HD screen, 2 of the game's pixels are about 11 of the screen's, so the whole world jumps by 11 pixels, 60 times a second. Eyes that follow the boy see that as judder and smear.

![The original stands for four refreshes and then jumps two whole pixels, this version goes half a pixel in every refresh](docs/images/half-pixel.svg)

Here every picture is drawn on the way from one step to the next: half a pixel when you walk, three quarters when you run.

- **Nothing is guessed.** The game always knows where everything was one step ago and where it is now. The pictures lie between those two, never past them. That costs at most one step of delay, 17 milliseconds.
- **People never tear.** A hero is a stack of little squares. All squares of a person travel together, by the one spot where that person stands. His shadow and his weapon go with him.
- **A cut stays a cut.** Doors, dark pictures and sudden jumps don't slide across the screen, and the words in a text box stand still.

### The screen is the clock

My 240 Hz monitor doesn't show 240 pictures a second. It shows **239.64**. The game's clock counts a perfect 60 steps, the screen gives 59.91, and the two slowly drift apart. Every now and then, one step stays on the screen a little too long or too short. You can't name it when you see it. It just isn't calm.

So the game measures the screen it is really on, and follows it: one step every four pictures, whatever the other clocks say. It runs about 0.15 % slower than before, and nobody will ever notice that.

In five minutes of play, **every one of 18,536 steps got its four pictures**. Counted in the screen's own refreshes, 99.66 % of them stayed for exactly four. Most of the rest are short spots that fit doors, when a new map is loaded behind a black screen.

### The stairs of the Water Palace

The big stairs there flickered so badly that I filmed them in slow motion. The reason is wonderfully simple: on stairs the game walks **four steps at full speed and then stands for four steps**. Then again. Seven or eight times a second, the whole screen goes and stops, goes and stops, all the way down.

![On stairs the original walks four steps and stands four steps, here the speed is an even one pixel per step](docs/images/stairs.svg)

On stairs, the heroes *and* the ground are now shown at the middle of their last 8 places. That is exactly one round of walking and standing, so nothing of the rhythm is left: **1.00 pixel in every single step**. You go down just as fast as before, only evenly.

Then the stairs looked smooth and still flickered. A video at 240 pictures a second showed the reason: the *places* were even, but the *poses* were not. With every halt, the game switched everybody from walking to standing and back. Now they simply keep walking. On one trip through the palace, the leader changes between standing and walking 12 times instead of 58.

### People, Rabites and bosses

Once the ground was smooth, everybody on it looked worse. It isn't that they had changed. The general judder had been hiding them.

- **Townspeople** only get their turn every few steps, so they move in little hops. They are now shown at the middle of about 12 steps, whole rounds of their own rhythm.
- **Your two companions** walk a little faster than the leader and have to wait for him all the time. That twitch behind you is now spread out over 8 steps.
- **Bosses** fly along circles and waves that the original rounds to whole pixels: one too many here, one too few there. Here they are shown on their true path. In 18 boss rooms, the moments when a boss stopped or turned for no reason dropped **from 8,116 to 289**.
- **Damage numbers** bounce evenly, and **arrows, axes and boomerangs** fly on a clean line.
- **Whoever gets hit** used to tremble 30 times a second. Now he sways softly (that belongs to the *Shaking* row).

Because you fight with them, enemies are shown as close as possible to where the game has them: only as many steps are averaged as one round of their rhythm needs. For a shot it's one step, for most bosses it's two, which is 1/30 of a second.

### A camera with weight

The original camera has no weight. One step it stands still, the next it moves at full speed, and here full speed is twice that of *Chrono Trigger*.

![The original camera is at full speed in one step, Gentle and Soft ramp up and down](docs/images/gentle-camera.svg)

The camera you see is the weighted average of where the game's camera was in the last 15 steps (*Gentle*) or 31 steps (*Soft*). The nice thing about an average is what it can't do:

- **It can't overshoot.** It has never been anywhere the game's camera hasn't.
- **It can't wobble.** It ends exactly where the game's camera stands, a quarter of a second later (*Gentle*) or half a second (*Soft*).
- **It bends evenly.** Across and down ease together, so a turn is a curve and not a corner.

While you walk, the picture trails by 14 pixels with *Gentle*, and 21 when you run. *Soft* trails further, so it's held on a leash: you never run out of your own picture. In 48,900 steps of random walking through about 130 places, the ground suddenly changed its speed 272 times with the original camera, and **10 times** with *Gentle*.

### The art of stopping

This one took three tries, and it was my own fault.

With the gentle camera, the leader stopped at once while the camera was still arriving. So on the screen he slid *back* by up to 14 pixels, right into the two who follow him. It looked like a rubber band. In the second try, the leader eased to a stop just like his friends. Better, but now his legs kept walking on the spot. And in his stride he leans forward by 3 pixels, so when he finally stood, his head moved back again.

The third try gets all of it at once. Whoever stops stands still in the same moment, glides the last few pixels, and his head comes from the stride into the standing pose exactly while he is still moving forward. Nothing ever goes back. In 23 measured stops, the head used to come back by 2.5 to 3.6 pixels each time. Now it's **0.0**, and once 0.2.

### The head that hopped

Walk around with the sword and look at the boy's face. His picture changes 12 times a second, and the poses don't sit on top of each other: in the wide stride his head is 4 pixels lower than when his feet are together, and a pixel or two to the side. When everything juddered, nobody saw it. When everything glides, his head bounces like a ball.

With *Soft* steps, the game finds the head in every pose by itself and moves it softly from one to the next, over 9 steps. The feet stay exactly where the drawing has them. What lies between gives way line by line. Nothing is blended or blurred, so he stays as crisp as he was drawn.

| Hops of a whole pixel or more, in the same walk | Original | Soft |
|---|---|---|
| Boy | 132, the biggest 6.2 pixels | biggest move 1.2 |
| Girl | 45, the biggest 4.8 pixels | biggest move 1.0 |
| Sprite | 72, the biggest 8.0 pixels | biggest move 1.6 |

One thing I left alone: the sword still points a different way in each pose. There are no drawings in between, and I didn't want to invent any.

### Even diagonals: the 41 % nobody asked for

Hold right, and you go 2 pixels per step. Hold right *and* down, and you go 2 pixels each way at the same time. By Pythagoras that's 2.83 pixels. So the whole world suddenly rushes by 41 % faster whenever you turn a corner.

![Straight on 2.00, diagonally in the original 2.83, diagonally here 1.94](docs/images/diagonals.svg)

With *Even*, the leader goes 11 pixels each way in 8 steps instead of 16. That's 1.94 per step, practically the same as straight on. They are spread as evenly as whole pixels allow, so no wall, door or script notices anything, and the parts of a pixel in between are shown to you. Along a wall you keep your full speed.

This is **the only row that changes the game itself** a little: diagonals take longer, in a fight too. *Original* brings the old speed back.

### Calm flashes

In story scenes, the game likes to flash the ground **full white in every other step**. That is 30 times a second, sometimes for seconds. Twenty-two events of the game do it. That's hard on anyone's eyes, and mine are not just anyone's.

![The original switches the ground to full white and back 30 times a second, Calm brightens it slowly by a third and lets it go](docs/images/calm-flashes.svg)

With *Calm*, the ground slowly gets about a third of the way brighter and slowly comes back. You still see that something magical is happening. People keep their own colours. In a test scene, the number of times the whole picture jumped in brightness fell **from 244 to 0**. And everything that waits for the flash waits exactly as long as before, so the story stays in step.

**When a boss is beaten**, he used to cycle through his colours in every step, under explosions in white and red, and burst into dots that switch between the two. Now his colours stand still, the explosions stay close to one warm orange, and each dot keeps its colour. In one boss room, 7,591 points of the picture flickered to another colour and straight back. Now it's 3.

### The earthquake that was a smear

Before the first boss there's an earthquake. I filmed it in slow motion, because it didn't look like shaking to me. It looked like *a crazy blur*.

The original moves the ground by 2 pixels and back, 30 times a second, while the people on it stand perfectly still. That is so fast that you don't see a shake at all, only two pictures on top of each other. (And my own gliding had made it worse, by politely smoothing the way between them.)

![The original jumps between two places 30 times a second, Gentle sways softly five times a second](docs/images/gentle-shaking.svg)

*Gentle* turns it into a real sway: 5 times a second, a pixel and a half to each side, softly in and softly out, with **everybody on the ground swaying along**. The biggest move from one picture to the next is 0.19 pixels. It goes for earthquakes, bosses and spells alike, and it lasts as long as the original. *Off* keeps the ground still.

### The ring menu

The ring needs room around the hero. If he stands high in the picture, the original pushes the whole map down by up to 28 pixels to make space, in **two steps**. You open that menu hundreds of times, and each time the world jolts, once when it opens and once when it closes.

Now the map slides there in a bit under half a second, and the ring flies to the place where it will be and arrives together with it. The biggest move from one picture to the next went from 14 pixels to **0.4**. The icons themselves turn smoothly too.

### The cannon and Flammie

The Cannon Travel Center shoots you across the world, and later Flammie carries you. This is the Super Nintendo's famous *Mode 7*: a flat map, tilted and turned so that it looks like a landscape below you.

The original calculates that landscape with very coarse numbers, 60 times a second. A tree gliding past below you usually changes its speed by 1.6 pixels from one step to the next, and in rough moments by 9. The ground doesn't flow, it crumbles.

Here the flight is calculated anew for **every single picture**, with real fractions, and the landscape narrows towards the horizon from one line of your *window* to the next, not of the old picture.

| How much the ground's speed changes from picture to picture | Original | Here |
|---|---|---|
| Flammie, usually | 1.6 pixels | **0.002** |
| Flammie, in the roughest moments | 9.3 pixels | **0.08** |
| Cannon, usually | 1.5 pixels | **0.004** |

- **Turning and climbing** set out and stop softly, with the *Camera* row.
- **Flammie is whole.** The original draws his six parts in turn, half of them in each step. Here all of them are there all the time.
- **His shadow stands still.** It was black in one step and gone in the next. Now it's always there and half as dark, which is what your eyes made of it anyway.
- **The haze** at the horizon is a smooth fade instead of a few hard bands.
- **When he comes to your drum call,** the clouds and his spin glide too.

### Still softening: blurring the picture so it looks sharper

This is the strangest trick here.

On an LCD or OLED monitor, every picture stays lit until the next one arrives. While your eyes follow a moving map, each held picture smears a tiny bit across your retina. So a scrolling map always looks *slightly* soft. The moment you stop walking, the smear is gone and the picture snaps to razor sharp. That snap happens every time you stop, hundreds of times an hour, and sensitive eyes read it as a small flash.

The usual cures work on the moving side. This one goes the other way: **it softens the still picture to match the moving one.**

![The softening fades to zero while walking and comes back after stopping](docs/images/still-softening.svg)

- It's a very light 3 × 3 blur with a reach of **a quarter of a game pixel**: a bit more than one pixel of a full HD screen. *Light* mixes in 25 % of it, *Medium* 40 %, *Strong* 65 %. Pixel art stays pixel art, and text stays easy to read.
- **The amounts aren't random.** Walking at 240 pictures a second smears about half a pixel. *Strong* has just as much when you stand, so moving and standing look the same.
- **It's tied to the camera.** At walking speed it's gone completely, and the moving picture is bit for bit the sharp one. It fades in and out within a fifth of a second and never switches.
- The pause menu always stays sharp.

It was first made for [Final Fantasy Mystic Quest](https://github.com/gabbycat4/FinalFantasyMysticQuestWidescreenEasyOnTheEyes).

### The paving of Northtown

Northtown's streets are the finest pattern in the game so far: every pixel is different from the one beside it. There the softening looked *off* to me, no matter how strong it was, and it took a while to find out why.

On a full HD screen, one pixel of the game is **5.65 screen pixels** wide. That isn't a whole number, so the edges of the stones fall somewhere between two screen pixels. While the ground glided, they fell somewhere *else* in every picture. So the whole street shimmered faintly, 240 times a second. You don't see that as shimmer. You see it as strain.

Now the ground always lands on **whole pixels of your screen**, and everybody who stands on it lands there too. The pattern is moved and never recalculated: from one step to the next, less than 0.2 % of it changes at all. That was the day I could walk through Northtown without feeling anything in my eyes.

### 240 or 60

*Smooth* gives you as many pictures as your screen can show, and tells you how many that is. *60* shows one picture for each game step, and reacts a tiny bit faster: up to one step, since there's nothing to wait for in between.

Try it once. Set it to **60**, run across a field, and then switch back to **Smooth**.

### Trust, but check

A comfort feature that breaks the game isn't comfortable. So every change had to prove two things: that it does its job, and that it leaves everything else alone.

- **Switched off means off.** With the comfort features off, the pictures are compared with the original port's **bit for bit**: 407 of them on maps after every single change, and hundreds more in fights, in flight and with the ring menu open. Any difference is a repair [from the list below](#bugs-found-along-the-way).
- **Nobody slides.** Someone who stands still must stay glued to the ground, however the camera moves. The last big test took 62,700 steps through about 130 places and looked 830,000 times.
- **The test can fail.** To be sure of that, a mistake of 1/256 of a pixel was planted on purpose. It was found.
- **A state is a state.** Save, walk on, load, walk the same way again: the whole memory of the game is the same, byte for byte, and so is the picture.

[`notes.txt`](notes.txt) is the diary of this version, with every measurement, wrong turn and fix, including the hero who ran on the spot. The figures on this page are drawn by [`docs/readme_figures.py`](docs/readme_figures.py) with the game's own formulas.

---

## Bugs found along the way

More turned up here than in *Chrono Trigger*, which is the other reason I'm careful with promises. The ones below are all fixed.

**Already there, most of them in the wide picture:**

- **A black box covered the shopkeepers** in inns and shops. The wide view hides rooms you can't reach by painting them black, and it took a plain red wall for such a room. 34 places had wrong dark patches, 22 of them inns and shops.
- **Everybody vanished on a ledge in the Water Palace**, in the dark parts between the waterfalls.
- **People turned light blue** for one step whenever the ring menu opened or closed. That one is in the original from 1993 too.

**Made by me, and gone again:**

- Bosses with wings and arms slid when they should have changed their pose at once.
- The earthquake became a smear, the leader snapped back when he stopped, and for one evening he ran on the spot.

**Known and still open:**

- The globe, the flat world map (Start while flying) and three boss rooms with a turning floor still move by whole pixels.
- The picture gets dark at once when the ring menu opens, instead of fading.
- With *Gentle*, a landing on Flammie comes a tiny bit earlier than it looks.

Something else? [Open an issue](../../issues), and add a save if you can.

---

## Troubleshooting

- **"The game could not start":** it needs a Vulkan driver. On Arch and CachyOS that's `vulkan-radeon`, `vulkan-intel` or `nvidia-utils`; on Ubuntu and Fedora it's in the Mesa packages or the NVIDIA driver. What the game said is in `~/.local/share/secret-of-mana-eote/last-start.txt`.
- **The ROM is refused:** the message says why. Most often it's still zipped, it's the Japanese or a European version, or it has been patched.
- **No window asks for the ROM:** start the game once from a terminal [with the ROM behind it](#download-and-play), or install `zenity` or `kdialog`.
- **It stutters:** close busy programs, check that your screen really runs at 120 or 240 Hz, or set *Frame Rate* to 60. Screen recorders can cause it too.
- **The picture snaps when you stop:** set *Still Softening* to *Medium* or *Strong*. It's off at first. Camera has to be *Gentle* or *Soft*.
- **R2 loads, but you want it as Start again:** choose it for Start under **Esc → Controls**. Then it's Start and nothing else.
- **The sound comes out of the controller:** a wired PS4 controller is also a sound card. Pick your speakers in your system's sound settings.
- **The AppImage won't start:** if FUSE is missing, run it with `--appimage-extract-and-run`.
- **Start over with another ROM file:** run it with `--new-data`. Your saves stay.

---

## Building it yourself

Only needed if you want to change the code, or play in another language. **None of the game's data is in this repository**, so you need your own ROM for this as well.

You need Git, CMake 3.20 or newer, Ninja, Clang, LLVM, Python 3, and the headers of Vulkan, X11 and ALSA. The [engine](https://github.com/gabbycat4/nativeshvc/tree/easy-on-the-eyes-som) has to lie beside this repository, in a folder called `nativeshvc-som`.

Arch / CachyOS:

```sh
sudo pacman -S --needed git cmake ninja clang llvm python vulkan-headers glslang libx11 alsa-lib
git clone -b easy-on-the-eyes-som https://github.com/gabbycat4/nativeshvc.git nativeshvc-som
git clone -b easy-on-the-eyes https://github.com/gabbycat4/SecretOfMana-EasyOnTheEyes.git
cd SecretOfMana-EasyOnTheEyes
mkdir -p references
cp "/path/to/your/rom.sfc" "references/Secret of Mana (USA).sfc"
python3 native/som/tools/convert.py
CC=clang ../nativeshvc-som/tools/nshvc-build linux native/som
./native/som/build/linux/som
```

`convert.py` takes a few seconds. It tells you which other ROMs would add a language. The AppImage is made by [`packaging/linux/make_appimage.sh`](packaging/linux/make_appimage.sh), which also searches the finished files for anything that comes from the ROM.

**Where to look:** the comfort features live in [`native/som/src/eyes/`](native/som/src/eyes). About the decompilation this all rests on, read [its own README](docs/DECOMPILATION.md).

---

## Legal

You must own *Secret of Mana*. No ROM is included here or in the download, and no data taken from one.

*Secret of Mana* is a trademark of Square Enix. This is an unofficial fan project, not affiliated with or endorsed by Square Enix or Nintendo.

Nobody here claims any rights to the game or its decompiled code. The tools and the Easy-on-the-Eyes additions in this repository are dedicated to the public domain ([CC0 1.0](LICENSE)). The engine, nativeshvc, is under the [GNU Affero General Public License 3.0](https://github.com/gabbycat4/nativeshvc/blob/easy-on-the-eyes-som/LICENSE), and that applies to the finished program.

## Credits

- **[Jeffrey Wilbur](https://github.com/jeff-strutb)** (Strut B, LLC): the [decompilation of Secret of Mana](https://github.com/jeff-strutb/secretofmana), the native port with its widescreen and network play, and [nativeshvc](https://github.com/jeff-strutb/nativeshvc), the engine it runs on. Without his work there would be nothing here to make smooth.
- The makers of [Secret of Mana, Turbo](https://www.romhacking.net/forum/index.php?topic=27890.0), whose hack inspired the port's New Game + and found many of the original's bugs.
- Easy-on-the-Eyes work by gabbycat4, with Claude (Anthropic).

**More games that are easy on the eyes:** [Chrono Trigger](https://github.com/gabbycat4/ChronoTrigger-EasyOnTheEyes) · [Final Fantasy Mystic Quest](https://github.com/gabbycat4/FinalFantasyMysticQuestWidescreenEasyOnTheEyes)
