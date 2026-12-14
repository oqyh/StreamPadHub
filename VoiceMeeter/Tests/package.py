"""Build in a disposable project. Never write to a user's plugin or release folder."""
from pathlib import Path
from tempfile import TemporaryDirectory
import json
import os
import shutil
import subprocess

project = Path(__file__).resolve().parents[1]
command = (['cmd.exe', '/d', '/c', 'build.bat', '--no-pause'] if os.name == 'nt'
           else ['bash', 'build.sh', '--mingw'])

def build(document, expected=True):
    (work / 'plugin.json').write_text(json.dumps(document, indent=2), encoding='utf-8')
    result = subprocess.run(command, cwd=work, capture_output=True, text=True, errors='replace')
    if (result.returncode == 0) != expected:
        raise RuntimeError(result.stdout + result.stderr)
    assert not list((work / 'obj').glob('build-*'))

def snapshot():
    return {p.relative_to(output).as_posix(): p.read_bytes()
            for p in output.rglob('*') if p.is_file()}

with TemporaryDirectory(prefix='plugin package ') as directory:
    work = Path(directory)
    for folder in ('SDK', 'src', 'images'):
        shutil.copytree(project / folder, work / folder)
    for filename in ('build.bat', 'build.sh', 'README.md', 'LICENSE.md', 'PLUGIN-LICENSE.md'):
        shutil.copyfile(project / filename, work / filename)
    doc = json.loads((project / 'plugin.json').read_text(encoding='utf-8'))
    output = work / 'release' / 'VoiceMeeter'
    output.mkdir(parents=True)
    # Simulate an old release with images beside the DLL.
    for name in ('plugin.json', 'StreamPadPlugin.dll', 'active.gif', 'mixer.png'):
        (output / name).write_bytes(b'old')
    source = work / 'images' / 'active.gif'
    shutil.copyfile(source, work / 'images' / 'preview.gif')
    extra = 'images/Live signal.gif'
    shutil.copyfile(source, work / extra)
    doc['packageFiles'].append(extra)
    doc['imageCategories'].append({'name':'Signals', 'images':[{'name':'Live', 'file':extra}]})
    build(doc)
    saved = snapshot()
    assert set(saved) == {'plugin.json', 'StreamPadPlugin.dll', *doc['packageFiles']}
    assert saved[extra] == source.read_bytes() and saved['StreamPadPlugin.dll'][:2] == b'MZ'
    assert 'images/preview.gif' not in saved and 'active.gif' not in saved

    # Failures must preserve every byte of the last successful package.
    help_info = doc['actions'][0]['help']
    guide = help_info['image']
    assert saved[guide] == (work / guide).read_bytes()
    help_info['image'] = 'images/preview.gif'
    build(doc, False)
    assert snapshot() == saved
    help_info['image'] = guide
    (work / extra).unlink()
    build(doc, False)
    assert snapshot() == saved
    (work / extra).write_bytes(b'wrong format')
    build(doc, False)
    assert snapshot() == saved
    doc['packageFiles'].remove(extra)
    build(doc, False)
    assert snapshot() == saved
    doc['imageCategories'].pop()
    build(doc)
    assert extra not in snapshot()
    print('Rebuild, JSON placement, stale files, preview exclusion and rollback checks passed.')
