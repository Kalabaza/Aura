// Drives the real firmware through each screen and compares it with tests/references, pixel for
// pixel. The clock is virtual, so a run is repeatable and takes no real time.
//   npm test                 compare        npm run test:update      rewrite the references
import { mkdirSync, existsSync, readFileSync, writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { PNG } from 'pngjs';
import { HEIGHT, mockResponse, startDevice, WIDTH } from '../device.mjs';

const UPDATE = process.argv.includes('--update');
const REFERENCES = fileURLToPath(new URL('references/', import.meta.url));
const OUTPUT = fileURLToPath(new URL('output/', import.meta.url));
const NOON = Date.UTC(2026, 5, 16, 14, 30); // a Tuesday

const tap = (x, y) => [`touch ${x} ${y}`, 'run 60', 'release', 'run 400'];
const OPEN_SETTINGS = tap(60, 60);
const PAGES = ['screen', 'night', 'weather', 'look', 'wifi'];
const open = (page) => [...OPEN_SETTINGS, ...tap(120, 26 + PAGES.indexOf(page) * 53)];
const BACK = tap(60, 17);
const CLOSE = tap(120, 292);
const CHANGE_LOCATION = [...open('weather'), ...tap(120, 84)];
const RESET_WIFI = [...open('wifi'), ...tap(120, 104)];
const MAIN = ['run 14000']; // boot and the settings hint
const typeMadrid = [[192, 265], [12, 225], [60, 225], [84, 185], [180, 185], [60, 225]]
  .flatMap(([x, y]) => tap(x, y));

const LANGUAGES = ['es', 'de', 'fr', 'tr', 'sv', 'it'];
const IN_USE = 'useNightMode=1\nuseScreenOff=1\n';
const pref = (language) => `language=${language}\n`;

/** name: { steps, prefs?, code?, isDay?, hour?, http?, uptime?, same?, backlight?, still? } */
const CASES = {
  main: { steps: MAIN },
  // Nothing may repaint between two minutes
  main_idle: { steps: [...MAIN, 'run 20000'], same: 'main', still: true },
  main_no_data_idle: { steps: [...MAIN, 'run 20000'], http: 500, same: 'main_no_data', still: true },
  touch_after_25_days: { steps: [...MAIN, ...OPEN_SETTINGS], uptime: 2 ** 31, same: 'settings_home' },
  main_hourly: { steps: [...MAIN, ...tap(120, 260)] },
  main_hourly_24h_fahrenheit: { steps: [...MAIN, ...tap(120, 260)], prefs: 'use24Hour=1\nuseFahrenheit=1\n' },
  main_marker_tap: { steps: [...MAIN, ...tap(210, 148)], same: 'main_hourly' },
  main_marker_tap_twice: { steps: [...MAIN, ...tap(210, 148), ...tap(210, 148)], same: 'main' },
  main_night_mode: { steps: MAIN, prefs: 'useNightMode=1\n', hour: 22, isDay: false },
  main_night_mode_day_code: { steps: MAIN, prefs: 'useNightMode=1\n', hour: 22, code: 0 },
  main_hint: { steps: ['run 2000'] },
  main_offline: { steps: [...MAIN, 'wifi 0', 'run 2000'] },
  main_weak_signal: { steps: [...MAIN, 'rssi -65', 'run 2000'] },
  main_stale: { steps: [...MAIN, 'wifi 0', 'run 2400000'] },
  main_no_data: { steps: MAIN, http: 500 },
  loading: { steps: ['run 750'], prefs: 'simWifiSaved=0\n' },
  wifi_setup: { steps: ['run 12000'], prefs: 'simWifiSaved=0\n' },
  // Every group in use, so that home shows its longest values
  settings_home_in_use: { steps: [...MAIN, ...OPEN_SETTINGS], prefs: `${IN_USE}use24Hour=1\nuseFahrenheit=1\n` },
  settings_home_offline: { steps: [...MAIN, 'wifi 0', 'run 2000', ...OPEN_SETTINGS] },
  settings_home_long_city: {
    steps: [...MAIN, ...OPEN_SETTINGS], prefs: 'location=San Fernando del Valle de Catamarca, Catamarca\n',
  },
  settings_wifi_offline: { steps: [...MAIN, 'wifi 0', 'run 2000', ...open('wifi')] },
  settings_never: { steps: [...MAIN, ...open('screen'), ...tap(40, 166)], prefs: IN_USE, same: 'settings_screen' },
  settings_never_summary: {
    steps: [...MAIN, ...open('screen'), ...tap(40, 166), ...BACK], prefs: 'useScreenOff=1\n', same: 'settings_home',
  },
  settings_time_summary: {
    steps: [...MAIN, ...open('screen'), ...tap(120, 210), ...BACK, ...tap(120, 79), ...tap(207, 65), ...BACK],
    prefs: 'scrOffTimeout=60\n', same: 'settings_home_30_sec',
  },
  settings_home_30_sec: { steps: [...MAIN, ...OPEN_SETTINGS], prefs: 'useNightMode=1\nuseScreenOff=1\nscrOffTimeout=30\n' },
  settings_never_keeps_screen_on: {
    steps: [...MAIN, ...open('screen'), ...tap(40, 166), ...CLOSE, 'run 20000'],
    prefs: 'useScreenOff=1\n', backlight: 255, same: 'main',
  },
  settings_time_turns_screen_off: {
    steps: [...MAIN, ...open('screen'), ...tap(120, 166), ...CLOSE, 'run 6000'], backlight: 0, same: 'main',
  },
  settings_brightness: { steps: [...MAIN, ...open('screen'), ...tap(120, 88)], backlight: 128 },
  settings_night_disabled_slider: { steps: [...MAIN, ...open('night'), ...tap(180, 142)], same: 'settings_night' },
  settings_night_on_at_night: { steps: [...MAIN, ...open('night'), ...tap(207, 65)], hour: 22, backlight: 64 },
  settings_back: { steps: [...MAIN, ...open('weather'), ...BACK], same: 'settings_home' },
  settings_close: { steps: [...MAIN, ...open('weather'), ...CLOSE], same: 'main' },
  main_fahrenheit: { steps: MAIN, prefs: 'useFahrenheit=1\n' },
  settings_fahrenheit: { steps: [...MAIN, ...open('weather'), ...tap(180, 156), ...CLOSE], same: 'main_fahrenheit' },
  settings_24h: {
    steps: [...MAIN, ...open('weather'), ...tap(180, 156), ...tap(180, 228), ...CLOSE, ...tap(120, 260)],
    same: 'main_hourly_24h_fahrenheit',
  },
  settings_language_list: { steps: [...MAIN, ...open('look'), ...tap(170, 226)] },
  settings_language_picked: { steps: [...MAIN, ...open('look'), ...tap(170, 226), ...tap(170, 158)], same: 'settings_look_de' },
  settings_times_out: { steps: [...MAIN, ...OPEN_SETTINGS, 'run 31000'], same: 'main' },
  settings_page_times_out: { steps: [...MAIN, ...open('look'), ...tap(170, 226), 'run 31000'], same: 'main' },
  reset_wifi: { steps: [...MAIN, ...RESET_WIFI] },
  reset_wifi_cancelled: { steps: [...MAIN, ...RESET_WIFI, ...tap(50, 292)], same: 'settings_wifi' },
  location_cancelled: { steps: [...MAIN, ...CHANGE_LOCATION, ...tap(50, 292)], same: 'settings_weather' },
  location: { steps: [...MAIN, ...CHANGE_LOCATION] },
  location_keyboard: { steps: [...MAIN, ...CHANGE_LOCATION, ...tap(120, 76)] },
  location_results: { steps: [...MAIN, ...CHANGE_LOCATION, ...tap(120, 76), ...typeMadrid, ...tap(225, 265)] },
  location_saved: {
    steps: [...MAIN, ...CHANGE_LOCATION, ...tap(120, 76), ...typeMadrid, ...tap(225, 265), ...tap(180, 292), 'run 2000'],
  },
  screen_off: { steps: [...MAIN, 'run 6000'], prefs: 'useScreenOff=1\nscrOffTimeout=5\n', backlight: 0, same: 'main' },
  screen_wakes: { steps: [...MAIN, 'run 6000', ...tap(60, 60)], prefs: 'useScreenOff=1\nscrOffTimeout=5\n', backlight: 255, same: 'main' },
};
for (const code of [0, 1, 3, 45, 51, 63, 65, 66, 73, 77, 80, 86, 95, 99]) {
  CASES[`weather_${code}`] = { steps: MAIN, code };
}
for (const code of [0, 80]) CASES[`weather_${code}_night`] = { steps: MAIN, code, isDay: false };
LANGUAGES.forEach((name, i) => {
  CASES[`main_${name}`] = { steps: MAIN, prefs: pref(i + 1) };
  CASES[`reset_wifi_${name}`] = { steps: [...MAIN, ...RESET_WIFI], prefs: pref(i + 1) };
  CASES[`wifi_setup_${name}`] = { steps: ['run 12000'], prefs: `simWifiSaved=0\n${pref(i + 1)}` };
});

// The cases above run in the default style. The others share its logic, so they get what differs.
const PICK_STYLE = [...open('look'), ...tap(180, 128)];
CASES.style_picked = { steps: [...MAIN, ...PICK_STYLE, ...CLOSE], same: 'pixel_main' };
CASES.style_picked_stays = { steps: [...MAIN, ...PICK_STYLE], same: 'pixel_look' };
CASES.style_from_page = { steps: [...MAIN, 'style 3', 'run 400'], same: 'pixel_main' };
CASES.settings_from_page = { steps: [...MAIN, ...open('night'), 'style 3', 'run 400'], same: 'pixel_night' };
['settings', 'almanac', 'gauge', 'pixel', 'hills'].forEach((style, i) => {
  ['', ...LANGUAGES].forEach((name, j) => {
    const prefs = `style=${i}\n${pref(j)}`;
    const add = (page, steps, more) => {
      CASES[[style, page, name].filter(Boolean).join('_')] = { steps: [...MAIN, ...steps], prefs: prefs + more };
    };
    add('home', OPEN_SETTINGS, name && IN_USE);
    PAGES.forEach((page) => add(page, open(page), ''));
  });
  if (i === 0) return;
  const set = `style=${i}\n`;
  CASES[`${style}_main`] = { steps: MAIN, prefs: set };
  CASES[`${style}_hourly`] = { steps: [...MAIN, ...tap(120, 260)], prefs: set };
  CASES[`${style}_hourly_24h_fahrenheit`] = {
    steps: [...MAIN, ...tap(120, 260)], prefs: `${set}use24Hour=1\nuseFahrenheit=1\n`, code: 63,
  };
  CASES[`${style}_hint`] = { steps: ['run 2000'], prefs: set };
  CASES[`${style}_stale`] = { steps: [...MAIN, 'wifi 0', 'run 2400000'], prefs: set };
  CASES[`${style}_no_data`] = { steps: MAIN, prefs: set, http: 500 };
  CASES[`${style}_loading`] = { steps: ['run 750'], prefs: `${set}simWifiSaved=0\n` };
  CASES[`${style}_night_mode`] = { steps: MAIN, prefs: `${set}useNightMode=1\n`, hour: 22, isDay: false };
  CASES[`${style}_home_in_use`] = { steps: [...MAIN, ...OPEN_SETTINGS], prefs: set + IN_USE };
  CASES[`${style}_night_enabled`] = { steps: [...MAIN, ...open('night')], prefs: `${set}useNightMode=1\n` };
  CASES[`${style}_look_dark`] = { steps: [...MAIN, ...open('look')], prefs: set, isDay: false };
  CASES[`${style}_keyboard`] = { steps: [...MAIN, ...CHANGE_LOCATION, ...tap(120, 76)], prefs: set };
  for (const code of [0, 1, 3, 45, 51, 65, 66, 73, 80, 99]) {
    CASES[`${style}_weather_${code}`] = { steps: MAIN, prefs: set, code };
  }
  CASES[`${style}_weather_80_night`] = { steps: MAIN, prefs: set, code: 80, isDay: false };
  LANGUAGES.forEach((name, j) => {
    const both = set + pref(j + 1);
    CASES[`${style}_main_${name}`] = { steps: MAIN, prefs: both };
    CASES[`${style}_reset_${name}`] = { steps: [...MAIN, ...RESET_WIFI], prefs: both };
    CASES[`${style}_setup_${name}`] = { steps: ['run 12000'], prefs: `${both}simWifiSaved=0\n` };
  });
});

function toPng(screen) {
  const png = new PNG({ width: WIDTH, height: HEIGHT });
  for (let i = 0; i < WIDTH * HEIGHT; i++) {
    const p = screen.readUInt16LE(i * 2);
    png.data[i * 4] = (p >> 11) * 255 / 31;
    png.data[i * 4 + 1] = ((p >> 5) & 63) * 255 / 63;
    png.data[i * 4 + 2] = (p & 31) * 255 / 31;
    png.data[i * 4 + 3] = 255;
  }
  return png;
}

/** Runs one case and resolves to its screen, backlight and the number of flushes in its last step. */
function run(name, { steps, prefs = '', code = 2, isDay = true, hour, http = 200, uptime = 0 }) {
  const now = new Date(NOON);
  if (hour !== undefined) now.setUTCHours(hour);
  const prefsFile = `${OUTPUT}${name}.prefs`;
  writeFileSync(prefsFile, prefs);
  const commands = [`time ${now.getTime() / 1000}`, ...steps];
  let runs = commands.filter((c) => c.startsWith('run')).length;
  const screen = Buffer.alloc(WIDTH * HEIGHT * 2); // RGB565, as flushed
  let backlight = 0;
  let flushes = 0;
  return new Promise((resolve, reject) => {
    const timer = setTimeout(() => { device.stop(); reject(new Error('timed out')); }, 20000);
    const device = startDevice({
      env: { AURA_VIRTUAL_CLOCK: String(uptime), AURA_PREFS: prefsFile },
      onFrame(type, payload) {
        if (type === 'F') {
          flushes++;
          const [x, y, w, h] = [0, 2, 4, 6].map((o) => payload.readUInt16LE(o));
          for (let row = 0; row < h; row++) {
            payload.copy(screen, ((y + row) * WIDTH + x) * 2, 8 + row * w * 2, 8 + (row + 1) * w * 2);
          }
        } else if (type === 'B') {
          backlight = payload[0];
        } else if (type === 'H') {
          const body = JSON.stringify(mockResponse(payload.toString(), { code, isDay, now }));
          device.send(`http ${http} ${body}`);
        } else if (type === 'R') {
          if (--runs > 0) { flushes = 0; return; }
          clearTimeout(timer);
          device.stop();
          resolve({ screen, backlight, flushes }); // frames of this chunk still land
        }
      },
      onExit: () => reject(new Error('firmware exited')), // no-op once resolved
    });
    commands.forEach(device.send);
  });
}

mkdirSync(REFERENCES, { recursive: true });
mkdirSync(OUTPUT, { recursive: true });
const only = process.argv.slice(2).filter((a) => !a.startsWith('--'));
const names = Object.keys(CASES).filter((n) => !only.length || only.some((o) => n.includes(o)));
const total = names.length;
let failures = 0;

async function check(name) {
  const test = CASES[name];
  const problems = [];
  try {
    const { screen, backlight, flushes } = await run(name, test);
    const png = toPng(screen);
    // no PNG row filter: choosing one per row costs more than running the case
    writeFileSync(`${OUTPUT}${name}.png`, PNG.sync.write(png, { filterType: 0 }));
    if (test.backlight !== undefined && backlight !== test.backlight) {
      problems.push(`backlight ${backlight}, expected ${test.backlight}`);
    }
    if (test.still && flushes) problems.push(`${flushes} flushes while idle`);
    const reference = `${REFERENCES}${test.same ?? name}.png`;
    if (UPDATE && !test.same) {
      writeFileSync(reference, PNG.sync.write(png));
    } else if (!existsSync(reference)) {
      problems.push('no reference; run npm run test:update');
    } else {
      const expected = PNG.sync.read(readFileSync(reference)).data;
      let different = 0;
      for (let i = 0; !expected.equals(png.data) && i < expected.length; i += 4) {
        if (expected.compare(png.data, i, i + 4, i, i + 4) !== 0) different++;
      }
      if (different) problems.push(`${different} pixels differ, see tests/output/${name}.png`);
    }
  } catch (err) {
    problems.push(err.message);
  }
  if (problems.length) failures++;
  console.info(`${problems.length ? 'FAIL' : 'ok  '} ${name}${problems.map((p) => `: ${p}`).join('')}`);
}

// `same` cases compare with a reference another case writes, so they go last
const queue = names.sort((a, b) => !!CASES[a].same - !!CASES[b].same);
const next = async () => { while (queue.length) await check(queue.shift()); };
await Promise.all(Array.from({ length: 8 }, next));
console.info(`${total - failures}/${total} passed`);
process.exitCode = failures ? 1 : 0;
