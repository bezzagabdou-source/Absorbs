/**
 * Lightweight asset registry/loader with automatic retry and progress callbacks.
 * Ready for optional Draco/Meshopt/KTX2 glTF packs while keeping boot instant via
 * cached procedural CanvasTextures.
 */
export interface LoadProgress {
  done: number;
  total: number;
  label: string;
}

export class AssetLoader {
  private cache = new Map<string, unknown>();

  get<T>(key: string): T | undefined {
    return this.cache.get(key) as T | undefined;
  }

  set<T>(key: string, value: T): T {
    this.cache.set(key, value);
    return value;
  }

  async fetchWithRetry(url: string, retries = 2, delayMs = 350): Promise<Response> {
    let lastErr: unknown;
    for (let attempt = 0; attempt <= retries; attempt++) {
      try {
        const res = await fetch(url);
        if (!res.ok) throw new Error(`HTTP ${res.status} loading ${url}`);
        return res;
      } catch (err) {
        lastErr = err;
        if (attempt < retries) {
          await new Promise((r) => setTimeout(r, delayMs * (attempt + 1)));
        }
      }
    }
    throw lastErr;
  }

  async runPipeline(
    steps: Array<{ label: string; run: () => Promise<void> | void }>,
    onProgress?: (p: LoadProgress) => void
  ): Promise<void> {
    const total = steps.length;
    for (let i = 0; i < total; i++) {
      const s = steps[i];
      onProgress?.({ done: i, total, label: s.label });
      await s.run();
    }
    onProgress?.({ done: total, total, label: 'ready' });
  }

  clear(): void {
    this.cache.clear();
  }
}
