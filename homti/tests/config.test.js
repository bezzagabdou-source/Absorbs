import test from 'node:test';
import assert from 'node:assert/strict';
import { CELEBRATIONS, DEFAULT_SETTINGS, I18N, QUALITY, translate } from '../src/config.js';
import { formatClock, seededRandom } from '../src/utils.js';

test('Arabic RTL and French/English LTR are available', () => {
  assert.equal(translate('ar', 'dir'), 'rtl');
  assert.equal(translate('fr', 'dir'), 'ltr');
  assert.equal(translate('en', 'dir'), 'ltr');
  assert.ok(I18N.ar.quick && I18N.fr.quick && I18N.en.quick);
});

test('celebration IDs are unique and default unlocks are valid', () => {
  assert.equal(CELEBRATIONS.length, 15);
  assert.deepEqual(CELEBRATIONS.map((item) => item.id), [
    'spin', 'slide', 'corner', 'cradle', 'silent', 'dance', 'plane', 'shirt',
    'message', 'sky', 'sujood', 'crowd', 'anger', 'lens', 'windmill',
  ]);
  assert.equal(new Set(CELEBRATIONS.map((item) => item.id)).size, CELEBRATIONS.length);
  for (const id of DEFAULT_SETTINGS.unlocked) assert.ok(CELEBRATIONS.some((item) => item.id === id));
});

test('three quality levels have bounded mobile settings', () => {
  assert.deepEqual(Object.keys(QUALITY), ['low', 'medium', 'high']);
  for (const quality of Object.values(QUALITY)) {
    assert.ok(quality.pixelRatio > 0 && quality.pixelRatio <= 1.5);
    assert.ok(quality.particles <= 140);
    assert.ok(quality.animationStride >= 1);
  }
});

test('match clock maps real duration to 90 minutes and clamps at fulltime', () => {
  assert.equal(formatClock(0, 180), '00:00');
  assert.equal(formatClock(90, 180), '45:00');
  assert.equal(formatClock(180, 180), '90:00');
  assert.equal(formatClock(999, 180), '90:00');
});

test('seeded random is deterministic and bounded', () => {
  const a = seededRandom(42), b = seededRandom(42);
  for (let i = 0; i < 20; i += 1) {
    const value = a();
    assert.equal(value, b());
    assert.ok(value >= 0 && value < 1);
  }
});
