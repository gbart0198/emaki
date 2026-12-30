// Films other.html picture by picture with Edge: node film/trailer/other.mjs [--stills 1,5.5,…]
import fs from 'fs'
import path from 'path'
import { spawn } from 'child_process'
import { once } from 'events'
import { pathToFileURL } from 'url'
const take = path.resolve('film/take-trailer'), profile = path.join(take, 'edge')
fs.mkdirSync(take, { recursive: true })
fs.rmSync(profile, { recursive: true, force: true })
const edge = spawn('C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe', ['--headless=new', '--remote-debugging-port=0', `--user-data-dir=${profile}`, '--no-first-run', '--allow-file-access-from-files', '--hide-scrollbars', 'about:blank'], { stdio: 'ignore' })
const portFile = path.join(profile, 'DevToolsActivePort')
for (let i = 0; !fs.existsSync(portFile) && i < 100; i++) await new Promise(r => setTimeout(r, 100))
await new Promise(r => setTimeout(r, 300))
const port = fs.readFileSync(portFile, 'utf8').split('\n')[0]
const page = (await (await fetch(`http://127.0.0.1:${port}/json`)).json()).find(p => p.type === 'page')
const ws = new WebSocket(page.webSocketDebuggerUrl); await once(ws, 'open')
let id = 0; const waiting = new Map()
ws.onmessage = m => { const d = JSON.parse(m.data); if (d.id) { const [ok, no] = waiting.get(d.id); waiting.delete(d.id); d.error ? no(new Error(d.error.message)) : ok(d.result) } }
const send = (method, params = {}) => new Promise((ok, no) => { waiting.set(++id, [ok, no]); ws.send(JSON.stringify({ id, method, params })) })
const run = async expression => { const r = await send('Runtime.evaluate', { expression, returnByValue: true, awaitPromise: true }); if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description ?? r.exceptionDetails.text); return r.result.value }
try {
  await send('Emulation.setDeviceMetricsOverride', { width: 1280, height: 720, deviceScaleFactor: 1.5, mobile: false })
  await send('Page.navigate', { url: pathToFileURL(path.resolve('film/trailer/other.html')).href + '#film' })
  await new Promise(r => setTimeout(r, 1200))
  await run(`document.querySelector('#pic').decode().then(() => document.fonts.ready).then(() => 1)`)
  const cues = await run('cues()')
  fs.writeFileSync(path.join(take, 'other.json'), JSON.stringify(cues))
  const shot = async t => { await run(`at(${t})`); return Buffer.from((await send('Page.captureScreenshot', { format: 'jpeg', quality: 95 })).data, 'base64') }
  const stills = process.argv[process.argv.indexOf('--stills') + 1]
  if (process.argv.includes('--stills')) { for (const [i, t] of stills.split(',').entries()) fs.writeFileSync(path.join(take, `still-${String(i).padStart(2, '0')}.jpg`), await shot(+t)) }
  else {
    const ff = spawn('ffmpeg', ['-v', 'error', '-y', '-f', 'image2pipe', '-c:v', 'mjpeg', '-r', '60', '-i', '-', '-c:v', 'libx264', '-preset', 'fast', '-crf', '12', '-vf', 'scale=out_color_matrix=bt709:out_range=tv', '-pix_fmt', 'yuv420p', '-colorspace', 'bt709', '-color_primaries', 'bt709', '-color_trc', 'bt709', path.join(take, 'other.mkv')], { stdio: ['pipe', 'inherit', 'inherit'] })
    const n = Math.round(cues.stop * 60)
    for (let i = 0; i < n; i++) if (!ff.stdin.write(await shot(i / 60))) await once(ff.stdin, 'drain')
    ff.stdin.end(); const [code] = await once(ff, 'close'); console.log(n, 'pictures, ffmpeg', code)
  }
} finally { const gone = once(edge, 'exit'); send('Browser.close').catch(() => {}); await gone; ws.close(); process.exit() }
