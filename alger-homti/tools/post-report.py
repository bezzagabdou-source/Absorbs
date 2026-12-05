#!/usr/bin/env python3
"""
Posts the CI test report as commit comments.

GitHub caps a comment body at 65 536 characters, so logs and every screenshot
preview are posted as separate comments (each generated thumbnail is ~20-45 kB
of base64).
"""
import os
import subprocess
import sys
import tempfile

REPO = os.environ['GITHUB_REPOSITORY']
SHA = os.environ['GITHUB_SHA']
LIMIT = 60000


def comment(body: str) -> bool:
    if not body.strip():
        return True
    body = body[:LIMIT]
    with tempfile.NamedTemporaryFile('w', suffix='.md', delete=False) as fh:
        fh.write(body)
        path = fh.name
    try:
        res = subprocess.run(
            ['gh', 'api', '-X', 'POST', f'repos/{REPO}/commits/{SHA}/comments',
             '-F', f'body=@{path}'],
            capture_output=True, text=True, timeout=120)
        if res.returncode != 0:
            print(f'comment failed: {res.stderr[:300]}', file=sys.stderr)
            return False
        return True
    finally:
        os.unlink(path)


def tail(path: str, n: int) -> str:
    try:
        with open(path, 'rb') as fh:
            fh.seek(0, os.SEEK_END)
            size = fh.tell()
            fh.seek(max(0, size - n))
            return fh.read().decode('utf-8', 'replace')
    except OSError:
        return '(no log)'


def main() -> None:
    report = []
    report.append('### ALGER HOMTI · smoke test\n```\n' +
                  tail('smoke.log', 14000) + '\n```')
    comment('\n'.join(report))
    comment('### ALGER HOMTI · screenshots (capture log)\n```\n' +
            tail('shots.log', 8000) + '\n```')

    shots = 'build/shots'
    if not os.path.isdir(shots):
        return
    for name in sorted(f for f in os.listdir(shots) if f.endswith('.png')):
        path = os.path.join(shots, name)
        try:
            out = subprocess.run(['node', 'tools/thumb.mjs', path],
                                 capture_output=True, text=True, timeout=180).stdout
        except Exception as exc:  # noqa: BLE001
            out = f'{name}: thumbnail failed ({exc})'
        comment('### 🖼 ' + name + '\n' + out)


if __name__ == '__main__':
    main()
