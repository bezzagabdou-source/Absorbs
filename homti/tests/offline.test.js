import test from 'node:test';
import assert from 'node:assert/strict';
import { shouldRegisterServiceWorker } from '../src/utils.js';

test('service worker is limited to secure web origins and excluded from Android WebViewAssetLoader', () => {
  assert.equal(shouldRegisterServiceWorker({ protocol: 'https:', hostname: 'example.com' }, true), true);
  assert.equal(shouldRegisterServiceWorker({ protocol: 'http:', hostname: 'localhost' }, true), true);
  assert.equal(shouldRegisterServiceWorker({ protocol: 'https:', hostname: 'appassets.androidplatform.net' }, true), false);
  assert.equal(shouldRegisterServiceWorker({ protocol: 'http:', hostname: 'example.com' }, false), false);
  assert.equal(shouldRegisterServiceWorker({ protocol: 'file:', hostname: '' }, true), false);
});
