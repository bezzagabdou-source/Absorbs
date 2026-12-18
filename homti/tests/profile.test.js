import test from 'node:test';
import assert from 'node:assert/strict';

const values = new Map();
globalThis.localStorage = {
  getItem: (key) => values.get(key) ?? null,
  setItem: (key, value) => values.set(key, String(value)),
  removeItem: (key) => values.delete(key),
};
const { loadProfile, recordFulltime, saveProfile } = await import('../src/Profile.js');
const { DEFAULT_SETTINGS } = await import('../src/config.js');
const { loadSettings, saveSettings } = await import('../src/utils.js');

test('fulltime records a win, reward, XP and goals exactly once', () => {
  const profile = loadProfile();
  const reward = recordFulltime(profile, { userTeam: 0, score: [2, 1], mode: 'match', goals: 2 });
  assert.equal(reward, 60);
  assert.equal(profile.matches, 1);
  assert.equal(profile.wins, 1);
  assert.equal(profile.goals, 2);
  assert.equal(profile.xp, 100);
  assert.equal(profile.history.length, 1);
  assert.equal(profile.history[0].result, 'win');
});

test('training does not farm profile rewards or matches', () => {
  const profile = loadProfile();
  const before = JSON.stringify(profile);
  assert.equal(recordFulltime(profile, { userTeam: 0, score: [5, 0], mode: 'training', goals: 5 }), 0);
  assert.equal(JSON.stringify(profile), before);
});

test('profile and settings survive a save/load round trip', () => {
  const profile = loadProfile();
  profile.goals = 7;
  saveProfile(profile);
  assert.equal(loadProfile().goals, 7);
  const settings = loadSettings(DEFAULT_SETTINGS);
  settings.language = 'fr';
  settings.quality = 'low';
  settings.controlLayout = { shoot: { left: '70%', top: '65%' } };
  saveSettings(settings);
  const restored = loadSettings(DEFAULT_SETTINGS);
  assert.equal(restored.language, 'fr');
  assert.equal(restored.quality, 'low');
  assert.deepEqual(restored.controlLayout, settings.controlLayout);
});
