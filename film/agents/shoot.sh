#!/bin/sh
# Films a real agent at work on the level: film/agents/shoot.sh, then node film/agents/cut.mjs
T="$(cygpath -m "${TEMP:-/tmp}")/emaki-film"; rm -rf "$T"; mkdir -p "$T/notes" "$T/out"
export EMAKI_HOME="$T/home" EMAKI_NOTES="$T/notes"
sh film/agents/board.sh > /dev/null
cp -r film/agents/game "$T/game"
N="$EMAKI_NOTES/The sunken bell.md"
echo "{\"theme\":\"dusk\",\"zoom\":10,\"sound\":\"Cream\",\"volume\":3,\"focus\":false,\"split\":false,\"agent\":\"${AGENT:-OpenCode}\",\"models\":[\"${MODEL:-openai/gpt-6.2-astra}\"],\"projects\":[{\"note\":\"$N\",\"folder\":\"$T/game\"}]}" > "$T/out/settings.json"
timeout 420 dist/Emaki.exe --film film/agents/script.txt "$T/out" "$N"
grep -E "begin|end|\"act\"" "$T/out/marks.txt" | cut -c1-170; ls "$T/game/levels"
