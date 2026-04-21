// A running copy of the firmware (host/main.cpp) and the protocol it speaks.
import { spawn } from 'node:child_process';
import { fileURLToPath } from 'node:url';

export const ROOT = fileURLToPath(new URL('..', import.meta.url));
export const PROGRAM = `${ROOT}.pio/build/sim/program`;
export const WIDTH = 240;
export const HEIGHT = 320;

/**
 * Starts the firmware and calls onFrame(type, payload, rawFrame) for each frame it writes.
 * Frame types and commands are documented in host/main.cpp.
 */
export function startDevice({ env = {}, onFrame, onExit = () => {} }) {
  const child = spawn(PROGRAM, { env: { ...process.env, ...env }, stdio: ['pipe', 'pipe', 'inherit'] });
  let buffer = Buffer.alloc(0);
  child.stdout.on('data', (chunk) => {
    buffer = buffer.length ? Buffer.concat([buffer, chunk]) : chunk;
    while (buffer.length >= 5) {
      const end = 5 + buffer.readUInt32LE(1);
      if (buffer.length < end) break;
      onFrame(String.fromCharCode(buffer[0]), buffer.subarray(5, end), buffer.subarray(0, end));
      buffer = buffer.subarray(end);
    }
  });
  child.stdin.on('error', () => {}); // the firmware may exit (restart) while a command is on its way
  child.on('error', (err) => { console.error(`[device] ${err.message}`); onExit(); });
  child.on('exit', () => onExit());
  return {
    send: (command) => child.stdin.write(`${command}\n`),
    stop: () => child.kill(),
  };
}

const PLACES = [
  ['London', 'England', 51.50853, -0.12574],
  ['Madrid', 'Madrid', 40.4165, -3.70256],
  ['Barcelona', 'Catalonia', 41.38879, 2.15899],
  ['Berlin', 'State of Berlin', 52.52437, 13.41053],
  ['Reykjavík', 'Capital Region', 64.13548, -21.89541],
  ['Tokyo', 'Tokyo', 35.6895, 139.69171],
];

/**
 * Open-Meteo's answer for a firmware request, without the network. `code` is the WMO code of the
 * current weather; the forecast after it is a fixed mix that covers every kind of flag.
 */
export function mockResponse(url, { code = 2, isDay = true, now = new Date() } = {}) {
  const query = new URL(url).searchParams;
  if (url.includes('geocoding-api')) {
    const name = query.get('name').toLowerCase();
    const results = PLACES.filter((p) => p[0].toLowerCase().startsWith(name))
      .map(([place, admin1, latitude, longitude]) => ({ name: place, admin1, latitude, longitude }));
    return results.length ? { results } : {};
  }
  const iso = (ms) => new Date(ms).toISOString();
  const start = now.getTime();
  const seven = (fn) => Array.from({ length: 7 }, (_, i) => fn(i));
  const codes = [code, 0, 3, 63, 95, 73, 45];
  return {
    utc_offset_seconds: 0,
    current: { temperature_2m: 18.4, apparent_temperature: 16.2, is_day: +isDay, weather_code: code },
    daily: {
      time: seven((i) => iso(start + i * 864e5).slice(0, 10)),
      temperature_2m_min: [12.1, 9.8, 8.6, 7.9, 10.7, -2.2, -0.3],
      temperature_2m_max: [19.2, 17.4, 15.1, 13.6, 16.2, 3.8, 11.5],
      weather_code: codes,
    },
    hourly: {
      time: seven((i) => `${iso(start + i * 36e5).slice(0, 13)}:00`),
      temperature_2m: [18.4, 18.1, 17.2, 16, 15.1, 14.4, 13.9],
      precipitation_probability: [0, 5, 20, 45, 80, 100, 60],
      is_day: seven((i) => { const h = (now.getUTCHours() + i) % 24; return +(h >= 7 && h < 20); }),
      weather_code: [code, 1, 2, 51, 80, 65, 66],
    },
  };
}
