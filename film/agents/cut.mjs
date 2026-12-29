// Shortens the waits for the agent, lays the keys' sounds under the film and writes the film: node film/agents/cut.mjs [film/agents.mp4]
import fs from 'fs'
import os from 'os'
import { execFileSync } from 'child_process'
const dir = `${os.tmpdir()}/emaki-film/out`.replaceAll('\\', '/')
const secs = +execFileSync('ffprobe', ['-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', `${dir}/film.mkv`])
// Between question and answer, the time around a change on the board runs as it was; the rest runs in 1.4 seconds.
const marks = fs.readFileSync(`${dir}/marks.txt`, 'utf8').split('\n').map(l => [+l.split(' ')[0] / 1000, l])
// With --launch the film opens on its last board, and the answers in the corner are left out.
const launch = process.argv.includes('--launch'), tail = launch ? 2.4 : 3.2
const parts = []; let at = 0, acted = false
const keep = (a, b) => b > a && parts.push([a, b, 1]), rush = (a, b) => b > a && parts.push([a, b, Math.max(1, (b - a) / 1.4)])
for (const [t, l] of marks) {
  if (l.endsWith(' begin')) { keep(at, t + (launch ? 0.5 : 0.8)); at = t + (launch ? 0.5 : 0.8); acted = false }
  else if (l.includes('"act"') && t > at) { rush(at, t - 0.3); at = Math.max(at, t - 0.3); keep(at, t + tail); at = t + tail; acted = true }
  else if (l.endsWith(' end') && launch && acted) { while (parts.length && parts.at(-1)[1] > t) parts.at(-1)[1] = t; at = t + 0.85 }
  else if (l.endsWith(' end')) { rush(at, t - 0.2); at = Math.max(at, t - 0.2) }
}
keep(at, secs)
if (launch) parts.unshift([secs - 5.0, secs - 3.3, 1])
const now = s => { let t = 0; for (const [i, [a, b, k]] of parts.entries()) { if (launch && i === 0) { t += b - a; continue } if (s < b) return t + Math.max(0, s - a) / k; t += (b - a) / k } return t }
const length = now(secs + 1)
console.log(parts.map(p => p.map(v => v.toFixed(1)).join(' ')).join(' | '), '->', length.toFixed(1), 's')
const wav = f => { const b = fs.readFileSync(f); let i = 12; while (b.toString('latin1', i, i + 4) !== 'data') i += 8 + b.readUInt32LE(i + 4); return Float32Array.from({ length: b.readUInt32LE(i + 4) >> 1 }, (_, k) => b.readInt16LE(i + 8 + k * 2) / 32768) }
const out = new Float32Array(Math.ceil(length * 48000) * 2), kept = {}
let seed = 9; const rnd = () => (seed = (seed * 1103515245 + 12345) % 2147483648) / 1073741824 - 1
for (const line of fs.readFileSync(`${dir}/taps.txt`, 'utf8').split('\n')) {
  const [ms, name] = line.split(' '); if (!name || name.startsWith('/')) continue
  const pcm = kept[name] ??= wav(`sounds/${name}.wav`), g = 0.8 * (1 + 0.14 * rnd()), o = Math.round(now(+ms / 1000) * 48000)
  for (let i = 0; i < pcm.length; i++) if ((o + i) * 2 + 1 < out.length) { out[(o + i) * 2] += pcm[i] * g; out[(o + i) * 2 + 1] += pcm[i] * g }
}
fs.writeFileSync(`${dir}/keys.f32`, Buffer.from(out.buffer))
const f = parts.map(([a, b, k], i) => `[0:v]trim=${a}:${b},setpts=(PTS-STARTPTS)/${k}[p${i}];`).join('') + parts.map((_, i) => `[p${i}]`).join('') + `concat=n=${parts.length}:v=1,fps=60,scale=1920:1080:flags=lanczos,fade=t=in:d=0.5,fade=t=out:st=${length - 0.7}:d=0.7[v]`
execFileSync('ffmpeg', ['-v', 'error', '-y', '-i', `${dir}/film.mkv`, '-f', 'f32le', '-ar', '48000', '-ac', '2', '-i', `${dir}/keys.f32`, '-filter_complex', f, '-map', '[v]', '-map', '1:a', '-c:v', 'libx264', '-preset', 'slow', '-crf', '19', '-pix_fmt', 'yuv420p', '-color_primaries', 'bt709', '-color_trc', 'bt709', '-colorspace', 'bt709', '-c:a', 'aac', '-b:a', '160k', '-movflags', '+faststart', '-shortest', process.argv.slice(2).find(a => !a.startsWith('--')) ?? 'film/agents.mp4'], { stdio: 'inherit' })
