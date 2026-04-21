// Builds the firmware for this computer with g++ directly: `pio run` takes seconds to find that
// nothing changed. PlatformIO still downloads the libraries, at the versions in platformio.ini.
import { execFile, execFileSync } from 'node:child_process';
import { existsSync, mkdirSync, readdirSync, readFileSync, renameSync, statSync, utimesSync } from 'node:fs';
import { availableParallelism, homedir } from 'node:os';
import { dirname, relative } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { promisify } from 'node:util';
import { PROGRAM, ROOT } from './device.mjs';

const run = promisify(execFile);
const PIO = [`${homedir()}/.platformio/penv/bin/pio`, `${homedir()}/.platformio/penv/Scripts/pio.exe`]
  .find(existsSync) ?? 'pio';
const LIBS = `${ROOT}.pio/libdeps/sim`;
const OUT = `${ROOT}.pio/build/sim/obj`;
const TMP = `.${process.pid}.tmp`; // `npm start` may be building the same files
const FLAGS = ['-DLV_CONF_INCLUDE_SIMPLE', `-DLV_CONF_PATH="${ROOT}lvgl/src/lv_conf.h"`,
  `-I${ROOT}aura-sim/host`, `-I${LIBS}/lvgl`, `-I${LIBS}/lvgl/src`, `-I${LIBS}/ArduinoJson/src`];

const sources = (dir) => readdirSync(dir, { recursive: true })
  .filter((f) => /\.(c|cpp)$/.test(f)).map((f) => `${dir}/${f}`);

export async function build() {
  if (!existsSync(`${LIBS}/lvgl`) || !existsSync(`${LIBS}/ArduinoJson`)) {
    execFileSync(PIO, ['pkg', 'install', '-e', 'sim'], { cwd: ROOT, stdio: 'inherit' });
  }
  const times = new Map();
  const mtime = (file) => {
    if (!times.has(file)) times.set(file, statSync(file, { throwIfNoEntry: false })?.mtimeMs ?? Infinity);
    return times.get(file);
  };
  // Stale when anything the compiler read last time (its .d file), or this script, is newer
  const stale = (object) => {
    if (!existsSync(object) || !existsSync(`${object}.d`)) return true;
    const built = statSync(object).mtimeMs;
    const deps = readFileSync(`${object}.d`, 'utf8').replace(/\\\r?\n/g, ' ').split('\n')[0]
      .split(/: (.*)/)[1].trim().split(/(?<!\\)\s+/).map((d) => d.replaceAll('\\ ', ' '));
    return [...deps, fileURLToPath(import.meta.url)].some((d) => mtime(d) > built);
  };

  const units = [`${ROOT}aura-sim/host/main.cpp`, ...sources(`${ROOT}aura/src`), ...sources(`${LIBS}/lvgl/src`)]
    .map((source) => ({ source, object: `${OUT}/${relative(ROOT, source)}.o` }));
  const queue = units.filter((u) => stale(u.object));
  const compiled = queue.length;
  const worker = async () => {
    for (let unit; (unit = queue.shift());) {
      const { source, object } = unit;
      mkdirSync(dirname(object), { recursive: true });
      const started = new Date();
      // main.cpp is what changes on every save, so it trades speed of the code for speed of the build
      await run(source.endsWith('.c') ? 'gcc' : 'g++',
        [...FLAGS, source.endsWith('main.cpp') ? '-O1' : '-O2', '-MMD', '-MF', `${object}.d`, '-c', source, '-o', `${object}${TMP}`],
        { maxBuffer: 1 << 24 });
      utimesSync(`${object}${TMP}`, started, started); // a file saved during the compile is newer
      renameSync(`${object}${TMP}`, object); // an interrupted compile must not look up to date
    }
  };
  await Promise.all(Array.from({ length: availableParallelism() }, worker));

  // By time and not by `compiled`, so that a failed link is tried again
  const linked = statSync(PROGRAM, { throwIfNoEntry: false })?.mtimeMs ?? 0;
  if (units.some((u) => statSync(u.object).mtimeMs > linked)) {
    await run('g++', ['-o', `${PROGRAM}${TMP}`, ...units.map((u) => u.object)]);
    renameSync(`${PROGRAM}${TMP}`, PROGRAM); // the old one may be running
  }
  return compiled;
}

if (import.meta.url === pathToFileURL(process.argv[1]).href) {
  console.info(`[sim] compiled ${await build()} files`);
}
