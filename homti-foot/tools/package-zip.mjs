import { spawnSync } from 'node:child_process';
import { existsSync } from 'node:fs';
import { resolve } from 'node:path';

const root = resolve(import.meta.dirname, '..');
const outZip = resolve(root, '..', 'homti-foot-release.zip');

if (!existsSync(resolve(root, 'dist', 'index.html'))) {
  console.error('Run `npm run build` first so dist/ is included.');
  process.exit(1);
}

const py = `
import os, zipfile
root = ${JSON.stringify(root)}
out = ${JSON.stringify(outZip)}
skip_dirs = {'node_modules', '.git', '.vite'}
with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as zf:
    for dirpath, dirnames, filenames in os.walk(root):
        dirnames[:] = [d for d in dirnames if d not in skip_dirs]
        for fn in filenames:
            full = os.path.join(dirpath, fn)
            rel = os.path.relpath(full, root)
            zf.write(full, os.path.join('homti-foot', rel))
print('Wrote', out, os.path.getsize(out), 'bytes')
`;

const res = spawnSync('python3', ['-c', py], { stdio: 'inherit' });
process.exit(res.status ?? 0);
