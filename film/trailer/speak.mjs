// Lays the chosen takes of a recording at their times: node film/trailer/speak.mjs film/take-trailer/don.mp3
// Needs voice-cues.txt from cut.mjs. Writes film/take-trailer/voice.wav, for cut.mjs --voice.
import fs from 'fs'
import { execFileSync } from 'child_process'
const take = 'film/take-trailer', RATE = 48000, source = process.argv[2]
// Where the good takes are in the recording, in seconds, and how loud they should be. The order is that of the cues.
const TAKES = [[0.07, 3.95, -25], [13.29, 14.96, -25], [19.09, 19.83, -26.5], [21.76, 22.79, -26], [24.41, 25.04, -26]]
const cues = fs.readFileSync(`${take}/voice-cues.txt`, 'utf8').trim().split('\n').map(l => { const m = l.match(/([\d.]+) -\s+([\d.]+)/); return [+m[1], +m[2]] })
const dry = new Float32Array(72 * RATE)
const read = f => { const b = execFileSync('ffmpeg', ['-v', 'error', '-i', f, '-af', 'highpass=f=110,equalizer=f=3200:t=q:w=0.8:g=-5,equalizer=f=220:t=q:w=1:g=-1.5,acompressor=threshold=-26dB:ratio=2.5:attack=8:release=120,lowpass=f=6200:p=1', '-f', 'f32le', '-ac', '1', '-ar', String(RATE), '-'], { maxBuffer: 1 << 28 }); return new Float32Array(b.buffer.slice(b.byteOffset, b.byteOffset + b.length)) }
const lay = (all, [a, z, db], at) => {
  const from = Math.max(0, a - 0.05), to = z + 0.12, pcm = all.subarray(Math.round(from * RATE), Math.round(to * RATE))
  // As loud as asked for while he speaks; pauses do not count.
  let sum = 0, n = 0, top = 0; for (const v of pcm) top = Math.max(top, Math.abs(v)); for (const v of pcm) if (Math.abs(v) > top * 0.05) { sum += v * v; n++ }
  const g = Math.min(10 ** (db / 20) / Math.sqrt(sum / n), 0.7 / top), o = Math.round((at - 0.05) * RATE)
  for (let i = 0; i < pcm.length; i++) dry[o + i] += pcm[i] * g * Math.min(1, i / RATE / 0.03) * Math.min(1, (pcm.length - i) / RATE / 0.1)
  console.log(at.toFixed(1), `${a} - ${z}`, `${(20 * Math.log10(g)).toFixed(1)} dB`)
}
const all = read(source)
TAKES.forEach((t, i) => lay(all, t, cues[i][0]))

// He mutters at his desk, and is no narrator: softer at the top, and with more of the room than of him.
const NEAR = 0.8, ROOM = 1.7
// The room he sits in: a few early walls and a short, dull tail, different in each ear. The recording itself has none.
const wet = [0, 1].map(ear => {
  const w = new Float32Array(dry.length)
  for (const [ms, g] of ear ? [[7.9, 0.17], [13.7, 0.12], [21.1, 0.09], [31.3, 0.05]] : [[6.7, 0.17], [15.1, 0.12], [19.3, 0.09], [34.1, 0.05]]) { const k = Math.round(ms * RATE / 1000); for (let i = k; i < w.length; i++) w[i] += dry[i - k] * g }
  const tail = new Float32Array(dry.length)
  for (const ms of ear ? [29.9, 37.3, 41.9, 44.3] : [30.7, 36.1, 40.9, 45.7]) { const k = Math.round(ms * RATE / 1000), g = 10 ** (-3 * ms / 1000 / 0.28), line = new Float32Array(dry.length); for (let i = k; i < line.length; i++) { line[i] = dry[i - k] + line[i - k] * g; tail[i] += line[i] * 0.035 } }
  let l = 0; for (let i = 0; i < w.length; i++) { l += (w[i] + tail[i] - l) * 0.38; w[i] = l }
  return w
})
const out = new Float32Array(dry.length * 2); for (let i = 0; i < dry.length; i++) { out[i * 2] = dry[i] * NEAR + wet[0][i] * ROOM; out[i * 2 + 1] = dry[i] * NEAR + wet[1][i] * ROOM }
execFileSync('ffmpeg', ['-v', 'error', '-y', '-f', 'f32le', '-ar', String(RATE), '-ac', '2', '-i', '-', '-c:a', 'pcm_s16le', `${take}/voice.wav`], { input: Buffer.from(out.buffer) })
