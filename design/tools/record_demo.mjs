// Records design/showcase/demo.html frame by frame, for a movie of the progress.
//
//   node design/tools/record_demo.mjs [--fps 30] [--from 0] [--to 177] [--out frames]
//   ffmpeg -framerate 30 -i frames/%06d.png -c:v libx264 -pix_fmt yuv420p nocturne-demo.mp4
//
// The page runs on its own clock in ?render mode, so every frame is exact, however
// long the capture takes. The chapter start times print first, for a title card or a
// chapter list. Needs Node 22 and a Chromium or headless shell: set CHROME to its
// path, or it looks in the Playwright cache.
import {spawn} from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import {fileURLToPath} from 'node:url';

const arg = (name, fallback) => { const i = process.argv.indexOf('--' + name); return i > 0 ? process.argv[i + 1] : fallback; };
const fps = +arg('fps', 30), from = +arg('from', 0), out = arg('out', 'frames');
const here = path.dirname(fileURLToPath(import.meta.url));
const url = 'file://' + path.resolve(here, '../showcase/demo.html') + '?render';

function findChrome() {
  if (process.env.CHROME) return process.env.CHROME;
  const base = path.join(os.homedir(), '.cache/ms-playwright');
  for (const d of fs.existsSync(base) ? fs.readdirSync(base) : []) {
    for (const sub of fs.readdirSync(path.join(base, d))) {
      const exe = path.join(base, d, sub, d.startsWith('chromium_headless_shell') ? 'chrome-headless-shell' : 'chrome');
      if (fs.existsSync(exe)) return exe;
    }
  }
  throw new Error('Set CHROME to a Chromium binary');
}

const chrome = spawn(findChrome(), ['--headless', '--no-sandbox', '--remote-debugging-port=9334', '--window-size=1440,900',
  '--hide-scrollbars', '--allow-file-access-from-files', 'about:blank'], {stdio: 'ignore'});
await new Promise(r => setTimeout(r, 1500));
const tabs = await (await fetch('http://127.0.0.1:9334/json')).json();
const ws = new WebSocket(tabs.find(t => t.type === 'page').webSocketDebuggerUrl);
await new Promise(r => { ws.onopen = r; });
let id = 0; const pending = {};
ws.onmessage = e => { const m = JSON.parse(e.data); if (m.id && pending[m.id]) { pending[m.id](m); delete pending[m.id]; } };
const send = (method, params = {}) => new Promise(r => { const i = ++id; pending[i] = r; ws.send(JSON.stringify({id: i, method, params})); });
await send('Emulation.setDeviceMetricsOverride', {width: 1440, height: 900, deviceScaleFactor: 1, mobile: false});
await send('Page.navigate', {url});
await new Promise(r => setTimeout(r, 2500));
const info = JSON.parse((await send('Runtime.evaluate', {expression: 'JSON.stringify({length: DEMO_LENGTH, chapters: DEMO_CHAPTERS})', returnByValue: true})).result.result.value);
const to = +arg('to', info.length);
console.log('length', info.length.toFixed(1), 's');
for (const c of info.chapters) console.log(c.at.toFixed(2).padStart(7), c.name);
fs.mkdirSync(out, {recursive: true});
const frames = Math.floor((to - from) * fps);
for (let n = 0; n < frames; n++) {
  await send('Runtime.evaluate', {expression: `renderAt(${from + n / fps})`});
  const shot = await send('Page.captureScreenshot', {format: 'png'});
  fs.writeFileSync(path.join(out, String(n).padStart(6, '0') + '.png'), Buffer.from(shot.result.data, 'base64'));
  if (n % 150 === 0) console.log('frame', n, 'of', frames);
}
ws.close(); chrome.kill();
