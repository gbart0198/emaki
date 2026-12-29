#!/bin/sh
# Films the launch video: film/launch/shoot.sh, then node film/agents/cut.mjs film/launch.mp4 --launch
T="$(cygpath -m "${TEMP:-/tmp}")/emaki-film"; rm -rf "$T"; mkdir -p "$T/notes" "$T/out" "$T/game"
export EMAKI_HOME="$T/home" EMAKI_NOTES="$T/notes" EMAKI_CALLS="$T/calls"
N="$EMAKI_NOTES/The last letter.md"; : > "$N"
echo "# The last letter, a small top-down game. Maps go in maps/ as SVG." > "$T/game/README.md"
echo "{\"theme\":\"dusk\",\"zoom\":10,\"sound\":\"Cream\",\"volume\":3,\"focus\":false,\"split\":false,\"agent\":\"${AGENT:-OpenCode}\",\"models\":[\"${MODEL:-openai/gpt-6.2-astra}\"],\"projects\":[{\"note\":\"$N\",\"folder\":\"$T/game\"}]}" > "$T/out/settings.json"
timeout 560 dist/Emaki.exe --film film/launch/script.txt "$T/out" "$N"
grep -E "begin|end|\"act\"" "$T/out/marks.txt" | cut -c1-240; find "$T/game" "$T/notes" -type f
