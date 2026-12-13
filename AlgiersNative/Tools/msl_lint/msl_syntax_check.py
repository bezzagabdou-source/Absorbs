#!/usr/bin/env python3
"""
El Bahdja — lightweight MSL syntax/type lint for FatakaShaders.metal (no Mac required).

Parses the Metal Shading Language file as C++17 against a minimal metal_stdlib shim
(AST-level check via libclang: expressions type-check, swizzles resolve, overloads
viable). This catches MOST porting errors long before CI. It is NOT a substitute for
the Metal compiler — the Xcode macOS CI job remains the authoritative gate.

Usage:  python3 Tools/msl_lint/msl_syntax_check.py [path/to/Shader.metal]

Requires: pip install libclang
Exit code 0 = no errors (warnings are printed but tolerated, e.g. [[buffer]] attrs).
"""
import os
import sys

def _find_libclang():
    try:
        import clang.cindex as ci
        native = os.path.join(os.path.dirname(ci.__file__), 'native', 'libclang.so')
        if os.path.exists(native):
            return ci, native
        import glob
        hits = glob.glob(os.path.dirname(ci.__file__) + '/**/libclang.*', recursive=True)
        return (ci, hits[0]) if hits else (ci, None)
    except Exception:
        return None, None

def main():
    here = os.path.dirname(os.path.abspath(__file__))
    shim_dir = os.path.join(here, 'data')
    target = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, '..', '..', 'iOS', 'Sources', 'Metal', 'FatakaShaders.metal')
    target = os.path.abspath(target)
    ci, libclang = _find_libclang()
    if ci is None:
        print('[msl-lint] libclang python bindings missing — pip install libclang', file=sys.stderr)
        return 2
    if libclang:
        ci.Config.set_library_file(libclang)
    idx = ci.Index.create()
    tu = idx.parse(target, args=['-x', 'c++', '-std=c++17', '-I', shim_dir, '-fsyntax-only'])
    errors, warnings = [], 0
    for d in tu.diagnostics:
        if d.severity >= 3:
            errors.append(f'ERROR L{d.location.line}: {d.spelling}')
        elif d.severity == 2:
            warnings += 1
    for e in errors:
        print('[msl-lint]', e)
    print(f'[msl-lint] {target}: {len(errors)} errors, {warnings} warnings')
    return 1 if errors else 0

if __name__ == '__main__':
    sys.exit(main())
