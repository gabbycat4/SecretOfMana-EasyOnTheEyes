# The pause menu

Escape, or the menu button of any player's controller, holds the game and its sound and opens the menu; either shuts it again, and the game goes
on where it was. It looks like the game: its windows are the ones a talk on a map opens, in the style and the colour the players have chosen under
"Window Edit", with the game's letters, the blue frame of its menus round the choice and its corners round a control. The picture behind is
left as it is. It is one window with a plain heading; a frame of its own has only what can be chosen. All of it is drawn from the game's data (`src/pause/canvas.c`, `letters.c`), dot for dot over the game's picture.

On Android the game and its sound stand still while the device sleeps or another app is in front, and the menu is open when the player comes back, but not on the
title. A network game goes on meanwhile, so that nobody waits for him; one who hosts and has no guest is held like a player alone.

## What it has

The menu is four lists in two columns, each with its name in blue, the same everywhere; what is not there leaves no gap (`src/pause/panel.c`). What a setting is now
stands at the right of its line, in yellow.

| List | |
|---|---|
| Game | **Resume**; **Save State** and **Load State** (below) |
| Leave | **Quit to title**, not on the title; for a guest in a network game **Leave game** instead; **Quit game**. All ask once more |
| Settings | the **language** (below); **Add language**, on the title of a download that lacks one: its next start asks for the ROM; **Full screen**; the **Filter** (below); **Controls**, a page of its own |
| Play together | **Host game**, which lets others join over the network and, turned off, puts them out after asking once more; **Watch only**, by touch alone, which gives the hero to the computer: [NETWORK.md](NETWORK.md) |

In a network game the menu holds nobody but the player who has it open, and a guest's has no Save State, no Load State, no language and no Host.

The page of the controls has:

- **Player 1, 2, 3**, when several have controls to set: whose are shown. The controller whose menu button opened the menu shows its own player's.
- **The twelve controls**, named by what they do on a map. Choose one, then press the key or button it is to have. One that is taken already
  changes places, so every control always has one. The first player has a keyboard and a controller, and sees the names for the one used last;
  the others have a controller each. Where the game's own controller screen has changed buttons round, the names go with it.
- **Defaults**, the first controls again for the player shown, and **Back**.

The menu's own controls are fixed, so that nothing bound can lock a player out: arrows, cross or stick; Return or the lower button; Backspace, the
right button, Escape or the menu button to go back; or the mouse. Escape, Caps Lock, F11, F12, the system's keys and the menu button cannot be bound.

## The language

The line shows the language of now, English, Français, Deutsch or にほんご, and goes to the next one of those the game was built with, at once in the menu. With English alone it is not there. The game follows as soon as nothing of the old language is half read
(`src/system/language.c`): as a rule in its next frame, after a ring, a page of the menus or a message that is on the screen when that is shut. A page of a talk that waits for a
button is said again in the other language. Some events speak at places where the American version does not, 51 in Japanese, 8 in German and 3 in French; one of those goes to its end in the language it began in. On the
title the title begins again; the menu that chooses a game opens again.

The heroes' names turn too, for each language has letters of its own (`src/menu/hero_names.c`): kana into Latin letters by their sound, at most six; Latin letters stay, but only
German has Ä, Ö and Ü, which are A, O and U elsewhere. Turned back they are what was typed, and a saved game keeps that and its language.

## The filter

Off, as it is at first, or **Cathode ray**: the picture as on a television with a tube, with its lines, its slots and its glow. It is nativeshvc's own
(`nshvc_display_filter`, its `docs/api.md` section 3.1) and has nothing to set. All that is on the screen is seen through it, the menu and the controls for
touch too. It changes at once. In a network game each machine has its own.

## The save states

There are eleven, beside the four saved games of the original and apart from them: the one that is made and loaded at once, nine with numbers, and Undo.
One can be made anywhere but on the title: in a fight, with a ring open, in the middle of a talk, in flight. Loaded, the game goes on from that very frame.

- **F5 or the left trigger** saves the first one at once, **F6 or the right trigger** loads it at once, without the menu and without a question; two seconds
  long a small window says what happened. The triggers are those of the first player's controller. One counts from half way on, and again only when it was well back. Whoever binds one of
  the four to a button of the game has it for that alone. Not in a network game. On the title only loading works.
- **Save State** opens the list (`src/pause/slots_page.c`), on the first empty one with a number. An empty one is saved to at once; for another the menu asks first.
- **Load State** opens it on the one made last. It is there when there is any, on the title too.
- A row has the day and the time, the leader's level and the last place with a name. **Green** goes on from the very moment. **Yellow** was made by another build and
  begins at the way in: the door the party came through last, or the field they landed on, with all they had. **Dim** was made by another build in an event, a flight or a
  boss's fight, and cannot be loaded.
- **Undo** has what was played before the last loading, so it takes one back; loaded itself, the two change places. Nothing is kept on the title.
- The question is asked under the game as it shows one before it saves (`src/pause/card.c`): who is in the party with level, HP and MP, the last place with a name,
  the money, how often this one was saved, and the Mana power. Yes is chosen first; back, Escape or the menu button is no.

The files are `quick.sav`, `state1.sav` to `state9.sav` and `undo.sav` beside the saved games (`src/save/quick_save.c`): a head, the whole memory of the game's state, about 2 MB, and where
the sound driver was in its song. A note that sounds at that moment is not taken up again; the song goes on with the next ones. The window, the bindings and the
four saved games are not in it: a game saved in a slot after a save state is still there after loading it.

**Only the build that made it can load the memory.** It has the form this very program gives it, so the file has a print of the program's code and one of
`game.dat`. The head has the same form in every build. In it are the game as the original's own saving keeps it, and the way in (`game_way_in()` in `src/system/step.c`): from these
any build begins the place anew, as the title does with a saved game. Building the same version again gives the same program.

## Controllers

A new controller goes to the first player without one, and a window tells who plays with what for three seconds. What a controller holds as it is connected
counts only after it is let go. Buttons have the names that are printed on that controller.

The console's Start is on the right stick, pressed down, as the menu button pauses and the triggers save and load. In an `options` file from before, where it was on the right trigger, it is moved there once. In two places the menu button is Start all the same: for a player who can join
on a map, and where a name is entered, for the game's text there asks for Start.

## Played by touch

On a phone or tablet the first player's controls are on the screen from the start, elsewhere from the first touch; a key or a controller puts them
away until the next one. What is there goes by what the game does ([TOUCH.md](TOUCH.md)). The menu itself is worked by tapping.

A phone or tablet has the page of the controls only while a controller is connected, and only for the players who have
one; so does any other touch screen without a keyboard (`controls_can_be_set()` in `src/input/controls.c`). Without a controller there is no
Controls among the settings. It changes at once when a controller comes or goes. On a phone or tablet a control takes a button, never a key.

## What is kept

`options`, beside the saved games: full screen or a window, all the bindings, the language and the filter (`src/system/settings.c`). A file that
makes no sense is left out, and the defaults hold. The save states have files of their own (above). The game opens full screen until a window has been chosen.
