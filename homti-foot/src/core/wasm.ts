import type { SimState } from './sim';

interface WasmModule {
  HEAPF32: Float32Array;
  _engine_create(): void;
  _engine_reset(): void;
  _engine_update(delta: number, x: number, y: number, sprint: number): void;
  _engine_state_ptr(): number;
  _engine_kick(shot: number, charge: number): void;
}
interface WasmFactoryOptions { locateFile: (path: string) => string }
type WasmFactory = (options: WasmFactoryOptions) => Promise<WasmModule>;

export interface WasmBackend {
  readonly name: string;
  update(delta: number, x: number, y: number, sprint: boolean, output: SimState): void;
  kick(shot: boolean, charge: number): void;
  reset(): void;
}

/** Load the optional Emscripten module from the same-origin public WASM folder. */
export async function loadWasmBackend(): Promise<WasmBackend | null> {
  const scriptUrl = '/wasm/homti_core_wasm.js';
  try {
    const probe = await fetch(scriptUrl, { method: 'HEAD', cache: 'no-store' });
    if (!probe.ok) return null;
    const imported = await import(/* @vite-ignore */ scriptUrl) as { default?: WasmFactory };
    if (typeof imported.default !== 'function') return null;
    const module = await imported.default({ locateFile: (path) => `/wasm/${path}` });
    module._engine_create();
    const pointer = module._engine_state_ptr() >>> 2;
    let heapBuffer = module.HEAPF32.buffer;
    let stateView = module.HEAPF32.subarray(pointer, pointer + 8);
    return {
      name: 'C++20 · WEBASSEMBLY',
      update(delta, x, y, sprint, output) {
        module._engine_update(delta, x, y, sprint ? 1 : 0);
        if (module.HEAPF32.buffer !== heapBuffer) {
          heapBuffer = module.HEAPF32.buffer;
          stateView = module.HEAPF32.subarray(pointer, pointer + 8);
        }
        output.playerX = stateView[0] ?? 0;
        output.playerZ = stateView[1] ?? 0;
        output.velocityX = stateView[2] ?? 0;
        output.velocityZ = stateView[3] ?? 0;
        output.ballX = stateView[4] ?? 0;
        output.ballZ = stateView[5] ?? 0;
        output.ballVx = stateView[6] ?? 0;
        output.ballVz = stateView[7] ?? 0;
      },
      kick(shot, charge) { module._engine_kick(shot ? 1 : 0, charge); },
      reset() { module._engine_reset(); },
    };
  } catch {
    // The optional module is absent or this browser cannot load the selected SIMD build.
    // The deterministic TypeScript backend remains available as a compatibility path.
    return null;
  }
}
