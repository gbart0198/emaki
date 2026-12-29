// Lays the sounds of the keys under the film, at the times they were pressed, and writes the teaser.
import fs from 'fs'
import { execFileSync } from 'child_process'
const wav = f => { const b = fs.readFileSync(f); let at = 12; while (b.toString('latin1', at, at + 4) !== 'data') at += 8 + b.readUInt32LE(at + 4); const n = b.readUInt32LE(at + 4) >> 1; return Float32Array.from({ length: n }, (_, i) => b.readInt16LE(at + 8 + i * 2) / 32768) }
const secs = +execFileSync('ffprobe', ['-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', 'film/out/film.mkv'])
const out = new Float32Array(Math.ceil(secs * 48000) * 2), kept = {}
let seed = 9; const rnd = () => (seed = (seed * 1103515245 + 12345) % 2147483648) / 1073741824 - 1
for (const line of fs.readFileSync('film/out/taps.txt', 'utf8').split('\n')) {
  const [ms, name] = line.split(' '); if (!name || name.startsWith('/')) continue
  const pcm = kept[name] ??= wav(`sounds/${name}.wav`), g = 0.8 * (1 + 0.14 * rnd()), pan = 0.12 * rnd(), rate = 1 + 0.025 * rnd(), from = Math.round(+ms * 48)
  for (let i = 0; i * rate < pcm.length - 1; i++) { const p = i * rate, k = p | 0, s = (pcm[k] * (1 - p + k) + pcm[k + 1] * (p - k)) * g, o = (from + i) * 2; if (o + 1 < out.length) { out[o] += s * (pan > 0 ? 1 - pan : 1); out[o + 1] += s * (pan < 0 ? 1 + pan : 1) } }
}
fs.writeFileSync('film/out/keys.f32', Buffer.from(out.buffer))
execFileSync('ffmpeg', ['-v', 'error', '-y', '-i', 'film/out/film.mkv', '-f', 'f32le', '-ar', '48000', '-ac', '2', '-i', 'film/out/keys.f32', '-vf', `scale=1920:1080:flags=lanczos,fade=t=in:d=0.5,fade=t=out:st=${secs - 0.7}:d=0.7`, '-c:v', 'libx264', '-preset', 'slow', '-crf', '19', '-pix_fmt', 'yuv420p', '-color_primaries', 'bt709', '-color_trc', 'bt709', '-colorspace', 'bt709', '-c:a', 'aac', '-b:a', '160k', '-movflags', '+faststart', '-shortest', 'film/teaser.mp4'], { stdio: 'inherit' })
