# Emaki

[![Planning a level in Emaki: a note, a map with the guard circled, a way under the bridge, and an agent that adds what is left to build](film/trailer.webp)](film/trailer.mp4)

**[Watch the trailer with sound](film/trailer.mp4)** (69 seconds): how do you get past a guard who sees the whole bridge?

> **Emaki is in alpha and still being developed**, for Windows and the Mac. Things may change or break, so keep copies of notes that matter. Found a bug or
> have an idea? Feel free to [open an issue](https://github.com/gbart0198/emaki/issues), or fork it and make a pull request; [Working on it](#working-on-it) says how to build it.

An *emaki* is a Japanese picture scroll that tells a story in pictures and words, read a stretch at a time.

A blank page, a blinking cursor and Vim's keys, or [ordinary ones](#keys-for-writing). Around the page is a board for blocks, pictures and drawings, which
an [agent](#agents) can work on beside you. Written in [Blood](https://github.com/anomalyco/blood) on Blood's own `ui` package, for Windows and the Mac.
The app is about 9,000 lines of Blood, in [`src/`](src). For the parts of the system it needs (sound, pictures and the words in them,
dropped files, starting agents, outlines of letters) the Mac's side is Blood too, in [`src/mac.blood`](src/mac.blood); on Windows it is two C files
of about 700 lines, in [`native/`](native). GitHub does not know Blood yet, so it shows no language for this project.

[Watch the teaser](film/teaser.mp4) (51 seconds, with sound), [an agent at work on a board](film/agents.mp4), or [a whole level written in a minute](film/launch.mp4).

**[Download it](https://github.com/gbart0198/emaki/releases)**, or [build it](#working-on-it). It is not signed yet, so Windows warns when you open it:
*More info*, then *Run anyway*. It needs Windows 10 (1809 or newer) or 11 and a 64-bit processor with AVX2 (most since about 2013).
On a Mac (Apple silicon, macOS 15 or newer) open the **dmg** and drag Emaki into Applications. It has no Apple Developer ID: macOS refuses it the
first time, and *Open Anyway* in System Settings, Privacy & Security lets it in. `sh build-mac.sh install` [builds it](#working-on-it) instead.

**emaki-setup** installs it for you alone, without admin rights; the zip runs from wherever you unpack it. Give it a file to open one: `Emaki.exe some.md`.

The installed Emaki looks for a new version once a day and offers it in the corner; **Update and restart** does the rest and opens your note again.
On a Mac that is the Emaki in Applications; without a Developer ID macOS may ask again after an update whether it may use your Documents.
`:update` looks at once, `:updates` turns the daily look off.

Notes are plain `.md` files in `Documents/Emaki`, saved by themselves a moment after you stop typing. The first Ctrl S asks for a name and a folder;
until then a note is called after the day and the time. `:folder` shows where a note is, and `:delete` moves it to `Documents/Emaki/.trash`.

**New to Vim?** Emaki starts with its keys. A blank note is ready to write in; Esc stops writing and `i` starts again. For ordinary keys press Ctrl K, type `vim` and press Enter.

The keys here are those of Windows. On a Mac ⌘ stands for Ctrl, except in Vim's own chords (Ctrl R, D, U, W) and for the board, which is Ctrl Space
there too, or ⌘ B; by words you go with ⌥, two fingers on the trackpad zoom, and Ctrl ⌘ F is full screen. The app shows the keys of the computer it runs on.

| Keys | |
|---|---|
| `:` or Ctrl K, Ctrl Shift P | commands; a few letters find one. `:w`, `:q`, `:wq`, `:12` work too |
| Ctrl P | open a note (`>` there goes to commands) |
| Ctrl Space | the board: step back from the page and see it among other blocks |
| Ctrl E | the rendered page beside the text |
| Ctrl N, Ctrl S, Ctrl Q | new, save, quit |
| Ctrl Shift S | save as: a copy under another name or in another folder (`:w some name` too) |
| Ctrl . | focus: only the paragraph you are in stays bright |
| Ctrl Enter | tick a task |
| Ctrl + and Ctrl −, F11 | larger, smaller: the text of the page, or the whole board; full screen |

The first time Emaki opens it shows you around: one thing at a time, and it waits until you have done it. F1 skips a step, and `:tour` plays it again, in a new note.

The commands start with those that are of use where you are. The others are found by typing, or with **Show all commands** at the end of the list:
`:sounds` chooses a typing sound and plays it as you walk the list, `:volume` opens a slider for how loud it is, `:mute` turns it
off and on, `:theme` shows the themes, `:date` writes today's date, `:copy` copies the whole note. `:keybinds` shows every key.

**Spelling.** `:spell` turns it on and off; it starts off. A slip of the fingers such as `teh` or `recieve` is corrected after the next space or Enter, or Esc with Vim keys: a red line is scribbled
under it, turns green as the word changes, and fades. Undo brings your word back, and Emaki leaves it alone until you close it. Words nobody knows stay underlined in red and are never changed by themselves;
code, links, file names and names with a capital are left out. The dictionary is that of Windows or the Mac, on your computer.

`z=`, or Ctrl `;` also while writing, lists what the word at the cursor could be, or the nearest underlined one on its line. Choose with a number, or `j` `k` and Enter;
`a` keeps the word for good, and asked again takes that back. `]s` and `[s` go from mistake to mistake. All of these are commands for your own keys:
`:suggest`, `:nextmistake` and `:prevmistake`, as in `nmap <leader>z :suggest<CR>` or `imap <C-l> <Cmd>suggest<CR>`.

**The board.** A note can have writing, pictures and drawings around it. Drop a picture anywhere, paste one, or choose one with `:picture`.
Double-click to write.

| Keys on the board | |
|---|---|
| `1`–`7` | pointer, writing, marker, highlighter, eraser, arrow, hand, as on the bar; `c` next colour |
| `h j k l`, arrows or `H J K L` | choose the next block, move the chosen ones |
| Enter or double-click, Esc Esc | write in a block, leave it (one Esc without Vim) |
| `r`, or Enter on an arrow | name a block, label an arrow |
| `o` | write right under the chosen block, for a caption |
| `/` or Ctrl F, then `n` and `N` | search the board: writing, names, labels, and the words in pictures; next, last |
| `x`, `u`, Ctrl R, Ctrl D, Ctrl A | delete, undo, redo, duplicate, choose all |
| the hand, or drag with Space, the right or the middle button | move the board |
| wheel, Shift wheel, arrow keys with nothing chosen | move it too |
| Ctrl wheel or Ctrl + and Ctrl −, `0`, `z` | zoom, see everything, go to the chosen blocks |

Drag with the arrow tool from one block to another; the arrow holds on to both when they move. Let go on the bare board and
it leads to a new block. `:scale` says what a step of the dots stands for, such as `1 m`, for boards that are plans.

`:tidy` puts all blocks into even rows.

Blocks you move or widen by hand snap to those around them: edges, middles, and the quarters of their sides, with a line that shows it.
Hold Ctrl to move freely; `:snap` turns it off.

The words in pictures are read by the text recognition of Windows or the Mac, on your computer, in the languages it has. Print and screenshots work
well, handwriting often does not. What was read is kept in `words.json` beside the pictures.

Marker and highlighter stick to the picture or text they are drawn on. Blocks and pictures are kept in `Name.files` beside `Name.md`.

## Agents

An agent can read a board and work on it beside you, from OpenCode, Antigravity, Pi, Claude Code, Codex or anything else that can
run a command. Emaki brings no agent of its own: install one of these and sign in to it first.

**From the board:** choose the agent once with `:harness`. Then choose some blocks, press Ctrl J and say what you want, or type a sentence after `:`. The agent gets the
board and what you chose. Its blocks come in while you watch, marked with its name until you take them up (`:accept` takes all), and one `u`
takes all of it back. Its answer appears in the corner; `:keep` puts it on the board. `:model` chooses the model (a few letters find one, Tab writes
it out), `:stop` stops the agent.

**With your files:** `:project` chooses a folder that agents asked from this note work in and may change. Emaki remembers it for each note; it does not
open the folder or show what is in it. Without one, an agent changes only the board.

Each question goes on with the conversation of the last one, as long as the agent and the folder are the same. `:fresh` starts a new one, and `:continue` turns
going on off and on. Codex starts afresh every time.

**From your harness:** the setup can put the `emaki` command on your PATH (from the zip, add its `bin` folder; from a build, `dist/bin`; on a Mac `ln -s /Applications/Emaki.app/Contents/Resources/bin/emaki ~/.local/bin/`). Give the agent [the skill](agents/emaki/SKILL.md) (or tell it to run
`emaki guide`). Then "look at my board" means the one you have open.

```sh
emaki show                                   # the board in words: blocks, places, arrows, and what your ink means
emaki look                                   # a picture of it, with a number on every block
emaki add "# Cellar" --below "Boss room"     # appears on the open board
emaki connect "Boss room" Cellar trapdoor
emaki draw map.svg --right "Boss room"       # a drawing of its own, such as a map
emaki batch < steps.json                     # several steps, all or none
```

`emaki guide` lists the rest: editing, moving, naming and removing blocks, and adding pictures.

A note that is not open is changed on disk by the same steps (`--note "its title"`). After every save `board.md` in the note's
folder has the board in words too, for those without the command.

**What an agent asked from the board may do:** read, and change that board. Only with a project folder may it also change files, there. It gets no free use of a shell. How that is held differs: OpenCode and Claude Code by permission rules,
Pi by having no shell at all, only an `emaki` tool, and Antigravity and Codex by their own sandboxes, in which commands reach only the
note's folder, the project and temporary files. Of your Codex settings only the model, the effort and the kind of sandbox count here: its
apps (your mail, say), plugins and MCP servers stay off, as they work outside that sandbox. Agents you run yourself have whatever rights you gave them.

## Keys for writing

**Vim:** counts, `h j k l w b e W B E 0 ^ $ gg G { } f F t T ; , % * # n N`, `d c y > < gu gU g~` with motions and
text objects (`iw aw ip ap i" i( i[ i{ i* …`), `x X s S r ~ J D C Y p P u Ctrl R .`, `v V`, `/ ?`, `zz zt zb ZZ`.
`j` and `k` go by the rows you see. Copied text is shared with other programs. Not there: macros, marks, named registers, block selection, `:s`.

**Without Vim:** `:vim` turns its keys off, and Ctrl K, `vim` on again. Then every letter writes, Shift and the arrows select, and Ctrl C, X, V, Z, Y, A and F do
what they do elsewhere. The board keeps its keys. Of your own keys for writing, those count that put commands on a chord or an F key, such as `imap <C-l> <Cmd>suggest<CR>`.

**Your own keys:** `:keys` opens `keys.vim`, a plain file with lines as in a vimrc. It is read again when you save it and leave insert mode.

```vim
" how long to wait for the next key
set timeoutlen=400
let mapleader = " "
" only while writing; pause between the two and you get jj
imap jj <Esc>
" a command, by the name it has after the colon
nmap <leader>e :preview<CR>
" b is the board
bmap <leader>a :all<CR>
```

`imap`, `nmap`, `vmap`, `omap` and `map` are for the modes they have in Vim. Maps never set off other maps, so `inoremap` and its
like mean the same here. `<Cmd>name<CR>` runs a command without leaving insert mode. Not there: `<expr>`, Alt keys, scripts.
Put comments on lines of their own.

`:keybinds` shows every key: first those that work everywhere, then yours, then each mode's; search it by word, key or mode. Rest the pointer on the name of the mode at the bottom left for
the keys of that mode, or on a button of the board's bar for its key. The tools of the board are commands too (`:pointer`, `:writing`,
`:marker`, `:highlighter`, `:eraser`, `:arrow`, `:hand`), so `bmap q :marker<CR>` puts the marker on `q`.

## Working on it

```sh
. ./env.sh                      # Blood and Clang on the path
blood test src/
sh build.sh                     # the app and the emaki command, into dist/
sh build-mac.sh                 # on a Mac: dist/Emaki.app with the command inside; `install` or `release` after it
sh release.sh                   # setup and zip in release/ (needs Inno Setup 6), signed when SIGN_CERT names a certificate
git push origin v0.0.11         # a tag makes a release on GitHub; it says what is in notes/v0.0.11.md
"dist/Emaki.exe" --shots shots/script.txt shots/out   # plays keys without a window and takes pictures
```

| File | |
|---|---|
| `src/vim.blood`, `src/text.blood` | the editor: keys in, text out; wrapping and looks of Markdown while writing |
| `src/page.blood` | the rendered page (parsed by Blood's `md`) |
| `src/update.blood`, `installer/` | looking for a new version and putting it in; the setup |
| `src/keys.blood` | your own keys: reading `keys.vim`, finding a map |
| `src/launch.blood`, `src/app.blood` | commands, and everything the app knows |
| `src/view.blood`, `src/volume.blood` | drawing and springs; the volume slider |
| `src/board.blood`, `src/desk.blood`, `src/boardview.blood` | blocks and ink; tools and gestures; drawing the board |
| `src/saveas.blood` | names and places for notes |
| `src/tour.blood`, `src/tourview.blood` | the tour of the first start: its stops and what they wait for; drawing it |
| `src/steps.blood` | which block `h j k l` lead to on the board |
| `src/suggest.blood` | the list of spellings under a word |
| `src/spell.blood`, `native/emaki_spell.c` | which words are looked up, what is corrected, and the line under them; the dictionaries of Windows |
| `src/find.blood`, `native/emaki_words.c` | searching the board; reading the words in pictures |
| `src/snap.blood` | falling in line with other blocks |
| `src/reading.blood`, `src/agent.blood` | the board in words, and what ink means; the steps of an agent |
| `src/models.blood` | the models each agent has, and finding one |
| `src/live.blood`, `src/cli.blood`, `src/guide.blood`, `agents/` | how command and app talk; the command; what agents are told |
| `src/sound.blood` | the keyboards |
| `src/native.blood`, `src/mac.blood`, `src/windows.blood` | what the system has to do; how the Mac does it, in Blood; how Windows does, handing over to `native/emaki_win.c` |
| `src/film.blood`, `film/` | the teaser, played from `film/teaser.txt`; the trailer is made in `film/trailer/` |
| `src/main.blood`, `src/files.blood` | window, files, clipboard |

The keyboard recordings are from [kbsim](https://github.com/tplai/kbsim) by Thomas Lai (MIT, `sounds/LICENSE-kbsim.txt`), softened a little.
The fonts are IBM Plex (SIL Open Font License, `fonts/OFL.txt`).

Emaki itself is under the [MIT licence](LICENSE).

## Code signing policy

Emaki is applying for free code signing by [SignPath.io](https://about.signpath.io/), with a certificate by
[SignPath Foundation](https://signpath.org/). Until that is granted, no build of it is signed.

- Committer, reviewer and approver: [Garrett Bartley](https://github.com/gbart0198). Every signature is approved by hand.
- Signed programs are built by [GitHub Actions](.github/workflows/build.yml) from the source here.

**Privacy.** This program will not transfer any information to other networked systems unless specifically requested by the user
or the person installing or operating it. Emaki has no account and no statistics. The installed
app asks GitHub once a day whether there is a newer version; that request holds no more than any visit to a web page, your notes
are never part of it, and `:updates` turns it off. A new version is only fetched when you say so. When you ask an agent (Ctrl J), Emaki starts the agent program you chose and installed yourself, which reads the board and sends what it needs to its own
AI provider under that provider's terms. `:model` starts that program too, to ask which models it has; nothing of your notes goes with that.
