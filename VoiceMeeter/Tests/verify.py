"""Validate a built Windows plugin without executing its DLL. Python standard library only."""
import json, re, struct, sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
folder = Path(sys.argv[1]) if len(sys.argv) > 1 else root / 'release' / 'VoiceMeeter'
manifest = folder / 'plugin.json'
doc = json.loads(manifest.read_text(encoding='utf-8'))
assert doc['abi'] == 1 and doc['actions'] and doc['name']
assert all(isinstance(doc.get(k, False), bool) for k in ['restartOnInstall', 'restartOnUpdate'])
def token(s):
    return re.fullmatch('[a-z0-9_.-]{1,64}',s) and not s.startswith('.') and '..' not in s
assert token(doc['id'])
actions = set()
for action in doc['actions']:
    assert token(action['id']) and action['id'] not in actions and action['name']
    actions.add(action['id'])
    fields = action.get('fields', [])
    assert len({f['key'] for f in fields}) == len(fields) <= 32
    assert all(token(f['key']) and f['label'] for f in fields)
    assert all(isinstance(action.get(k, False), bool) for k in ('toggle','holdHotkey'))
if doc['id'] == 'gkz.voicemeeter':
    assert manifest.read_bytes() == (root/'plugin.json').read_bytes()
    assert 'toggle' in actions and doc['actions'][0]['toggle']
    assert {f['key'] for f in doc['actions'][0]['fields']} == {'check','on','off'}
expected={'plugin.json','StreamPadPlugin.dll',*doc.get('packageFiles',[])}
assert {p.relative_to(folder).as_posix() for p in folder.rglob('*') if p.is_file()}==expected
pictures={s for s in expected if Path(s).suffix.lower() in ('.png','.gif','.jpg','.jpeg','.webp')}
assert all(s.startswith('images/') and s.count('/')==1 for s in pictures)
assert {p.relative_to(folder).as_posix() for p in folder.rglob('*') if p.is_dir()}==({'images'} if pictures else set())
for s in pictures:
    assert (folder/s).read_bytes()==(root/s).read_bytes()
for s in [doc.get('categoryImage'),*(a.get('image') for a in doc['actions'])]:
    if s is not None:assert s in pictures
for category in doc.get('imageCategories',[]):
    assert all(it['file'] in pictures for it in category['images'])
if doc['id']=='gkz.voicemeeter':
    assert sum(s.endswith('.png') for s in pictures)==3
    assert actions=={'toggle','gain'} and doc['actions'][1]['dbFader']
    assert doc['actions'][1]['useImageOnPad'] is True
    for a in doc['actions']:
        assert a['image']=='images/'+a['id']+'.png'
        icon=(folder/a['image']).read_bytes()
        assert icon.startswith(b'\x89PNG\r\n\x1a\n') and struct.unpack_from('>II',icon,16)==(160,160)
    guides={a['help']['image'] for a in doc['actions']}
    assert len(guides)==2
    # The two overview GIFs and their individual steps are help resources.
    # The image picker should show only the icons and six pad animations.
    steps={step['image'] for a in doc['actions'] for step in a['help']['steps']}
    assert all(len(a['help']['steps'])==6 for a in doc['actions'])
    assert len(steps)==12 and guides.isdisjoint(steps)
    for guide in guides | steps:
        assert guide in pictures and (folder/guide).read_bytes().startswith(b'GIF89a')
    pad_art=pictures-guides-steps
    assert {it['file'] for cat in doc['imageCategories'] for it in cat['images']}==pad_art
    assert sum(s.endswith('.gif') for s in pad_art)==6
    assert len(pad_art)==9
data = (folder/'StreamPadPlugin.dll').read_bytes()
def read(fmt, start):
    return struct.unpack_from('<'+fmt, data, start)
pe, = read('I',60)
assert data[:2] == b'MZ' and data[pe:pe+4] == b'PE\0\0'
machine, count = read('HH',pe+4)
opt, flags, magic = read('HHH',pe+20)
assert machine == 0x8664 and flags & 0x2000 and magic == 0x20b
def offset(rva):
    for i in range(count):
        base, size, ptr = read('III',pe+24+opt+i*40+12)
        if base <= rva < base+size:
            return ptr+rva-base
    raise ValueError('Invalid section address')
exports, length = read('II',pe+24+112)
assert length >= 40
nfunc, nname, funcs, names, ords = read('IIIII', offset(exports)+20)
for i in range(nname):
    address = read('I',offset(names)+4*i)[0]
    if data.startswith(b'StreamPadPlugin\0', offset(address)):
        index, = read('H',offset(ords)+2*i)
        assert index < nfunc
        address, = read('I',offset(funcs)+4*index)
        assert not exports <= address < exports+length and offset(address) < len(data)
        break
else:
    raise ValueError('Missing StreamPadPlugin export')
print(doc['id'], doc['version'], 'verified Windows x64 DLL export and plugin package')
