# Emaki

[![A level written in Emaki in under a minute: dialogue, reference pictures, arrows, and an agent that draws the map](film/launch.webp)](film/launch.mp4)

**[Watch it with sound](film/launch.mp4)** (53 seconds): one level, from its first line of dialogue to a map.

<sub>The agent and the arrows between blocks are being tested on the [`agents`](https://github.com/gbart0198/emaki/tree/agents) branch and are not in `main` yet.</sub>

An *emaki* is a Japanese picture scroll that tells a story in pictures and words, read a stretch at a time.

A blank page, a blinking cursor and Vim's keys. Written in [Blood](https://github.com/anomalyco/blood) on Blood's own `ui` package, for Windows.

[Watch the teaser](film/teaser.mp4) (51 seconds, with sound). Early days: Windows only, and there is no download yet, so [build it](#working-on-it) first.

Then start `dist/Emaki.exe` (the `fonts` and `sounds` folders stay beside it), or give it a file: `"Emaki.exe" some.md`.
Notes are plain `.md` files in `Documents/Emaki`, saved by themselves a moment after you stop typing.

| Keys | |
|---|---|
| `:` or Ctrl K, Ctrl Shift P | commands; a few letters find one. `:w`, `:q`, `:wq`, `:12` work too |
| Ctrl P | open a note (`>` there goes to commands) |
| Ctrl Space | the board: step back from the page and see it among other blocks |
| Ctrl E | the rendered page beside the text |
| Ctrl N, Ctrl S, Ctrl Q | new, save, quit |
| Ctrl M | typing sound on or off; `:sounds` chooses one and plays it as you walk the list |
| Ctrl . | focus: only the paragraph you are in stays bright |
| Ctrl Enter | tick a task |
| Ctrl + and Ctrl −, F11 | text size, full screen |

**The board.** A note can have writing, pictures and drawings around it. Drop a picture anywhere, or paste one. Double-click to write.

| Keys on the board | |
|---|---|
| `1`–`5` | pointer, writing, marker, highlighter, eraser (also `v t m n e`); `c` next colour |
| `h j k l`, arrows or `H J K L` | choose the next block, move the chosen ones |
| Enter or double-click, Esc Esc | write in a block, leave it |
| `o` | write right under the chosen block, for a caption |
| `x`, `u`, Ctrl R, Ctrl D, Ctrl A | delete, undo, redo, duplicate, choose all |
| wheel, Ctrl wheel, Space or middle button and drag, `0` | move, zoom, move, see everything |
| Ctrl G | tidy the blocks into rows |

Marker and highlighter stick to the picture or text they are drawn on. Blocks and pictures are kept in `Name.files` beside `Name.md`.

**Vim:** counts, `h j k l w b e W B E 0 ^ $ gg G { } f F t T ; , % * # n N`, `d c y > < gu gU g~` with motions and
text objects (`iw aw ip ap i" i( i[ i{ i* …`), `x X s S r ~ J D C Y p P u Ctrl R .`, `v V`, `/ ?`, `zz zt zb ZZ`.
`j` and `k` go by the rows you see. Copied text is shared with other programs. Not there: macros, marks, named registers, block selection, `:s`.

## Working on it

```sh
. ./env.sh                      # Blood and Clang on the path
blood test src/
blood build -o "dist/Emaki.exe" && cp -r fonts sounds dist/
"dist/Emaki.exe" --shots shots/script.txt shots/out   # plays keys without a window and takes pictures
```

| File | |
|---|---|
| `src/vim.blood`, `src/text.blood` | the editor: keys in, text out; wrapping and looks of Markdown while writing |
| `src/page.blood` | the rendered page (parsed by Blood's `md`) |
| `src/launch.blood`, `src/app.blood` | commands, and everything the app knows |
| `src/view.blood` | drawing and springs |
| `src/board.blood`, `src/desk.blood`, `src/boardview.blood` | blocks and ink; tools and gestures; drawing the board |
| `src/sound.blood`, `native/emaki_win.c` | the keyboards; mixer, pictures, clipboard and dropped files |
| `src/film.blood`, `film/` | the teaser, played from `film/teaser.txt` |
| `src/main.blood`, `src/files.blood` | window, files, clipboard |

The keyboard recordings are from [kbsim](https://github.com/tplai/kbsim) by Thomas Lai (MIT, `sounds/LICENSE-kbsim.txt`), softened a little.
The fonts are IBM Plex (SIL Open Font License, `fonts/OFL.txt`).
