# Under the lake

A small dungeon game. Levels are files in `levels/`, one JSON object each:

- `name`: the level's name
- `start`: the id of the first room
- `rooms`: `{ "id", "name", "text", "holds": [] }`, ids in lower case with dashes
- `doors`: `{ "from", "to", "kind" }`; `kind` is `door` unless the design says otherwise
