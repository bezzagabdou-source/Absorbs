#!/usr/bin/env python3
"""Appends inline base64 previews of every screenshot to a commit comment."""
import os
import subprocess

print('\n### screenshots (inline previews)\n')
d = 'build/shots'
if not os.path.isdir(d):
    print('no screenshots directory')
    raise SystemExit(0)

files = sorted(f for f in os.listdir(d) if f.endswith('.png'))
# 2 per call keeps each markdown chunk small enough for the comments API
for i in range(0, len(files), 2):
    chunk = [os.path.join(d, f) for f in files[i:i + 2]]
    try:
        out = subprocess.run(['node', 'tools/thumb.mjs', *chunk],
                             capture_output=True, text=True, timeout=180).stdout
        if out.strip():
            print(out)
    except Exception as exc:  # noqa: BLE001
        print(f'thumb failed: {exc}')
