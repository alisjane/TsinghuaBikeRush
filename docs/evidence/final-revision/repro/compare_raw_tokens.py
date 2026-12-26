from pathlib import Path
import re
import subprocess
import sys

before, after = map(Path, sys.argv[1:3])
paths = sorted(p.relative_to(before) for folder in ['src','include','tests']
               for p in (before/folder).iterdir() if p.suffix in {'.cpp','.h'})


def spellings(tree, path):
    proc = subprocess.run(['c++', '-std=c++17', '-x', 'c++', '-fsyntax-only', '-Xclang',
                           '-dump-raw-tokens', str(tree/path)], capture_output=True, check=True)
    # A dump entry may span physical lines for whitespace or a raw string.
    entries = re.split(rb"\tLoc=<[^\r\n]+>\r?\n", proc.stderr)
    spellings = []
    for entry in entries:
        if entry.startswith((b'comment ', b'unknown ')) or not entry:
            continue
        end = entry.rfind(b"'\t")
        if end == -1:
            raise ValueError(f'Unexpected compiler token format in {path}')
        spellings.append(entry[:end + 1])
    return spellings


for path in paths:
    original = spellings(before, path)
    revised = spellings(after, path)
    if not original or original != revised:
        raise SystemExit(f'{path}: raw tokens changed')
    print(f'{path}: {len(original):,} identical non-comment, non-whitespace compiler tokens')
