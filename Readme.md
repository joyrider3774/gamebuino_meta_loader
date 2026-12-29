# Gamebuino Meta list loader

A `LOADER.BIN` for the Gamebuino Meta that shows the games on the card as a list of folder names
instead of icons. It is Gamebuino's [Loader-META](https://github.com/Gamebuino/Loader-META) 1.2.6
with another game screen; the settings, languages, favorites, detail screen, recordings and demo
mode are the original's.

![The list of games, with a favorite at the top](screenshot.png)

To install it, keep a copy of the card's `LOADER.BIN` and put this one in its place. The `loader`
folder stays as it is. Settings and favorites are shared with the original, so either can be used.

| Button | In the list |
|---|---|
| up, down | previous, next game (goes round at the ends) |
| left, right | a page back, on |
| A | the game's title screen; A again starts it, MENU there makes it a favorite, B goes back |
| MENU | settings |

- Sorted by name, favorites first and in yellow. A selected name that does not fit scrolls.
- A game is a folder in the card's root with a `.bin` in it: the one with the folder's name, or
  the first. Room for about 700 games.
- Folder names over 38 characters, or with accents, are shown by their short name (`NAME~1`).
- Unlike the original it does not delete empty folders from the card.

## Building

Open `loader/loader.ino` in the Arduino IDE with the Gamebuino META board and library, and rename
the exported `.bin` to `LOADER.BIN`.

## Credits

The original loader is Gamebuino's [Loader-META](https://github.com/Gamebuino/Loader-META), by its
contributors:

- Sorunome
- Aurélien Rodot
- Julien Giovinazzo ([Julien-Gio](https://github.com/Julien-Gio))
- Henry Rodriguez ([leo-rp](https://github.com/leo-rp))

New here are the list (`list.ino`) and the code that finds and sorts the games (`games.ino`), with
small changes to `loader.ino` and `detail.ino`. A note at the top of each source file says so.

This is not an official Gamebuino release. Their repository states no license for the original
code, which remains theirs.
