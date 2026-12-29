#!/bin/sh
# Makes the level the film is about: what a person would have put on the board before asking.
E=dist/bin/emaki.exe; N="$EMAKI_NOTES/The sunken bell.md"; S="${N%.md}.files"
mkdir -p "$EMAKI_NOTES"; rm -rf "$S"
printf '# The sunken bell\n\nA drowned monastery. Find the bell, ring it, get out before the water rises.\n\nArrows are doors.' > "$N"
$E batch --note "$N" <<'J'
[{"act":"resize","id":"b1","width":400},
 {"act":"add","text":"# Gate\nThe way in. Chained from inside.","place":"0,300","width":250,"called":"gate"},
 {"act":"add","text":"# Cloister\nKnee-deep water. Two eels.","place":"370,300","width":250,"called":"cloister"},
 {"act":"add","text":"# Library\nDry shelves, a rope.","place":"740,120","width":250,"called":"library"},
 {"act":"add","text":"# Crypt\nThe bell is here.","place":"740,480","width":250,"called":"crypt"},
 {"act":"add","text":"# Bell tower\nWhere it has to hang.","place":"1110,120","width":250,"called":"tower"},
 {"act":"add","text":"# Well\nA way out?","place":"1110,480","width":250,"called":"well"},
 {"act":"connect","id":"gate","to":"cloister"},
 {"act":"connect","id":"cloister","to":"library"},
 {"act":"connect","id":"crypt","to":"well","text":"swim"},
 {"act":"connect","id":"library","to":"tower","text":"rope"}]
J
# All of it is the person's own work.
node -e 'const fs=require("fs"),f=process.argv[1],b=JSON.parse(fs.readFileSync(f));for(const k of [...b.blocks,...b.arrows])k.by="";b.shown=true;fs.writeFileSync(f,JSON.stringify(b))' "$S/board.json"
rm -f "$S/board.md"
