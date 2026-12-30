// Films the Emaki half of the trailer: node film/trailer/shoot.mjs (from the root; needs dist/Emaki.exe). Everything goes to film/take-trailer/.
import fs from 'fs'
import path from 'path'
import { execFileSync } from 'child_process'
const take = path.resolve('film/take-trailer').replaceAll('\\', '/'), out = `${take}/emaki`
fs.rmSync(out, { recursive: true, force: true })
fs.mkdirSync(`${out}/notes`, { recursive: true })
const note = `${out}/notes/The bridge.md`
fs.writeFileSync(note, '')
// Its own settings and folders, so that nobody's notes come into the picture.
fs.writeFileSync(`${out}/settings.json`, JSON.stringify({ theme: 'paper', zoom: 13, sound: 'Holy Panda', volume: 3, focus: false, split: false, updates: false, snap: false, agent: process.env.AGENT ?? 'OpenCode', models: [process.env.MODEL ?? 'openai/gpt-6.2-astra'], projects: [] }))
execFileSync('dist/Emaki.exe', ['--film', 'film/trailer/script.txt', out, note], { stdio: 'inherit', timeout: 560000, env: { ...process.env, EMAKI_HOME: `${out}/home`, EMAKI_NOTES: `${out}/notes`, EMAKI_CALLS: `${out}/calls` } })
console.log(fs.readFileSync(`${out}/marks.txt`, 'utf8').slice(0, 3000))
console.log(execFileSync('ffprobe', ['-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', `${out}/film.mkv`]).toString().trim(), 's')
