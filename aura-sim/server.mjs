// Aura simulator: builds the firmware for this computer and shows its screen in the browser.
import { watch } from 'node:fs';
import { readFile } from 'node:fs/promises';
import { createServer } from 'node:http';
import { build } from './build.mjs';
import { mockResponse, ROOT, startDevice } from './device.mjs';

const PORT = Number(process.env.PORT ?? 5173);
const COMMAND = /^(touch \d+ \d+|release|wifi [01]|rssi -?\d+|style \d+|time \d+|refresh)$/;
const sessions = new Map(); // page id -> { device, response, weather }

let building = null;
let buildAgain = false;
function rebuild() {
  if (building) { buildAgain = true; return building; }
  building = build().then((compiled) => {
    console.info(`[sim] ready (compiled ${compiled} files)`);
    return compiled;
  }, (err) => {
    console.info(`[sim] build failed\n${err.stderr || err.message}`);
    return -1;
  }).then((compiled) => {
    building = null;
    if (compiled > 0) for (const s of sessions.values()) s.device.stop(); // pages reconnect to the new build
    if (buildAgain) { buildAgain = false; return rebuild(); }
    return compiled >= 0;
  });
  return building;
}

async function answer(session, url) {
  const { code, isDay, live } = session.weather;
  if (!live) return `http 200 ${JSON.stringify(mockResponse(url, { code, isDay }))}`;
  try {
    const res = await fetch(url, { signal: AbortSignal.timeout(5000) });
    return `http ${res.status} ${(await res.text()).replaceAll('\n', ' ')}`;
  } catch (err) {
    console.warn(`[sim] ${err.message}`);
    return 'http -1';
  }
}

async function openStream(id, response) {
  if (building && !(await building)) {
    response.writeHead(503).end('Build failed, see the terminal');
    return;
  }
  if (response.destroyed) return; // the page left during the build
  response.writeHead(200, { 'Content-Type': 'application/octet-stream', 'Cache-Control': 'no-store' });
  const session = { weather: { code: 2, isDay: true, live: false } };
  session.device = startDevice({
    env: { AURA_PREFS: `${ROOT}.pio/build/sim/preferences.txt` },
    onFrame(type, payload, raw) {
      if (type === 'H') answer(session, payload.toString()).then(session.device.send);
      else response.write(raw);
    },
    onExit() { sessions.delete(id); response.end(); },
  });
  sessions.set(id, session);
  response.on('close', () => session.device.stop());
}

const server = createServer(async (request, response) => {
  const url = new URL(request.url, 'http://localhost');
  const id = url.searchParams.get('id');
  if (request.method === 'GET' && url.pathname === '/') {
    response.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8' });
    response.end(await readFile(new URL('index.html', import.meta.url)));
  } else if (request.method === 'GET' && url.pathname === '/screen' && id) {
    await openStream(id, response);
  } else if (request.method === 'POST' && url.pathname === '/command' && sessions.has(id)) {
    const session = sessions.get(id);
    const command = url.searchParams.get('c') ?? '';
    const weather = /^weather (live|(\d+) ([01]))$/.exec(command);
    if (weather) {
      session.weather = { live: weather[1] === 'live', code: Number(weather[2]), isDay: weather[3] === '1' };
      session.device.send('refresh');
    } else if (COMMAND.test(command)) {
      session.device.send(command);
    } else {
      response.writeHead(400).end();
      return;
    }
    response.writeHead(204).end();
  } else {
    response.writeHead(404).end();
  }
});

let debounce;
for (const dir of ['aura', 'aura/src', 'aura-sim/host', 'lvgl/src']) {
  watch(ROOT + dir, (_, file) => {
    if (file?.startsWith('aura.ino.cpp')) return; // PlatformIO's temporary file, from a device build
    clearTimeout(debounce);
    debounce = setTimeout(rebuild, 100);
  });
}
rebuild();
server.listen(PORT, process.env.HOST ?? '127.0.0.1', () => {
  console.info(`[sim] http://localhost:${PORT}`);
});
