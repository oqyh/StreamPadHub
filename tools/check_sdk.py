"""Check that a GoldKingZ update ships public, SDK-based source."""
from pathlib import Path
import json
import re

ROOT = Path(__file__).resolve().parents[1]
ENTRY = re.compile(r'^\s*SP_PLUGIN(?:_ALL)?\s*\(\s*([a-zA-Z_]\w*)\s*\)\s*;?\s*$', re.M)


def check_source(folder, manifest):
    # Independent ABI 1 implementations remain compatible.
    if not (manifest.get('id', '').startswith('gkz.') or
            manifest.get('author', '').casefold() == 'goldkingz'):
        return
    src = folder / 'src/plugin.c'
    if not src.is_file() or src.is_symlink():
        raise ValueError(f'{folder.name} needs the source file src/plugin.c')
    code = src.read_text(encoding='utf-8-sig')
    code = re.sub(r'/\*.*?\*/', '', code, flags=re.S)
    entry = ENTRY.findall(code)
    if len(entry) != 1:
        raise ValueError(f'{folder.name} must use SP_PLUGIN or SP_PLUGIN_ALL in src/plugin.c')
    if not re.search(r'^\s*#\s*include\s*"[^"]*(?:StreamPadKit|Runtime)\.h"', code, re.M):
        raise ValueError(f'{folder.name} must include StreamPadKit.h or Shared/Runtime.h')
    for name in ('StreamPad.h', 'StreamPadKit.h', 'Package.c', 'Choices.js','EditFields.h','PackagePaths.h'):
        copy = folder / 'SDK' / name
        if copy.exists() and copy.read_bytes() != (ROOT/'Shared/SDK'/name).read_bytes():
            raise ValueError(f'{copy} differs from Shared/SDK. Sync SDK files before building.')
    guide = (folder / 'README.md').read_text(encoding='utf-8-sig')
    if '(src/plugin.c)' not in guide:
        raise ValueError(f'Link [plugin source](src/plugin.c) in {folder.name}/README.md')
    return entry[0]


if __name__ == '__main__':
    for manifest in sorted(ROOT.glob('*/plugin.json')):
        entry = check_source(manifest.parent, json.loads(manifest.read_bytes()))
        if entry:
            print(f'{manifest.parent.name} → src/plugin.c → {entry}')
