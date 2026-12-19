#!/usr/bin/env node
import { mkdir, writeFile } from 'node:fs/promises';
import path from 'node:path';
import {
  runControlStress, runFullMatch, runManualControlStress, runReceptionStress, runSaveStress, runShotStress, summarizeFullMatch,
} from '../homti/tests/stress-fixtures.js';

const options = { receptions: 100, shots: 100, saves: 100, matches: 8, minutes: 0.5, out: null };
const args = process.argv.slice(2);
for (let index = 0; index < args.length; index += 1) {
  const arg = args[index];
  if (arg === '--help' || arg === '-h') {
    console.log('Usage: node scripts/homti-stress.mjs [--receptions 100] [--shots 100] [--saves 100] [--matches 8] [--minutes 0.5] [--out homti/test-results/stress.json]');
    process.exit(0);
  }
  const key = arg.replace(/^--/, '');
  if (!['receptions', 'shots', 'saves', 'matches', 'minutes', 'out'].includes(key)) throw new Error(`Unknown argument: ${arg}`);
  const value = args[++index];
  if (value === undefined) throw new Error(`Missing value for ${arg}`);
  options[key] = key === 'out' ? value : Number(value);
}
for (const key of ['receptions', 'shots', 'saves', 'matches', 'minutes']) {
  if (!Number.isFinite(options[key]) || options[key] < 0) throw new Error(`Invalid ${key}: ${options[key]}`);
}

const control = runControlStress();
const manualControl = runManualControlStress();
const receptions = runReceptionStress(options.receptions);
const shots = runShotStress(options.shots);
const saves = runSaveStress(options.saves);
const formations = ['5v5', '4-3-3', '4-4-2', '3-5-2'];
const matches = Array.from({ length: options.matches }, (_, index) => runFullMatch({
  seed: 7 + index * 17,
  formation: formations[index % formations.length],
  minutes: options.minutes,
  userTeam: -1,
}));
const replaySource = { seed: 77, formation: '5v5', minutes: Math.min(options.minutes, 0.25), userTeam: -1 };
const replayA = runFullMatch(replaySource);
const replayB = runFullMatch(replaySource);
const matchSummaries = matches.map(summarizeFullMatch);
const report = {
  deterministic: true,
  fixedHz: 120,
  control,
  manualControl,
  receptions,
  shots,
  saves,
  matches: matchSummaries,
  replay: { equal: replayA.hash === replayB.hash && replayA.steps === replayB.steps, hash: replayA.hash, steps: replayA.steps },
};
const failed = control.failures.length > 0 || manualControl.failures.length > 0
  || receptions.failures.length > 0 || shots.failures.length > 0 || saves.failures.length > 0
  || matches.some((match) => match.match.state !== 'fulltime' || !match.finite)
  || !report.replay.equal;
report.passed = !failed;
const serialized = `${JSON.stringify(report, null, 2)}\n`;
if (options.out) {
  const output = path.resolve(options.out);
  await mkdir(path.dirname(output), { recursive: true });
  await writeFile(output, serialized);
}
process.stdout.write(serialized);
if (failed) process.exitCode = 1;
