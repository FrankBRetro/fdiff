# FDiff

Shows what is different between two texts, or two folders, on the Atari ST, STE, TT and Falcon, and takes differences over from one side to the other. It runs in GEM windows under TOS, MultiTOS
and the like, with 80 columns or more, and was made with SpIDE, from the [spasm](https://github.com/FrankBRetro/spasm) project.

![FDiff](docs/fdiff.png)

## Use

*Two files...* (^O) asks for the left one, usually the older, and then for the right one. Two files can also be dropped on the window one after the other, or given by a desktop.

Lines that were changed are yellow, those that are gone red, and new ones green. In between stand `|`, `<` and `>`, which also tell it with few colours. Below the lists are the two lines at the cursor,
whole, with the part marked that is different. The space bar or ^N goes to the next difference, Backspace or ^P to the one before.

*To the left* (^L) and *To the right* (^T) take a difference over to that side, ^Z undoes it, as often as you like. Nothing is written before *Save* (^S). Lines keep the kind of ends that their
file has.

*View* leaves out what is equal, and says what does not count: blanks, capitals, empty lines. *Save a patch...* and *Copy the patch* write the differences like `diff -u`, for `patch` on other computers.

Files that are no texts are shown as numbers, and can only be compared.

### Folders

*Two folders...* (^F) lists the files that are not the same in both, with all that is in folders inside of them: which one is newer, and what is only in one of them. Files of the same size are read to be sure.
A double click compares two files, and the buttons copy those that are chosen to the other side. The button with the funnel also shows the ones that are equal.

## Scripts

With STREX, under MultiTOS, the port is `FDIFF.1`. A path with spaces stands in `""`.

| | |
|---|---|
| `COMPARE left right` | shows them; the answer is how many differences there are |
| `SAME left right` | 1 or 0, letter by letter |
| `DIFFERENCES` | a line each: the first and last line on the left, a bar, and on the right |
| `GOTO n`, `LEFT n`, `RIGHT n`, `LEFT ALL`, `RIGHT ALL`, `UNDO` | |
| `PATCH path`, `SAVE [LEFT\|RIGHT]` | |
| `IGNORE [BLANKS] [CAPITALS] [EMPTY]` | what does not count; without a word all does |
| `FOLDERS left right` | a line for each file that is not the same: `name\|size\|size\|OTHER`, `LEFT` or `RIGHT` |
| `COPY LEFT\|RIGHT name` | one of them, to that side |

The port also knows what every program made with SpIDE does: `GET`, `SET`, `CLICK`, `MENU`, `KEY`, `TYPE`, `FORMS`, `CONTROLS`, `THEME`, `ERROR`, `VERSION`, `QUIT`.

## Building

`make` in this folder, with the spasm project beside it (or `make SPASM=/where/it/is`). `FDIFF.PRG` is for every Atari, `FDIFF030.PRG` for a 68030 and up.
`make test` runs the tests on a simulated Atari. `FDIFF.PRJ` opens in SpIDE on the Atari too.

## Known limits

Both texts have to fit into memory. A line shows its first 250 letters. If two texts have very little in common, FDiff takes a good way through them instead of the shortest.
**Tested in the simulator of the spasm project so far, not on an Atari.**

MIT licence, see LICENSE.
