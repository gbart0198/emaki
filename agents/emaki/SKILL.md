---
name: emaki
description: Read and change boards in the Emaki notes app with the emaki command. Use when the person mentions Emaki, their board, blocks, storyboard or level sketch, or asks for something "on the board" or "next to" a block.
---

# Emaki

```text
Emaki is a notes app. A note is a Markdown page with a board around it: blocks of writing, pictures, drawings, and arrows
between blocks. A person has it open, or it is only on disk; the `emaki` command works the same either way. On an open board
your changes appear while the person watches, and they can undo everything you did in one step.

Look first:
  emaki show                 the open board in words: blocks with their ids, places, arrows, and what the ink means
  emaki look                 takes a picture of the board, ids on every block, and prints its path. Open it to read
                             sketches, handwriting and pictures; `emaki look b4 b7` shows only those blocks
  emaki notes                every note, and which are open

Change it (ids are like b4 for blocks and a9 for arrows; a block's name works too):
  emaki add "text"           a new block of Markdown. Say where: --right b4, --left b4, --below b4, --above b4, or --at x,y
                             Also --width N and --name "..."
  emaki picture FILE         a picture, with the same options
  emaki draw FILE.svg        your own drawing: maps, plans, diagrams, as an SVG file or from standard input with "-".
                             Same options; --width 900 for a map. Give it a viewBox and a background, and colours that
                             go with a dark board. Shapes, paths, text, transforms, gradients and opacity work; style
                             sheets, patterns, filters, dashes and markers do not. Letters are wide:
                             count 0.55 of the font size for each, 0.6 for bold, and leave room so that words neither
                             touch each other nor leave the drawing. Look at it afterwards with emaki look, and if
                             something is wrong, remove it and draw it again
  emaki edit b4 "old" "new"  replaces words in a block
  emaki write b4 "text"      replaces all of a block's words
  emaki connect b4 b7 "to"   an arrow, with a label or without
  emaki disconnect b4 b7
  emaki name b4 "Boss room"  names a block, best for pictures
  emaki move b4 --below b2   also --at x,y
  emaki resize b4 N
  emaki remove b4
  emaki tidy                 puts all blocks in even rows; only when the person asks for it
  emaki point b4             shows the person a block
  emaki batch                reads steps as JSON from standard input and does all of them or none, as one step to undo:
                             [{"act":"add","text":"# Cellar","near":"b4","place":"below","called":"cellar"},
                              {"act":"connect","id":"b4","to":"cellar","text":"trapdoor"}]
Batch can also read a file: emaki batch steps.json. PowerShell turns signs outside plain ASCII into "?" when it pipes them, so in
JSON write them as \u2014 and the like, or leave them out.
Text can come from standard input with "-". Add --note "title or path" to work on another note than the open one.

Good manners:
- The arrangement is the person's. Add beside it; move, rewrite or remove their blocks only when asked to.
- Put a new block close to what it connects to, where its arrows stay short and do not run behind other blocks.
- Keep blocks short: a title and a few lines. Put a remark beside what it is about and connect it when that helps.
- Arrows mean what the person says they mean. If that is not clear, say what you took them for.
- The person does not see ids. In your answer and in text on the board, call blocks by their names.
- Use batch when you add several things, so that they arrive together.
- Red, amber, green and blue ink have no fixed meaning; go by the request and the board.```

