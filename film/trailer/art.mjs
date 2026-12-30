// Draws the two pictures of the game in the trailer, 160 by 104 points, eight times as large: node film/trailer/art.mjs
import { execFileSync } from 'child_process'
const W = 160, H = 104, K = 8
const rgb = h => [parseInt(h.slice(0, 2), 16), parseInt(h.slice(2, 4), 16), parseInt(h.slice(4, 6), 16)]
let px, seed
const rnd = () => (seed = (seed * 1103515245 + 12345) % 2147483648) / 2147483648
const dot = (x, y, c, a = 1) => { x |= 0; y |= 0; if (x < 0 || y < 0 || x >= W || y >= H) return; const i = (y * W + x) * 3, q = rgb(c); for (let k = 0; k < 3; k++) px[i + k] = px[i + k] * (1 - a) + q[k] * a }
const box = (x, y, w, h, c, a) => { for (let j = y; j < y + h; j++) for (let i = x; i < x + w; i++) dot(i, j, c, a) }
const sprite = (x, y, rows, pal, flip) => rows.forEach((r, j) => [...r].forEach((ch, i) => { if (pal[ch]) dot(x + (flip ? r.length - 1 - i : i), y + j, pal[ch]) }))
const FONT = { S: '011100010001110', T: '111010010010010', A: '010101111101101', R: '110101110101101', G: '011100101101011', O: '010101101101010', L: '100100100100111', U: '101101101101111', D: '110101101101110' }
const words = (x, y, s, c) => [...s].forEach((ch, n) => [...FONT[ch]].forEach((b, i) => { if (b === '1') dot(x + n * 4 + i % 3, y + (i / 3 | 0), c) }))
const sign = (x, y, s, bg) => { box(x, y, s.length * 4 + 3, 9, '1b1f2a'); box(x + 1, y + 1, s.length * 4 + 1, 7, bg); words(x + 2, y + 2, s, 'ffffff') }
const save = name => execFileSync('ffmpeg', ['-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', `${W}x${H}`, '-i', '-', '-vf', `scale=${W * K}:${H * K}:flags=neighbor`, '-frames:v', '1', `film/trailer/${name}.png`], { input: Buffer.from(px.map(Math.round)) })
const start = s => { px = new Float64Array(W * H * 3); seed = s }

const GUARD = ['....kkkk....', '...kssssk...', '..ksssssSk..', '..kssssssk..', '..kfeffefk..', '..kffffffk..', '...kffffk...', '..krrrrrrk..', '.krrrrrrrrk.', '.kfrryyrrfk.', '.kkrrrrrrkk.', '..krrrrrrk..', '...kddddk...', '...kdkkdk...', '...kk..kk...']
const GP = { k: '1b1f2a', s: 'b9c4d1', S: 'e8eef4', f: 'f2c29b', e: '1b1f2a', r: 'd23b3b', y: 'f4c542', d: '5b3230' }
const HERO = ['....kkkk....', '...kggggk...', '..kggggggk..', '..kgggGggk..', '..kgeffegk..', '..kgffffgk..', '...kffffk...', '..kggggggk..', '.kggGgggggk.', '.kfggbbggfk.', '.kkggggggkk.', '..kggggggk..', '...kbbbbk...', '...kbkkbk...', '...kk..kk...']
const HP = { k: '1b1f2a', g: '2f7de0', G: '6fb0ff', f: 'f2c29b', e: '1b1f2a', b: '2a3a5e' }

// --- the level from above
start(7)
box(0, 0, W, H, '6fae55')
for (let i = 0; i < 260; i++) dot(rnd() * W, rnd() * H, rnd() < 0.5 ? '7fc062' : '5f9c49')
box(0, 38, 52, 14, 'd9bd85'); for (let i = 0; i < 40; i++) dot(rnd() * 52, 38 + rnd() * 14, 'c4a56d')
box(108, 38, 20, 14, 'd9bd85')
box(46, 0, 64, H, '4b8a48'); box(48, 0, 60, H, '3b86c8')
for (let i = 0; i < 70; i++) { const x = 50 + rnd() * 52, y = rnd() * H; box(x | 0, y | 0, 4, 1, rnd() < 0.5 ? '5aa3de' : '2f74b4') }
box(46, 53, 64, 3, '1f4f80'); box(45, 34, 66, 19, '5e3c22'); box(45, 37, 66, 13, 'a9713f')
for (let x = 45; x < 111; x += 5) box(x, 37, 1, 13, '8a5930')
for (let x = 46; x < 111; x += 10) { box(x, 33, 3, 4, 'c98d54'); box(x, 50, 3, 4, 'c98d54') }
// What the guard sees.
for (let x = 42; x < 87; x++) { const h = 2 + (87 - x) * 0.27; for (let y = Math.ceil(43.5 - h); y <= 43.5 + h; y++) dot(x, y, 'ffe14d', 0.5) }
const tree = (x, y) => { box(x + 4, y + 9, 3, 5, '5e3c22'); for (let j = 0; j < 11; j++) for (let i = 0; i < 11; i++) if ((i - 5) ** 2 + (j - 5) ** 2 < 29) dot(x + i, y + j, (i - 4) ** 2 + (j - 3) ** 2 < 8 ? '5fa95a' : '2f6e3e') }
tree(5, 6); tree(24, 12); tree(8, 74); tree(29, 82); tree(28, 62); tree(111, 4); tree(112, 84)
// The castle.
box(128, 0, 32, H, '8b93a3'); for (let y = 0; y < H; y += 5) for (let x = 128 + (y % 10 ? 4 : 0); x < W; x += 8) { box(x, y, 1, 5, '757d8e'); box(128, y, 32, 1, '757d8e') }
for (let y = 0; y < H; y += 8) box(125, y, 4, 5, 'a7afbd')
for (const y of [20, 56]) { box(122, y, 16, 14, '1b1f2a'); box(123, y + 1, 14, 12, 'a7afbd'); box(126, y + 4, 8, 6, 'c94040') }
box(126, 35, 16, 20, '1b1f2a'); box(128, 37, 12, 16, '6b4423'); for (let y = 39; y < 53; y += 4) box(128, y, 12, 1, '4a2e17')
sprite(14, 36, HERO, HP); sprite(86, 36, GUARD, GP); box(98, 34, 1, 17, '3b2a1c'); box(97, 32, 3, 3, 'e8eef4')
sign(8, 25, 'START', '2f7de0'); sign(139, 62, 'GOAL', 'c94040')
save('level-map')

// --- under the bridge, from the side
start(21)
for (let y = 0; y < H; y++) box(0, y, W, 1, y < 14 ? '8fc7ee' : y < 26 ? 'a9d6f3' : 'c6e5f7')
box(14, 8, 22, 4, 'ffffff'); box(19, 5, 11, 3, 'ffffff'); box(58, 14, 18, 3, 'ffffff')
box(132, 0, 28, 60, '8b93a3'); for (let y = 0; y < 60; y += 5) { box(132, y, 28, 1, '757d8e'); for (let x = 132 + (y % 10 ? 4 : 0); x < W; x += 8) box(x, y, 1, 5, '757d8e') }
box(140, 18, 14, 18, '1b1f2a'); box(142, 20, 10, 16, '6b4423')
// Water, darker with the depth.
for (let y = 50; y < H; y++) box(0, y, W, 1, y < 62 ? '3b86c8' : y < 76 ? '3277b6' : y < 90 ? '2868a3' : '1f588e')
for (let x = 0; x < W; x += 8) { box(x, 49, 5, 1, 'd8f0ff'); box(x + 4, 51, 3, 1, '6bb2e6') }
for (let x = 0; x < W; x++) { const h = 6 + 2 * Math.sin(x / 9) + 1.5 * Math.sin(x / 4); box(x, H - h | 0, 1, 12, 'c4a56d') }
for (const x of [9, 40, 74, 118, 147]) for (let y = 0; y < 13; y++) dot(x + Math.round(Math.sin(y / 2)), H - 7 - y, '3f8f5a')
// The bridge and its legs.
for (const x of [20, 74, 124]) { box(x, 42, 7, 56, '5e3c22'); box(x + 1, 42, 3, 56, '7a4f2c') }
box(0, 36, 134, 7, '5e3c22'); box(0, 36, 134, 3, 'a9713f'); for (let x = 3; x < 134; x += 6) box(x, 36, 1, 3, '8a5930')
sprite(92, 21, GUARD, GP); box(105, 17, 1, 19, '3b2a1c'); box(104, 14, 3, 4, 'e8eef4')
// Somebody swims below, to the right, and lets out some air.
const SWIM = ['...............kkkk.....', '..............kggggk....', '.kk....kkkkkkkgggfffk...', 'kbbkkkkggggggggggfefk...', '.kkbbbbgggGGggggggffk...', 'kbbkkkkggggggggkkkkkffk.', '.kk....kkkkkkgggggggffk.', '.............kkkkkkkkk..']
sprite(42, 69, SWIM, HP)
for (const [x, y, r] of [[67, 65, 2], [70, 59, 1], [66, 55, 1], [38, 71, 1], [33, 74, 1]]) { box(x, y, r + 1, r + 1, 'd8f0ff') }
for (const x of [96, 101, 106]) box(x, 73, 3, 1, 'd8f0ff'); for (const [x, y] of [[110, 71], [111, 72], [112, 73], [111, 74], [110, 75]]) dot(x, y, 'd8f0ff')
save('under-bridge')
