// Films the last moment on the board that shoot.mjs left, without asking the agent again: node film/trailer/shoot-end.mjs [path to the Emaki.exe the rest was filmed with]
import fs from 'fs'
import path from 'path'
import { execFileSync } from 'child_process'
const take = path.resolve('film/take-trailer').replaceAll('\\', '/'), out = `${take}/end`
fs.rmSync(out, { recursive: true, force: true })
fs.cpSync(`${take}/emaki/notes`, `${out}/notes`, { recursive: true })
fs.writeFileSync(`${out}/settings.json`, JSON.stringify({ ...JSON.parse(fs.readFileSync(`${take}/emaki/settings.json`, 'utf8')), theme: 'night' }))
execFileSync(process.argv[2] ?? 'dist/Emaki.exe', ['--film', 'film/trailer/script-end.txt', out, `${out}/notes/The bridge.md`], { stdio: 'inherit', timeout: 120000, env: { ...process.env, EMAKI_HOME: `${out}/home`, EMAKI_NOTES: `${out}/notes`, EMAKI_CALLS: `${out}/calls` } })
console.log(execFileSync('ffprobe', ['-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', `${out}/film.mkv`]).toString().trim(), 's')
