// Joins the two halves of the trailer and makes its sound: node film/trailer/cut.mjs [--voice my-voice.wav] [--out film.mp4]
// In this order: art.mjs draws the game, other.mjs films the other app, shoot.mjs and shoot-end.mjs film Emaki, cut.mjs gives the times, speak.mjs lays the voice.
// Writes film/take-trailer/trailer.mp4, and trailer-guide.mp4 with the words to be spoken on screen at their times.
import fs from 'fs'
import { execFileSync } from 'child_process'
const take = 'film/take-trailer', RATE = 48000
const { stop, from, sounds } = JSON.parse(fs.readFileSync(`${take}/other.json`, 'utf8'))
const secs = f => +execFileSync('ffprobe', ['-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', f])
// The agent's wait runs in a moment; what it does to the board runs as it was. Its answer in the corner is left out.
const marks = fs.readFileSync(`${take}/emaki/marks.txt`, 'utf8').split('\n').map(l => [+l.split(' ')[0] / 1000, l])
const begin = marks.find(m => m[1].endsWith(' begin'))?.[0], done = marks.find(m => m[1].endsWith(' end'))?.[0], acts = marks.filter(m => m[1].includes('"act"')).map(m => m[0])
if (!begin || !done || !acts.length) throw new Error('the agent put nothing on the board; film it again')
const parts = []; let cutAt = 0
const keep = (a, b) => b > a && parts.push([a, b, 1]), rush = (a, b, d) => b > a && parts.push([a, b, Math.max(1, (b - a) / d)])
keep(0, begin + 0.5); cutAt = begin + 0.5
for (const a of acts) { if (a - 0.2 > cutAt) { rush(cutAt, a - 0.2, 1.5); cutAt = a - 0.2 } const to = Math.min(a + 3.4, done - 0.05); keep(cutAt, to); cutAt = Math.max(cutAt, to) }
rush(cutAt, done - 0.05, 0.5)
const now = s => { let n = 0; for (const [a, b, k] of parts) { if (s < b) return n + Math.max(0, s - a) / k; n += (b - a) / k } return n }
const REST = 0.5 // the title stays a little longer
// Then the same board from shoot-end.mjs, where he marks his own idea: from a moment before he takes the highlighter.
const [, take4, takeV] = fs.readFileSync(`${take}/end/taps.txt`, 'utf8').split('\n').filter(l => l.includes('press')).map(l => +l.split(' ')[0] / 1000)
const joined = stop + now(Infinity), END = take4 - 1.3, endAt = s => joined + s - END
const lit = endAt(take4 + 0.93), title = endAt(takeV + 2.11)
const length = endAt(secs(`${take}/end/film.mkv`)) + REST

// When things happen in Emaki: the script, set right by the times at which keys were really pressed.
const taps = fs.readFileSync(`${take}/emaki/taps.txt`, 'utf8').split('\n').map(l => l.split(' ')).filter(p => p[1] && !p[1].startsWith('/')).map(([ms, f]) => [+ms / 1000, f])
const presses = taps.filter(p => p[1].includes('press'))
const ev = {}; let t = 0, pace = 66
// The key nearest to when the script says; and the end of a line, which has a pause after it.
const near = s => presses.reduce((b, p, i) => Math.abs(p[0] - s) < Math.abs(presses[b][0] - s) ? i : b, 0)
const mark = (k, v) => (ev[k] ??= []).push(v)
for (const l of fs.readFileSync('film/trailer/script.txt', 'utf8').split(/\r?\n/)) {
  const [w, ...r] = l.split(' '), rest = r.join(' ')
  if (w === 'wait') t += +rest / 1000
  else if (w === 'pace') pace = +rest
  else if (w === 'type') { let i = near(t); mark('type', presses[i][0]); while (presses[i + 1] && presses[i + 1][0] - presses[i][0] < 0.4) i++; const last = presses[i][0]; t = last + (pace * 1.2 + (/[.,]$/.test(rest) ? 130 * pace / 66 : 0)) / 1000 }
  else if (w === 'keys') { if (!rest.startsWith('<drop')) { const k = presses[near(t)][0]; if (Math.abs(k - t) < 0.3) t = k } mark(rest.startsWith('<drop') ? 'drop' : rest, t); t += 0.11 }
  else if (w === 'down') { t += 0.012; mark('down', t); t += 0.06 }
  else if (w === 'up') { t += 0.03; mark('up', t); t += 0.06 }
  else if (w === 'move' || w === 'path') { mark(w, [t, +r[0] / 1000]); t += +r[0] / 1000 }
  else if (w === 'await') t = done
}
const e = s => stop + now(s), flips = ev['<c- >'].map(e), stroke = ev.path[0], drags = ev.down.map(e)

// --- sound
const out = new Float32Array(Math.ceil(length * RATE) * 2)
// In whole 32 bit steps: larger products lose their last digits, the noise repeats in a short loop, and that buzzes.
let seed = 9; const rnd = () => { seed = (seed + 0x6D2B79F5) | 0; let x = Math.imul(seed ^ (seed >>> 15), 1 | seed); x = (x + Math.imul(x ^ (x >>> 7), 61 | x)) ^ x; return ((x ^ (x >>> 14)) >>> 0) / 2147483648 - 1 }
const put = (at, n, f, pan = 0) => { const o = Math.round(at * RATE); for (let i = 0; i < n * RATE; i++) { const k = (o + i) * 2; if (k < 0 || k + 1 >= out.length) continue; const v = f(i / RATE); out[k] += v * (1 - Math.max(0, pan)); out[k + 1] += v * (1 + Math.min(0, pan)) } }
const sin = (f, s) => Math.sin(2 * Math.PI * f * s)
const band = (freq, q) => { let lo = 0, b = 0; const k = 2 * Math.sin(Math.PI * freq / RATE); return x => { lo += k * b; const h = x - lo - b / q; b += k * h; return b } }
// The other app: a flat laptop, a hard mouse, a hum that comes closer.
const flat = (at, g) => { const f = band(2600 + 500 * rnd(), 1.4); put(at, 0.05, s => f(rnd()) * Math.exp(-s * 170) * 0.20 * g + sin(310, s) * Math.exp(-s * 120) * 0.04 * g) }
const click = (at, g) => { for (const [d, k] of [[0, 1], [0.075, 0.5]]) { const f = band(3300, 3); put(at + d, 0.04, s => f(rnd()) * Math.exp(-s * 230) * 0.20 * g * k + sin(900, s) * Math.exp(-s * 260) * 0.12 * g * k) } }
const thud = (at, g) => put(at, 0.32, s => Math.sin(2 * Math.PI * (48 * s + 4.2 * (1 - Math.exp(-s * 28)) / 2.2)) * Math.exp(-s * 13) * 0.50 * g)
const pen = (at, d, g) => { const f = band(3900, 0.9); put(at, d, s => f(rnd()) * 0.045 * g * Math.sin(Math.PI * Math.min(1, s / d)) ** 0.5 * (0.7 + 0.3 * sin(5.5, s))) }
for (const [at, kind, g] of sounds) { if (at >= stop) continue; if (kind === 'key') flat(at, g * 2); else if (kind === 'space') flat(at, g * 2.3); else if (kind === 'click') click(at, g * 1.8); else if (kind === 'thud') thud(at, g); else if (kind === 'pen') pen(at, 0.75, 1) }
{ let room = 0, l1 = 0, l2 = 0, l3 = 0; const up = 6.9
  // Air that opens slowly, and no held tones: two of them close together buzz.
  put(0, stop, s => {
    const u = Math.max(0, (s - up) / (stop - up)), x = rnd(), k = 1 - Math.exp(-2 * Math.PI * (140 + 760 * u * u) / RATE)
    room += (x - room) * 0.02; l1 += (x - l1) * k; l2 += (l1 - l2) * k; l3 += (l2 - l3) * k
    return (room * 0.035 * Math.min(1, s * 2) + l3 * 0.85 * u ** 1.6 + sin(46, s) * 0.10 * u * u) * Math.min(1, (stop - s) * 250)
  })
  // A muffled heart that hurries, until the cuts take over its beat.
  const beat = (at, g) => put(at, 0.3, s => Math.sin(2 * Math.PI * (52 * s + 0.9 * (1 - Math.exp(-s * 30)))) * Math.min(1, s * 200) * Math.exp(-s * 15) * g)
  for (let at = up + 0.3; at < from - 0.15;) { const u = (at - up) / (from - up); beat(at, 0.16 + 0.24 * u); beat(at + 0.2 - 0.05 * u, 0.10 + 0.15 * u); at += 1.15 - 0.55 * u }
}
for (let i = Math.round(stop * RATE) * 2; i < out.length; i++) out[i] = 0
// Emaki: its own keyboard, as it was recorded.
const wav = f => { const b = fs.readFileSync(f); let i = 12; while (b.toString('latin1', i, i + 4) !== 'data') i += 8 + b.readUInt32LE(i + 4); return Float32Array.from({ length: b.readUInt32LE(i + 4) >> 1 }, (_, k) => b.readInt16LE(i + 8 + k * 2) / 32768) }
const kept = {}
for (const [at, name] of taps) { if (at > done) continue // those only tidy up the view
  const pcm = kept[name] ??= wav(`sounds/${name}.wav`), g = 0.8 * (1 + 0.14 * rnd()); put(e(at), pcm.length / RATE, s => (pcm[Math.round(s * RATE)] ?? 0) * g * 1.7, 0.12 * rnd()) }
pen(e(stroke[0]), stroke[1], 0.8)
pen(lit, 1.05, 0.6)
// Soft notes: one for the night, then the board opens; each picture adds one. They have a room of their own around them.
const music = new Float32Array(out.length)
const note = (at, f, d, g, pan = 0, slow = 0.5) => { const o = Math.round(at * RATE); for (let i = 0; i < d * RATE; i++) { const k = (o + i) * 2; if (k + 1 >= music.length) break; const s = i / RATE, a = g * Math.min(1, s / slow) ** 2 * Math.min(1, (d - s) / (d * 0.55)) * (1 + 0.08 * sin(0.23, s)); const v = (sin(f, s) + 0.45 * sin(f * 1.003, s) + 0.28 * sin(f * 2, s) * Math.exp(-s * 0.5) + 0.08 * sin(f * 3, s) * Math.exp(-s)) * a; music[k] += v * (1 - Math.max(0, pan)); music[k + 1] += v * (1 + Math.min(0, pan)) } }
const [D2, A2, D3, Fs3, A3, B3, E4, Fs4, A4] = [73.42, 110, 146.83, 185, 220, 246.94, 329.63, 369.99, 440]
const night = e(ev['<cr>'][0]), last = e(acts[0])
note(night, D3, 5, 0.09, 0, 0.12)
note(flips[0], D2, title - flips[0] - 1, 0.10, 0, 1.2); note(flips[0], A2, last - flips[0], 0.07, -0.3, 1.2); note(flips[0] + 0.1, Fs3, 7, 0.05, 0.3, 0.8)
note(e(ev.drop[0]), A3, 5, 0.055, -0.2, 0.06)
note(drags[1], E4, 5.5, 0.032, 0.3, 1.2); note(drags[1], Fs3, 9, 0.04, -0.3, 1.2)
note(e(ev.drop[1]), B3, 6, 0.055, 0.2, 0.06); note(drags[2], Fs4, 5, 0.026, 0.3, 0.3)
note(flips[2], B3, 6, 0.045, -0.2, 0.08); note(flips[2] + 0.1, D3, 7, 0.05, 0.2, 0.5)
const tail = length - last; note(last, D3, tail, 0.075, 0, 0.1); note(last + 0.05, A3, tail - 0.5, 0.05, -0.3, 0.12); note(last + 0.1, Fs4, tail - 1.5, 0.032, 0.3, 0.15); note(last + 0.55, A4, 6, 0.018, 0, 0.3)
for (const [d, g] of [[0.0893, 0.32], [0.1371, 0.28], [0.2117, 0.25], [0.3331, 0.2]]) { const k = Math.round(d * RATE) * 2 + 1; for (let i = k; i < music.length; i++) music[i] += music[i - k] * g * 0.8 }
// While he marks it the music begins to go away, and it is gone just before the picture is.
const way = s => { const u = Math.max(0, Math.min(1, (s - lit) / (length - 0.4 - lit))); return Math.cos(u * Math.PI / 2) ** 1.6 }
for (let i = 0; i < out.length; i++) out[i] = Math.tanh((out[i] + music[i] * 0.3 * way((i >> 1) / RATE)) * 1.05)
fs.writeFileSync(`${take}/sound.f32`, Buffer.from(out.buffer))

// --- the words, for whoever speaks them
const words = [[0.7, 3.5, 'Okay, level three. The guard sees the whole bridge\u2026'], [5.1, 6.9, '\u2026he\u2019s right here, so you\u2026'], [7.9, 9.0, '\u2026so you\u2026'],
  [e(stroke[0]) + 0.1, e(stroke[0]) + 1.7, 'Guard\u2019s right here.'], [drags[2] - 0.1, flips[1] - 0.15, 'So you\u2026']]
fs.writeFileSync(`${take}/voice-cues.txt`, words.map(([a, b, s]) => `${a.toFixed(1).padStart(5)} - ${b.toFixed(1).padStart(4)}  ${s}`).join('\n') + '\n')

// --- the picture
const put_words = (file, size, y, a, b, color, extra = '', font = 'IBMPlexSerif-Italic') => `drawtext=fontfile=fonts/${font}.ttf:textfile=${file}:expansion=none:fontsize=${size}:fontcolor=${color}:x=(w-tw)/2:y=${y}:alpha='clip((t-${a.toFixed(2)})/0.4,0,1)*clip((${b.toFixed(2)}-t)/0.3,0,1)'${extra}`
fs.writeFileSync(`${take}/link.txt`, 'github.com/gbart0198/emaki')
fs.writeFileSync(`${take}/wait.txt`, 'wait shortened')
const v = process.argv.indexOf('--voice'), voice = v > 0 ? ['-i', process.argv[v + 1]] : []
const cutting = parts.map(([a, b, k], i) => `[1:v]trim=${a}:${b},setpts=(PTS-STARTPTS)/${k}[p${i}];`).join('') + `[${v > 0 ? 4 : 3}:v]trim=start=${END},setpts=PTS-STARTPTS[pe];` + parts.map((_, i) => `[p${i}]`).join('') + `[pe]concat=n=${parts.length + 1}:v=1,tpad=stop_mode=clone:stop_duration=${REST}[em];`
const base = `${cutting}[0:v]fps=60,setsar=1[a];[em]fps=60,scale=1920:1080:flags=lanczos,setsar=1[b];[a][b]concat=n=2:v=1,${put_words(`${take}/link.txt`, 30, 576, title + 0.5, length + 1, '0x9dbbae')},${put_words(`${take}/wait.txt`, 24, 32, e(begin) + 0.3, last, '0x9dbbae').replace('x=(w-tw)/2', 'x=1610-tw')},fade=t=in:d=0.25,fade=t=out:st=${length - 0.8}:d=0.8`
const guide = words.map(([a, b, s], i) => { fs.writeFileSync(`${take}/word-${i}.txt`, s); return ',' + put_words(`${take}/word-${i}.txt`, 38, 'h-190', a, b, 'white', ':box=1:boxcolor=0x15171b@0.85:boxborderw=16') }).join('')
const write = (extra, to) => execFileSync('ffmpeg', ['-v', 'error', '-y', '-i', `${take}/other.mkv`, '-i', `${take}/emaki/film.mkv`, '-f', 'f32le', '-ar', '48000', '-ac', '2', '-i', `${take}/sound.f32`, ...voice, '-i', `${take}/end/film.mkv`, '-filter_complex', `${base}${extra}[v]${v > 0 ? ';[2:a][3:a]amix=inputs=2:duration=first:normalize=0,alimiter=limit=0.95[s]' : ''}`, '-map', '[v]', '-map', v > 0 ? '[s]' : '2:a', '-c:v', 'libx264', '-preset', 'slow', '-crf', '18', '-pix_fmt', 'yuv420p', '-color_primaries', 'bt709', '-color_trc', 'bt709', '-colorspace', 'bt709', '-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart', '-shortest', to], { stdio: 'inherit' })
const named = process.argv.indexOf('--out')
write('', named > 0 ? process.argv[named + 1] : `${take}/trailer.mp4`)
if (v < 0) write(guide, `${take}/trailer-guide.mp4`)
console.log(length.toFixed(1), 's\n' + fs.readFileSync(`${take}/voice-cues.txt`, 'utf8'))
